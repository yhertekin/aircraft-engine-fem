# Aircraft Engine FEM Thermal Analyzer

A 1D finite element method (FEM) thermal solver for aircraft engine components,
built with C++17, Node.js, and React.

## What It Does

Simulates steady-state heat conduction through a 1D rod (e.g. a turbine blade
cross-section) using the Finite Element Method. Given boundary temperatures and
material properties, the solver computes the temperature distribution and heat
flux at every node using matrix algebra (K·T = Q).

## Tech Stack

| Layer     | Technology                             |
| --------- | -------------------------------------- |
| Solver    | C++17, Eigen, HDF5, Boost, Google Test |
| Build     | CMake, CTest                           |
| API       | Node.js 20, Express, TypeScript        |
| Frontend  | React, TypeScript, Recharts, Vite      |
| Container | Docker, Docker Compose                 |

## Project Structure

```
aircraft-engine-fem/
├── src/                  # C++ FEM solver
│   ├── main.cpp          # CLI entry point (Boost.Program_options)
│   ├── Node.h            # Node class (position, temperature)
│   ├── Element.h         # Element class (heat flux calculation)
│   ├── Solver.h          # FEM assembly and matrix solver (Eigen)
│   └── HDF5Manager.h     # Result persistence (HDF5)
├── tests/
│   └── test_fem.cpp      # Google Test unit tests (8 tests, 3 suites)
├── api/
│   ├── Dockerfile
│   └── src/index.ts      # Express REST API
├── frontend/
│   ├── Dockerfile
│   ├── nginx.conf
│   └── src/              # React + TypeScript dashboard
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

Expected output: `8 tests from 3 test suites — PASSED`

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

The solver can be used standalone:

```bash
./build/fem_solver.exe

./build/fem_solver.exe \
  --nodes 8 \
  --hot-end 1200 \
  --cold-end 20 \
  --conductivity 11 \
  --length 5.0

./build/fem_solver.exe --nodes 6 --hot-end 800 --cold-end 20 --json

# Help
./build/fem_solver.exe --help
```

## Material Presets

| Material    | Conductivity (W/m·K) | Typical Use              |
| ----------- | -------------------- | ------------------------ |
| Steel       | 50                   | General structural parts |
| Aluminum    | 205                  | Lightweight components   |
| Titanium    | 22                   | Fan blades, disks        |
| Inconel 718 | 11                   | High-temp turbine parts  |

## FEM Theory

The solver implements **1D steady-state heat conduction** (Fourier's Law):

> **q = k × (T₁ - T₂) / L**
>
> `q` = heat flux (W/m²) · `k` = thermal conductivity (W/m·K) · `L` = element length (m)

Each element contributes a **2×2 local stiffness matrix** to the global system:

|            | Node i | Node j |
| ---------- | ------ | ------ |
| **Node i** | +k/L   | -k/L   |
| **Node j** | -k/L   | +k/L   |

All element matrices are **assembled** into a global conductance matrix **K**, boundary
conditions are enforced via **direct substitution**, and the resulting linear system:

> **K · T = Q**

is solved using **Eigen's ColPivHouseholderQR** decomposition — a numerically stable
QR factorization suitable for the sparse, symmetric systems produced by FEM assembly.

## Testing

```bash
# C++ unit tests
cd build && ctest --verbose

# Test suites:
# ThermalSolver — LinearTemperatureDistribution
# ThermalSolver — HeatFluxConservation
# ThermalSolver — BoundaryConditionsEnforced
# ThermalSolver — ConductivityAffectsFlux
# ElementTest   — LengthCalculation
# ErrorHandling — EmptyNodeListThrows
# ErrorHandling — InvalidNodeIndexThrows
# ErrorHandling — ZeroLengthElementThrows
```

## API Reference

### POST /simulate

Request:

```json
{
  "nodes": 6,
  "hotEnd": 800,
  "coldEnd": 20,
  "conductivity": 50,
  "length": 3.0
}
```

Response:

```json
{
  "parameters": { "nodes": 6, "length": 3, "conductivity": 50, "hotEnd": 800, "coldEnd": 20 },
  "nodes": [
    { "id": 0, "position": 0, "temperature": 800 },
    ...
  ],
  "elements": [
    { "id": 0, "from": 0, "to": 0.6, "heatFlux": 13000 },
    ...
  ]
}
```

### GET /health

```json
{ "status": "ok", "solver": "/app/fem_solver" }
```
