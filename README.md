# Aircraft Engine FEM Thermal Analyzer

A finite element method (FEM) thermal solver for aircraft engine components,
supporting **1D, 2D, and 3D** steady-state and transient heat conduction, built with
C++17, Node.js, and React.

## What It Does

Simulates heat conduction through:

- **1D** — a rod (e.g. a turbine blade cross-section), 2-node linear elements
- **2D** — a rectangular plate, meshed with constant-strain (T3) triangles
- **3D** — a rectangular box, meshed with tetrahedral (Tet4) elements (6-tet
  Kuhn/Freudenthal decomposition per hexahedral cell)

Given boundary conditions and material properties, the solver assembles and solves
`K · T = Q` (Eigen sparse matrices + SparseLU) to compute the temperature distribution
and heat flux at every node/element. All three dimensions support:

- **Dirichlet, convective, and (1D-only) radiative** boundary conditions, resolved
  through **Picard fixed-point iteration** when nonlinear (radiative BC or
  temperature-dependent conductivity)
- **Transient analysis** (1D only) via backward-Euler time integration

## Tech Stack

| Layer     | Technology                                                  |
| --------- | ------------------------------------------------------------ |
| Solver    | C++17, Eigen (SparseLU), HDF5, Boost.Program\_options, Google Test |
| Build     | CMake, CTest                                                  |
| API       | Node.js 20, Express, TypeScript, async job queue              |
| Frontend  | React, TypeScript, Vite, Recharts, Three.js (`@react-three/fiber`) |
| Container | Docker, Docker Compose                                        |

## Project Structure

```
aircraft-engine-fem/
├── src/                        # C++ FEM solver
│   ├── main.cpp                # CLI entry point (--dim 1|2|3)
│   ├── Node.h / Element.h / Solver.h        # 1D solver
│   ├── Node2D.h / Element2D.h / Mesh2D.h / Solver2D.h   # 2D solver
│   ├── Node3D.h / Element3D.h / Mesh3D.h / Solver3D.h   # 3D solver
│   └── HDF5Manager.h           # Result persistence (HDF5), all 3 dims
├── tests/
│   ├── test_fem.cpp            # 1D unit tests (25 tests)
│   ├── test_fem_2d.cpp         # 2D unit tests (14 tests)
│   └── test_fem_3d.cpp         # 3D unit tests (18 tests)
├── api/
│   ├── Dockerfile
│   └── src/index.ts            # Express REST API, async job queue, run history
├── frontend/
│   ├── Dockerfile
│   ├── nginx.conf
│   └── src/
│       ├── components/         # ControlPanel, HeatmapViz, Heatmap2D, Viz3D (3D
│       │                       # Three.js view), NodeTable*, ResultCharts,
│       │                       # TransientChart, CompareChart, RunHistoryPanel,
│       │                       # MeshPreview, TimeScrubber, ChartExportButton
│       ├── components/controls/  # DimensionSelector, SideBcSection, ColdBcSection,
│       │                          # Controls2D/3D, TransientSection, Slider
│       ├── constants/          # DEFAULT_PARAMS, MATERIALS
│       ├── types/simulation.ts # Discriminated 1D/2D/3D result & param types
│       ├── utils/              # color.ts, thermalState.ts, exportResult.ts (CSV),
│       │                       # exportChart.ts (PNG), csv.ts, download.ts
│       └── api/simulation.ts   # API client
├── CMakeLists.txt
└── docker-compose.yml
```

## Quick Start (Docker)

Requires: Docker Desktop

```bash
git clone https://github.com/yhertekin/aircraft-engine-fem.git
cd aircraft-engine-fem
docker compose up --build
```

Open `http://localhost:5173`

## Manual Setup (Development)

### 1. Prerequisites (Windows + MSYS2 UCRT64)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc \
          mingw-w64-ucrt-x86_64-cmake \
          mingw-w64-ucrt-x86_64-eigen3 \
          mingw-w64-ucrt-x86_64-hdf5 \
          mingw-w64-ucrt-x86_64-boost \
          mingw-w64-ucrt-x86_64-gtest
```

### 2. Build C++ Solver

```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
mingw32-make
```

### 3. Run Tests

```bash
ctest --verbose
```

Expected output: `57 tests from 3 test binaries (25 × 1D, 14 × 2D, 18 × 3D) — PASSED`

### 4. Start API

```bash
cd api
npm install
npm run dev
```

### 5. Start Frontend

```bash
cd frontend
npm install
npm run dev
```

Open `http://localhost:5173`

## CLI Usage

The solver can be used standalone, selecting dimensionality with `--dim`:

```bash
# 1D (default)
./build/fem_solver.exe
./build/fem_solver.exe --nodes 8 --hot-end 1200 --cold-end 20 --conductivity 11 --length 5.0
./build/fem_solver.exe --nodes 6 --hot-end 800 --cold-end 20 --json
./build/fem_solver.exe --transient --dt 0.5 --num-steps 200 --json

# 2D (rectangular plate, triangular elements)
./build/fem_solver.exe --dim 2 --width 3 --height 1 --nx 6 --ny 4 \
  --left-bc-type dirichlet --left-value 100 \
  --right-bc-type convective --right-h 20 --right-value 25 --json

# 3D (rectangular box, tetrahedral elements)
./build/fem_solver.exe --dim 3 --width 3 --height 1 --depth 1 --nx 4 --ny 4 --nz 4 \
  --front-bc-type insulated --back-bc-type insulated --json

# Help (full flag reference, including per-side --{left,right,top,bottom,front,back}-{bc-type,value,h})
./build/fem_solver.exe --help
```

## Material Presets

| Material    | Conductivity (W/m·K) | Density (kg/m³) | Specific Heat (J/kg·K) | Typical Use              |
| ----------- | --------------------- | ---------------- | ----------------------- | ------------------------ |
| Steel       | 50                     | 7850              | 486                      | General structural parts |
| Aluminum    | 205                    | 2700              | 897                      | Lightweight components   |
| Titanium    | 22                     | 4430              | 526                      | Fan blades, disks        |
| Inconel 718 | 11                     | 8190              | 435                      | High-temp turbine parts  |

## FEM Theory

**1D** implements steady-state/transient heat conduction (Fourier's Law) with 2-node
linear elements, each contributing a 2×2 local stiffness matrix `[[k/L,-k/L],[-k/L,k/L]]`
assembled into a global conductance matrix **K**.

**2D** uses constant-strain (T3) triangles on a structured grid (each quad cell split
along a fixed diagonal); **3D** uses Tet4 tetrahedra via a 6-tet Kuhn/Freudenthal
decomposition per hexahedral cell (independently verified for face-diagonal
conformity between neighboring cells before implementation).

All boundary conditions are enforced via **row-elimination** (Dirichlet rows are
skipped during assembly, not overwritten after, since `Eigen::SparseMatrix::setFromTriplets`
sums duplicate entries rather than replacing them). Nonlinear terms (radiative BC,
temperature-dependent conductivity) are resolved via **Picard fixed-point iteration**;
transient problems (1D only) use **backward-Euler** time integration. The resulting
linear system **K · T = Q** is solved using **Eigen's SparseLU** decomposition.

## Testing

```bash
cd build && ctest --verbose
```

- `tests/test_fem.cpp` — 25 tests: linear/nonlinear 1D solves, convective/radiative
  BCs, transient integration, error handling
- `tests/test_fem_2d.cpp` — 14 tests: mesh generation, triangle stiffness assembly,
  per-side BC precedence, error handling
- `tests/test_fem_3d.cpp` — 18 tests: mesh generation, tet stiffness assembly, 3-tier
  face BC precedence, mesh conformity, error handling

## API Reference

The API runs simulations as **asynchronous jobs** (bounded concurrency, queued,
cancellable) rather than blocking the request.

### POST /simulate

Request body's `dim` (`1` default, `2`, or `3`) selects which solver runs; each
dimension has its own set of fields (1D: `nodes/length/hotEnd/coldEnd/...`; 2D/3D:
`width/height/depth/nx/ny/nz` + per-side `{side}BcType/{side}Value/{side}H`). All
fields are optional and default to the same values as the CLI.

```json
{ "dim": 2, "width": 3, "height": 1, "nx": 6, "ny": 4, "leftBcType": "dirichlet", "leftValue": 100 }
```

Response: `202 { "jobId": "...", "status": "queued" | "running" }`

### GET /jobs/:id

Poll for job status. Shape depends on `status`:

```json
{ "jobId": "...", "status": "completed", "createdAt": "...", "result": { "runId": "...", "parameters": {...}, "nodes": [...], "elements": [...], "solverInfo": {...} } }
```

`result.parameters.dim` discriminates the response shape: 1D nodes have `position`;
2D nodes have `x,y` and element flux is `{qx,qy}`; 3D nodes have `x,y,z` and element
flux is `{qx,qy,qz}`.

### DELETE /jobs/:id

Cancels a queued or running job (`204`).

### GET /runs / GET /runs/:id / DELETE /runs

Run history — up to the last 50 completed runs, across all dimensions.

### GET /health

```json
{ "status": "ok", "solver": "/app/fem_solver" }
```

## Frontend Features

- Per-dimension parameter controls (1D sliders + cold-end BC; 2D/3D per-side BC
  sections with dirichlet/convective/insulated options)
- Live mesh preview (1D rod, 2D grid, 3D node/element count summary)
- Results: 1D line charts + linear heatmap; 2D grid-based heatmap; **3D interactive
  temperature-field visualization** (Three.js — instanced spheres colored by
  temperature inside a wireframe domain box, drag to rotate / scroll to zoom)
- Transient time-scrubber (1D only)
- Run history with cross-run comparison (1D only) and CSV/PNG export
