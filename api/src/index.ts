import express, { Request, Response } from "express";
import cors from "cors";
import { execFile } from "child_process";
import path from "path";

const app = express();
const PORT = 3001;

app.use(cors());
app.use(express.json());

const SOLVER_PATH =
  process.env.SOLVER_PATH || path.join(__dirname, "../../build/fem_solver.exe");

interface SimulationParams {
  nodes?: number;
  length?: number;
  conductivity?: number;
  hotEnd?: number;
  coldEnd?: number;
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

interface SimulationResult {
  parameters: {
    nodes: number;
    length: number;
    conductivity: number;
    hotEnd: number;
    coldEnd: number;
  };
  nodes: SimulationNode[];
  elements: SimulationElement[];
}

app.post("/simulate", (req: Request, res: Response) => {
  const {
    nodes = 4,
    length = 3.0,
    conductivity = 50.0,
    hotEnd = 100.0,
    coldEnd = 25.0,
  }: SimulationParams = req.body;

  const isFiniteNumber = (v: unknown): v is number =>
    typeof v === "number" && Number.isFinite(v);

  if (!isFiniteNumber(nodes) || !Number.isInteger(nodes)) {
    res.status(400).json({ error: "nodes must be an integer" });
    return;
  }
  if (
    !isFiniteNumber(length) ||
    !isFiniteNumber(conductivity) ||
    !isFiniteNumber(hotEnd) ||
    !isFiniteNumber(coldEnd)
  ) {
    res.status(400).json({
      error: "length, conductivity, hotEnd, and coldEnd must be numbers",
    });
    return;
  }
  if (nodes < 2 || nodes > 50) {
    res.status(400).json({ error: "nodes must be between 2 and 50" });
    return;
  }
  if (hotEnd <= coldEnd) {
    res.status(400).json({ error: "hotEnd must be greater than coldEnd" });
    return;
  }
  if (conductivity <= 0) {
    res.status(400).json({ error: "conductivity must be positive" });
    return;
  }
  if (length <= 0) {
    res.status(400).json({ error: "length must be positive" });
    return;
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
    "--json",
  ];

  execFile(
    SOLVER_PATH,
    args,
    {
      env: {
        ...process.env,
        PATH: `C:\\msys64\\ucrt64\\bin;${process.env.PATH}`,
      },
    },
    (error, stdout, stderr) => {
      if (error) {
        console.error("[Solver Error]", stderr);
        console.error("[Solver stdout]", stdout);
        console.error("[Exit code]", error.code);
        res.status(500).json({ error: "Solver failed", detail: stderr });
        return;
      }

      try {
        const result: SimulationResult = JSON.parse(stdout);
        res.json(result);
      } catch (parseError) {
        console.error("[Parse Error] stdout:", stdout);
        res.status(500).json({ error: "Failed to parse solver output" });
      }
    },
  );
});

app.get("/health", (_req: Request, res: Response) => {
  res.json({ status: "ok", solver: SOLVER_PATH });
});

app.listen(PORT, () => {
  console.log(`FEM API running at http://localhost:${PORT}`);
  console.log(`Solver path: ${SOLVER_PATH}`);
});
