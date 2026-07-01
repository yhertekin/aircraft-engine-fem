export interface SimulationParams {
  nodes: number;
  length: number;
  conductivity: number;
  hotEnd: number;
  coldEnd: number;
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

export interface SimulationResult {
  parameters: SimulationParams;
  nodes: SimulationNode[];
  elements: SimulationElement[];
}
