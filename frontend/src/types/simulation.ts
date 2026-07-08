// Keep in sync with api/src/index.ts.
export type Dim = 1 | 2 | 3;
export type ColdBcType = "dirichlet" | "convective" | "radiative";
export type SideBcType = "dirichlet" | "convective" | "insulated";

export interface SimulationParams {
  dim: Dim;
  // 1D
  nodes: number;
  length: number;
  conductivity: number;
  hotEnd: number;
  coldEnd: number;
  coldBcType: ColdBcType;
  convH: number;
  emissivity: number;
  heatGen: number;
  kTempCoeff: number;
  kRefTemp: number;
  maxIter: number;
  tolerance: number;
  transient: boolean;
  dt: number;
  numSteps: number;
  density: number;
  specificHeat: number;
  initialTemp: number;
  // 2D/3D shared
  width: number;
  height: number;
  depth: number; // 3D only
  nx: number;
  ny: number;
  nz: number; // 3D only
  leftBcType: SideBcType;
  leftValue: number;
  leftH: number;
  rightBcType: SideBcType;
  rightValue: number;
  rightH: number;
  topBcType: SideBcType;
  topValue: number;
  topH: number;
  bottomBcType: SideBcType;
  bottomValue: number;
  bottomH: number;
  frontBcType: SideBcType; // 3D only
  frontValue: number;
  frontH: number;
  backBcType: SideBcType; // 3D only
  backValue: number;
  backH: number;
}

export interface SimulationNode {
  id: number;
  position: number;
  temperature: number;
}

export interface SimulationElement {
  id: number;
  from: number;
  to: number;
  heatFlux: number;
}

export interface SimulationNode2D {
  id: number;
  x: number;
  y: number;
  temperature: number;
}

export interface SimulationElement2D {
  id: number;
  nodeIds: [number, number, number];
  heatFlux: { qx: number; qy: number };
}

export interface SimulationNode3D {
  id: number;
  x: number;
  y: number;
  z: number;
  temperature: number;
}

export interface SimulationElement3D {
  id: number;
  nodeIds: [number, number, number, number];
  heatFlux: { qx: number; qy: number; qz: number };
}

export interface SolverInfo {
  converged: boolean;
  iterations: number;
  finalDeltaT: number;
}

export interface TransientHistoryPoint {
  time: number;
  temperatures: number[];
}

export interface TransientInfo {
  dt: number;
  numSteps: number;
  initialTemp: number;
  density: number;
  specificHeat: number;
  history: TransientHistoryPoint[];
}

export interface SideBcResult {
  type: SideBcType;
  value: number;
  h: number;
}

export interface SimulationResultParameters {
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
}

interface SimulationResultBase {
  runId: string;
  solverInfo: SolverInfo;
}

export interface SimulationResult1D extends SimulationResultBase {
  parameters: SimulationResultParameters & { dim: 1 };
  nodes: SimulationNode[];
  elements: SimulationElement[];
  transient?: TransientInfo;
}

export interface SimulationResult2D extends SimulationResultBase {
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

export interface SimulationResult3D extends SimulationResultBase {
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

export type SimulationResult =
  | SimulationResult1D
  | SimulationResult2D
  | SimulationResult3D;

// TS does not narrow a union based on a nested discriminant (result.parameters.dim) --
// only a direct type predicate reliably narrows `result` itself. Use these everywhere
// instead of `result.parameters.dim === N` inline checks.
export function isResult1D(result: SimulationResult): result is SimulationResult1D {
  return result.parameters.dim === 1;
}
export function isResult2D(result: SimulationResult): result is SimulationResult2D {
  return result.parameters.dim === 2;
}
export function isResult3D(result: SimulationResult): result is SimulationResult3D {
  return result.parameters.dim === 3;
}

export interface RunSummary {
  id: string;
  createdAt: string;
  parameters: SimulationResult["parameters"];
  transient: boolean;
  converged: boolean;
  nodeCount: number;
}

export interface RunRecord {
  id: string;
  createdAt: string;
  result: SimulationResult;
}

export type JobStatus =
  | "queued"
  | "running"
  | "completed"
  | "failed"
  | "cancelled";

export interface JobSubmitResponse {
  jobId: string;
  status: JobStatus;
}

export interface JobStatusResponse {
  jobId: string;
  status: JobStatus;
  createdAt: string;
  queuePosition?: number; // only when status === "queued"
  result?: SimulationResult; // only when status === "completed"
  error?: string; // only when status === "failed"
}
