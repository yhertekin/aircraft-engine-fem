import express, { Request, Response } from "express";
import cors from "cors";
import { execFile, ChildProcess } from "child_process";
import path from "path";
import { randomUUID } from "crypto";

const app = express();
const PORT = 3001;

app.use(cors());
app.use(express.json());

const SOLVER_PATH =
  process.env.SOLVER_PATH || path.join(__dirname, "../../build/fem_solver.exe");

// Keep in sync with frontend/src/types/simulation.ts.
export type Dim = 1 | 2 | 3;
type ColdBcType = "dirichlet" | "convective" | "radiative";
type SideBcType = "dirichlet" | "convective" | "insulated";

interface SimulationParams {
  dim?: Dim;
  // 1D
  nodes?: number;
  length?: number;
  conductivity?: number;
  hotEnd?: number;
  coldEnd?: number;
  coldBcType?: ColdBcType;
  convH?: number;
  emissivity?: number;
  heatGen?: number;
  kTempCoeff?: number;
  kRefTemp?: number;
  maxIter?: number;
  tolerance?: number;
  transient?: boolean;
  dt?: number;
  numSteps?: number;
  density?: number;
  specificHeat?: number;
  initialTemp?: number;
  // 2D/3D shared
  width?: number;
  height?: number;
  depth?: number; // 3D only
  nx?: number;
  ny?: number;
  nz?: number; // 3D only
  leftBcType?: SideBcType;
  leftValue?: number;
  leftH?: number;
  rightBcType?: SideBcType;
  rightValue?: number;
  rightH?: number;
  topBcType?: SideBcType;
  topValue?: number;
  topH?: number;
  bottomBcType?: SideBcType;
  bottomValue?: number;
  bottomH?: number;
  frontBcType?: SideBcType; // 3D only
  frontValue?: number;
  frontH?: number;
  backBcType?: SideBcType; // 3D only
  backValue?: number;
  backH?: number;
}

interface SimulationNode {
  id: number;
  position: number;
  temperature: number;
}

interface SimulationElement {
  id: number;
  from: number;
  to: number;
  heatFlux: number;
}

interface SimulationNode2D {
  id: number;
  x: number;
  y: number;
  temperature: number;
}

interface SimulationElement2D {
  id: number;
  nodeIds: [number, number, number];
  heatFlux: { qx: number; qy: number };
}

interface SimulationNode3D {
  id: number;
  x: number;
  y: number;
  z: number;
  temperature: number;
}

interface SimulationElement3D {
  id: number;
  nodeIds: [number, number, number, number];
  heatFlux: { qx: number; qy: number; qz: number };
}

interface SolverInfo {
  converged: boolean;
  iterations: number;
  finalDeltaT: number;
}

interface TransientHistoryPoint {
  time: number;
  temperatures: number[];
}

interface TransientInfo {
  dt: number;
  numSteps: number;
  initialTemp: number;
  density: number;
  specificHeat: number;
  history: TransientHistoryPoint[];
}

interface SideBcResult {
  type: SideBcType;
  value: number;
  h: number;
}

interface SimulationResultBase {
  runId: string;
  solverInfo: SolverInfo;
}

interface SimulationResult1D extends SimulationResultBase {
  parameters: {
    dim: 1;
    nodes: number;
    length: number;
    conductivity: number;
    hotEnd: number;
    coldEnd: number;
    coldBcType: ColdBcType;
    ambientTemp: number;
    convH: number;
    emissivity: number;
    heatGen: number;
    kTempCoeff: number;
    kRefTemp: number;
  };
  nodes: SimulationNode[];
  elements: SimulationElement[];
  transient?: TransientInfo;
}

interface SimulationResult2D extends SimulationResultBase {
  parameters: {
    dim: 2;
    width: number;
    height: number;
    nx: number;
    ny: number;
    conductivity: number;
    boundaryConditions: {
      left: SideBcResult;
      right: SideBcResult;
      top: SideBcResult;
      bottom: SideBcResult;
    };
  };
  nodes: SimulationNode2D[];
  elements: SimulationElement2D[];
}

interface SimulationResult3D extends SimulationResultBase {
  parameters: {
    dim: 3;
    width: number;
    height: number;
    depth: number;
    nx: number;
    ny: number;
    nz: number;
    conductivity: number;
    boundaryConditions: {
      left: SideBcResult;
      right: SideBcResult;
      front: SideBcResult;
      back: SideBcResult;
      bottom: SideBcResult;
      top: SideBcResult;
    };
  };
  nodes: SimulationNode3D[];
  elements: SimulationElement3D[];
}

type SimulationResult = SimulationResult1D | SimulationResult2D | SimulationResult3D;

interface RunRecord {
  id: string;
  createdAt: string;
  result: SimulationResult;
}

const MAX_RUNS = 50;
const runs: RunRecord[] = []; // newest first

function addRun(result: SimulationResult): RunRecord {
  const record: RunRecord = {
    id: randomUUID(),
    createdAt: new Date().toISOString(),
    result,
  };
  runs.unshift(record);
  if (runs.length > MAX_RUNS) runs.length = MAX_RUNS;
  return record;
}

type JobStatus = "queued" | "running" | "completed" | "failed" | "cancelled";

interface Job {
  id: string;
  dim: Dim;
  status: JobStatus;
  createdAt: string;
  startedAt?: string;
  finishedAt?: string;
  result?: SimulationResult; // includes runId, same shape /simulate used to return
  error?: string;
}

const jobs = new Map<string, Job>(); // insertion-ordered
const jobProcesses = new Map<string, ChildProcess>(); // never on Job, never JSON'd
const jobArgs = new Map<string, string[]>(); // solver argv, computed once at submit

const MAX_CONCURRENT = 2;
const queue: string[] = [];
let activeCount = 0;
const MAX_TERMINAL_JOBS = 50; // mirrors MAX_RUNS, scoped to terminal jobs only

function evictOldTerminalJobs(): void {
  const terminalIds = [...jobs.values()]
    .filter(
      (j) =>
        j.status === "completed" ||
        j.status === "failed" ||
        j.status === "cancelled",
    )
    .map((j) => j.id);
  const excess = terminalIds.length - MAX_TERMINAL_JOBS;
  for (let i = 0; i < excess; i++) jobs.delete(terminalIds[i]);
}

function enqueueJob(id: string): void {
  jobs.get(id)!.status = "queued";
  queue.push(id);
  tryStartNext();
}

function tryStartNext(): void {
  while (activeCount < MAX_CONCURRENT && queue.length > 0) {
    const id = queue.shift()!;
    const job = jobs.get(id);
    if (!job || job.status !== "queued") continue; // cancelled while queued -- skip
    startJob(id);
  }
}

function startJob(id: string): void {
  const job = jobs.get(id)!;
  const args = jobArgs.get(id)!;
  jobArgs.delete(id);

  activeCount++;
  job.status = "running";
  job.startedAt = new Date().toISOString();

  const child = execFile(
    SOLVER_PATH,
    args,
    {
      env: {
        ...process.env,
        PATH: `C:\\msys64\\ucrt64\\bin;${process.env.PATH}`,
      },
      // Default (1MB) is too small for a transient run at the top of the
      // validated range (numSteps=5000 x nodes=50 history JSON alone is a
      // few MB) -- execFile silently kills the process and reports
      // "stdout maxBuffer length exceeded" instead of the real result.
      maxBuffer: 64 * 1024 * 1024,
    },
    (error, stdout, stderr) => {
      // Unconditional: must run for every exit reason, including kill().
      // Keeping this outside the cancellation guard below is what keeps the
      // queue draining -- moving it inside would silently leak a concurrency
      // slot on every cancellation with nothing erroring to reveal it.
      jobProcesses.delete(id);
      activeCount--;

      // Guarded: only finalize if a cancel hasn't already done so. Node's
      // single-threaded event loop makes this check-then-set race-free --
      // a DELETE /jobs/:id request and this callback can never interleave.
      const current = jobs.get(id);
      if (current && current.status !== "cancelled") {
        if (error) {
          current.status = "failed";
          current.error = stderr || error.message;
          console.error("[Solver Error]", stderr);
        } else {
          try {
            const parsedRaw = JSON.parse(stdout);
            // 1D's raw JSON has no `dim` key at all (predates --dim, kept
            // byte-for-byte stable) -- inject it here from what the API
            // itself requested (job.dim), not from the solver's echo, so
            // every result the frontend ever sees has one reliable
            // discriminant regardless of dim.
            const result: SimulationResult = {
              ...parsedRaw,
              parameters: { ...parsedRaw.parameters, dim: current.dim },
            } as SimulationResult;
            const record = addRun(result);
            current.status = "completed";
            current.result = { ...result, runId: record.id };
          } catch {
            current.status = "failed";
            current.error = "Failed to parse solver output";
            console.error("[Parse Error] stdout:", stdout);
          }
        }
        current.finishedAt = new Date().toISOString();
      }

      evictOldTerminalJobs();
      tryStartNext();
    },
  );

  jobProcesses.set(id, child);
}

type BuildResult = { args: string[] } | { error: string };

const isFiniteNumber = (v: unknown): v is number =>
  typeof v === "number" && Number.isFinite(v);

function buildJob1D(body: SimulationParams): BuildResult {
  const {
    nodes = 4,
    length = 3.0,
    conductivity = 50.0,
    hotEnd = 100.0,
    coldEnd = 25.0,
    coldBcType = "dirichlet",
    convH = 15.0,
    emissivity = 0.9,
    heatGen = 0.0,
    kTempCoeff = 0.0,
    kRefTemp = 0.0,
    maxIter = 50,
    tolerance = 1e-6,
    transient = false,
    dt = 1.0,
    numSteps = 100,
    density = 7850.0,
    specificHeat = 486.0,
    initialTemp = 0.0,
  } = body;

  if (!isFiniteNumber(nodes) || !Number.isInteger(nodes)) {
    return { error: "nodes must be an integer" };
  }
  if (
    !isFiniteNumber(length) ||
    !isFiniteNumber(conductivity) ||
    !isFiniteNumber(hotEnd) ||
    !isFiniteNumber(coldEnd)
  ) {
    return { error: "length, conductivity, hotEnd, and coldEnd must be numbers" };
  }
  if (nodes < 2 || nodes > 50) return { error: "nodes must be between 2 and 50" };
  if (hotEnd <= coldEnd) return { error: "hotEnd must be greater than coldEnd" };
  if (conductivity <= 0) return { error: "conductivity must be positive" };
  if (length <= 0) return { error: "length must be positive" };

  const VALID_COLD_BC_TYPES: ColdBcType[] = ["dirichlet", "convective", "radiative"];
  if (!VALID_COLD_BC_TYPES.includes(coldBcType)) {
    return { error: "coldBcType must be one of dirichlet, convective, radiative" };
  }
  if (!isFiniteNumber(convH) || convH <= 0) {
    return { error: "convH must be a positive number" };
  }
  if (!isFiniteNumber(emissivity) || emissivity <= 0 || emissivity > 1) {
    return { error: "emissivity must be between 0 (exclusive) and 1" };
  }
  if (!isFiniteNumber(heatGen)) return { error: "heatGen must be a number" };
  if (!isFiniteNumber(kTempCoeff) || !isFiniteNumber(kRefTemp)) {
    return { error: "kTempCoeff and kRefTemp must be numbers" };
  }
  if (
    !isFiniteNumber(maxIter) ||
    !Number.isInteger(maxIter) ||
    maxIter < 1 ||
    maxIter > 500
  ) {
    return { error: "maxIter must be an integer between 1 and 500" };
  }
  if (!isFiniteNumber(tolerance) || tolerance <= 0) {
    return { error: "tolerance must be a positive number" };
  }
  if (typeof transient !== "boolean") {
    return { error: "transient must be a boolean" };
  }
  if (transient) {
    if (!isFiniteNumber(dt) || dt <= 0) {
      return { error: "dt must be a positive number" };
    }
    if (
      !isFiniteNumber(numSteps) ||
      !Number.isInteger(numSteps) ||
      numSteps < 1 ||
      numSteps > 5000
    ) {
      return { error: "numSteps must be an integer between 1 and 5000" };
    }
    if (!isFiniteNumber(density) || density <= 0) {
      return { error: "density must be a positive number" };
    }
    if (!isFiniteNumber(specificHeat) || specificHeat <= 0) {
      return { error: "specificHeat must be a positive number" };
    }
    if (!isFiniteNumber(initialTemp)) {
      return { error: "initialTemp must be a number" };
    }
  }

  const args = [
    "--nodes",
    String(nodes),
    "--length",
    String(length),
    "--conductivity",
    String(conductivity),
    "--hot-end",
    String(hotEnd),
    "--cold-end",
    String(coldEnd),
  ];

  if (coldBcType !== "dirichlet") args.push("--cold-bc-type", coldBcType);
  if (convH !== 15.0) args.push("--conv-h", String(convH));
  if (emissivity !== 0.9) args.push("--emissivity", String(emissivity));
  if (heatGen !== 0.0) args.push("--heat-gen", String(heatGen));
  if (kTempCoeff !== 0.0) args.push("--k-temp-coeff", String(kTempCoeff));
  if (kRefTemp !== 0.0) args.push("--k-ref-temp", String(kRefTemp));
  if (maxIter !== 50) args.push("--max-iter", String(maxIter));
  if (tolerance !== 1e-6) args.push("--tolerance", String(tolerance));

  if (transient) {
    args.push("--transient");
    if (dt !== 1.0) args.push("--dt", String(dt));
    if (numSteps !== 100) args.push("--num-steps", String(numSteps));
    if (density !== 7850.0) args.push("--density", String(density));
    if (specificHeat !== 486.0)
      args.push("--specific-heat", String(specificHeat));
    if (initialTemp !== 0.0) args.push("--initial-temp", String(initialTemp));
  }

  args.push("--json");
  return { args };
}

const VALID_SIDE_BC_TYPES: SideBcType[] = ["dirichlet", "convective", "insulated"];

function validateSides(
  sides: { name: string; type: SideBcType; h: number }[],
): string | null {
  for (const side of sides) {
    if (!VALID_SIDE_BC_TYPES.includes(side.type)) {
      return `${side.name}BcType must be one of dirichlet, convective, insulated`;
    }
    if (side.type === "convective" && (!isFiniteNumber(side.h) || side.h <= 0)) {
      return `${side.name}H must be a positive number when ${side.name}BcType is convective`;
    }
  }
  if (sides.every((s) => s.type === "insulated")) {
    return "at least one side must be dirichlet or convective (all sides cannot be insulated)";
  }
  return null;
}

function buildJob2D(body: SimulationParams): BuildResult {
  const {
    width = 3.0,
    height = 1.0,
    nx = 4,
    ny = 4,
    conductivity = 50.0,
    leftBcType = "dirichlet",
    leftValue = 100.0,
    leftH = 15.0,
    rightBcType = "dirichlet",
    rightValue = 25.0,
    rightH = 15.0,
    topBcType = "insulated",
    topValue = 0.0,
    topH = 15.0,
    bottomBcType = "insulated",
    bottomValue = 0.0,
    bottomH = 15.0,
  } = body;

  if (!isFiniteNumber(nx) || !Number.isInteger(nx) || nx < 2 || nx > 30) {
    return { error: "nx must be an integer between 2 and 30" };
  }
  if (!isFiniteNumber(ny) || !Number.isInteger(ny) || ny < 2 || ny > 30) {
    return { error: "ny must be an integer between 2 and 30" };
  }
  if (!isFiniteNumber(width) || width <= 0) {
    return { error: "width must be a positive number" };
  }
  if (!isFiniteNumber(height) || height <= 0) {
    return { error: "height must be a positive number" };
  }
  if (!isFiniteNumber(conductivity) || conductivity <= 0) {
    return { error: "conductivity must be a positive number" };
  }

  const sideError = validateSides([
    { name: "left", type: leftBcType, h: leftH },
    { name: "right", type: rightBcType, h: rightH },
    { name: "top", type: topBcType, h: topH },
    { name: "bottom", type: bottomBcType, h: bottomH },
  ]);
  if (sideError) return { error: sideError };

  const args = [
    "--dim",
    "2",
    "--width",
    String(width),
    "--height",
    String(height),
    "--nx",
    String(nx),
    "--ny",
    String(ny),
    "--conductivity",
    String(conductivity),
  ];

  if (leftBcType !== "dirichlet") args.push("--left-bc-type", leftBcType);
  if (leftValue !== 100.0) args.push("--left-value", String(leftValue));
  if (leftH !== 15.0) args.push("--left-h", String(leftH));
  if (rightBcType !== "dirichlet") args.push("--right-bc-type", rightBcType);
  if (rightValue !== 25.0) args.push("--right-value", String(rightValue));
  if (rightH !== 15.0) args.push("--right-h", String(rightH));
  if (topBcType !== "insulated") args.push("--top-bc-type", topBcType);
  if (topValue !== 0.0) args.push("--top-value", String(topValue));
  if (topH !== 15.0) args.push("--top-h", String(topH));
  if (bottomBcType !== "insulated") args.push("--bottom-bc-type", bottomBcType);
  if (bottomValue !== 0.0) args.push("--bottom-value", String(bottomValue));
  if (bottomH !== 15.0) args.push("--bottom-h", String(bottomH));

  args.push("--json");
  return { args };
}

function buildJob3D(body: SimulationParams): BuildResult {
  const {
    width = 3.0,
    height = 1.0,
    depth = 1.0,
    nx = 4,
    ny = 4,
    nz = 4,
    conductivity = 50.0,
    leftBcType = "dirichlet",
    leftValue = 100.0,
    leftH = 15.0,
    rightBcType = "dirichlet",
    rightValue = 25.0,
    rightH = 15.0,
    frontBcType = "insulated",
    frontValue = 0.0,
    frontH = 15.0,
    backBcType = "insulated",
    backValue = 0.0,
    backH = 15.0,
    bottomBcType = "insulated",
    bottomValue = 0.0,
    bottomH = 15.0,
    topBcType = "insulated",
    topValue = 0.0,
    topH = 15.0,
  } = body;

  if (!isFiniteNumber(nx) || !Number.isInteger(nx) || nx < 2 || nx > 30) {
    return { error: "nx must be an integer between 2 and 30" };
  }
  if (!isFiniteNumber(ny) || !Number.isInteger(ny) || ny < 2 || ny > 30) {
    return { error: "ny must be an integer between 2 and 30" };
  }
  if (!isFiniteNumber(nz) || !Number.isInteger(nz) || nz < 2 || nz > 30) {
    return { error: "nz must be an integer between 2 and 30" };
  }
  if (!isFiniteNumber(width) || width <= 0) {
    return { error: "width must be a positive number" };
  }
  if (!isFiniteNumber(height) || height <= 0) {
    return { error: "height must be a positive number" };
  }
  if (!isFiniteNumber(depth) || depth <= 0) {
    return { error: "depth must be a positive number" };
  }
  if (!isFiniteNumber(conductivity) || conductivity <= 0) {
    return { error: "conductivity must be a positive number" };
  }

  const sideError = validateSides([
    { name: "left", type: leftBcType, h: leftH },
    { name: "right", type: rightBcType, h: rightH },
    { name: "front", type: frontBcType, h: frontH },
    { name: "back", type: backBcType, h: backH },
    { name: "bottom", type: bottomBcType, h: bottomH },
    { name: "top", type: topBcType, h: topH },
  ]);
  if (sideError) return { error: sideError };

  const args = [
    "--dim",
    "3",
    "--width",
    String(width),
    "--height",
    String(height),
    "--depth",
    String(depth),
    "--nx",
    String(nx),
    "--ny",
    String(ny),
    "--nz",
    String(nz),
    "--conductivity",
    String(conductivity),
  ];

  if (leftBcType !== "dirichlet") args.push("--left-bc-type", leftBcType);
  if (leftValue !== 100.0) args.push("--left-value", String(leftValue));
  if (leftH !== 15.0) args.push("--left-h", String(leftH));
  if (rightBcType !== "dirichlet") args.push("--right-bc-type", rightBcType);
  if (rightValue !== 25.0) args.push("--right-value", String(rightValue));
  if (rightH !== 15.0) args.push("--right-h", String(rightH));
  if (frontBcType !== "insulated") args.push("--front-bc-type", frontBcType);
  if (frontValue !== 0.0) args.push("--front-value", String(frontValue));
  if (frontH !== 15.0) args.push("--front-h", String(frontH));
  if (backBcType !== "insulated") args.push("--back-bc-type", backBcType);
  if (backValue !== 0.0) args.push("--back-value", String(backValue));
  if (backH !== 15.0) args.push("--back-h", String(backH));
  if (bottomBcType !== "insulated") args.push("--bottom-bc-type", bottomBcType);
  if (bottomValue !== 0.0) args.push("--bottom-value", String(bottomValue));
  if (bottomH !== 15.0) args.push("--bottom-h", String(bottomH));
  if (topBcType !== "insulated") args.push("--top-bc-type", topBcType);
  if (topValue !== 0.0) args.push("--top-value", String(topValue));
  if (topH !== 15.0) args.push("--top-h", String(topH));

  args.push("--json");
  return { args };
}

app.post("/simulate", (req: Request, res: Response) => {
  const body: SimulationParams = req.body ?? {};
  const dim: Dim = body.dim === 2 ? 2 : body.dim === 3 ? 3 : 1;
  const build = dim === 1 ? buildJob1D : dim === 2 ? buildJob2D : buildJob3D;
  const built = build(body);

  if ("error" in built) {
    res.status(400).json({ error: built.error });
    return;
  }

  const id = randomUUID();
  jobs.set(id, {
    id,
    dim,
    status: "queued",
    createdAt: new Date().toISOString(),
  });
  jobArgs.set(id, built.args);
  enqueueJob(id); // may synchronously flip status to "running"

  const job = jobs.get(id)!;
  res.status(202).json({ jobId: id, status: job.status });
});

app.get("/jobs/:id", (req: Request, res: Response) => {
  const job = jobs.get(String(req.params.id));
  if (!job) {
    res.status(404).json({ error: "Job not found" });
    return;
  }
  const base = {
    jobId: job.id,
    status: job.status,
    createdAt: job.createdAt,
  };
  if (job.status === "queued") {
    res.json({ ...base, queuePosition: queue.indexOf(job.id) + 1 });
  } else if (job.status === "completed") {
    res.json({ ...base, result: job.result });
  } else if (job.status === "failed") {
    res.json({ ...base, error: job.error });
  } else {
    res.json(base); // running or cancelled
  }
});

app.delete("/jobs/:id", (req: Request, res: Response) => {
  const job = jobs.get(String(req.params.id));
  if (!job) {
    res.status(404).json({ error: "Job not found" });
    return;
  }

  if (job.status === "queued") {
    const idx = queue.indexOf(job.id);
    if (idx !== -1) queue.splice(idx, 1);
    job.status = "cancelled";
    job.finishedAt = new Date().toISOString();
    jobArgs.delete(job.id);
    evictOldTerminalJobs();
    res.status(204).end();
    return;
  }

  if (job.status === "running") {
    job.status = "cancelled"; // set before kill() -- see startJob's guard
    job.finishedAt = new Date().toISOString();
    jobProcesses.get(job.id)?.kill();
    res.status(204).end();
    return;
  }

  res.status(409).json({ error: `Job already ${job.status}` });
});

function isResult1D(result: SimulationResult): result is SimulationResult1D {
  return result.parameters.dim === 1;
}

app.get("/runs", (_req: Request, res: Response) => {
  res.json(
    runs.map((r) => ({
      id: r.id,
      createdAt: r.createdAt,
      parameters: r.result.parameters,
      transient: isResult1D(r.result) && !!r.result.transient,
      converged: r.result.solverInfo.converged,
      nodeCount: r.result.nodes.length,
    })),
  );
});

app.get("/runs/:id", (req: Request, res: Response) => {
  const record = runs.find((r) => r.id === req.params.id);
  if (!record) {
    res.status(404).json({ error: "Run not found" });
    return;
  }
  res.json(record);
});

app.delete("/runs", (_req: Request, res: Response) => {
  runs.length = 0;
  res.status(204).end();
});

app.get("/health", (_req: Request, res: Response) => {
  res.json({ status: "ok", solver: SOLVER_PATH });
});

app.listen(PORT, () => {
  console.log(`FEM API running at http://localhost:${PORT}`);
  console.log(`Solver path: ${SOLVER_PATH}`);
});
