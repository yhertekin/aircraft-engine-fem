import type {
  SideBcResult,
  SimulationNode,
  SimulationResult,
  SimulationResult1D,
  SimulationResult2D,
  SimulationResult3D,
} from "../types/simulation";
import { isResult1D, isResult2D } from "../types/simulation";

function build1DRows(
  result: SimulationResult1D,
  displayNodes: SimulationNode[],
  scrubLabel: string,
): (string | number)[][] {
  const rows: (string | number)[][] = [
    [`# FEM Thermal Analyzer Export`],
    [`# Run ID: ${result.runId}`],
    [`# Exported: ${new Date().toISOString()}`],
    [`# Node data reflects ${scrubLabel}`],
    [],
    ["Parameters"],
    ["nodes", result.parameters.nodes],
    ["length", result.parameters.length],
    ["conductivity", result.parameters.conductivity],
    ["hotEnd", result.parameters.hotEnd],
    ["coldEnd", result.parameters.coldEnd],
    ["coldBcType", result.parameters.coldBcType],
    ["ambientTemp", result.parameters.ambientTemp],
    ["convH", result.parameters.convH],
    ["emissivity", result.parameters.emissivity],
    ["heatGen", result.parameters.heatGen],
    ["kTempCoeff", result.parameters.kTempCoeff],
    ["kRefTemp", result.parameters.kRefTemp],
    ["converged", String(result.solverInfo.converged)],
    ["iterations", result.solverInfo.iterations],
    ["finalDeltaT", result.solverInfo.finalDeltaT],
    [],
    ["Nodes"],
    ["id", "position_m", "temperature_C"],
    ...displayNodes.map((n) => [n.id, n.position, n.temperature]),
    [],
    ["Elements"],
    ["id", "from_m", "to_m", "heatFlux_W_m2"],
    ...result.elements.map((e) => [e.id, e.from, e.to, e.heatFlux]),
  ];

  if (result.transient) {
    const nodeCount = result.transient.history[0]?.temperatures.length ?? 0;
    rows.push(
      [],
      ["Transient History"],
      ["time_s", ...Array.from({ length: nodeCount }, (_, i) => `node${i}_C`)],
      ...result.transient.history.map((h) => [h.time, ...h.temperatures]),
    );
  }

  return rows;
}

function sideRow(name: string, side: SideBcResult): (string | number)[] {
  return [`${name}BcType`, side.type, `${name}Value`, side.value, `${name}H`, side.h];
}

function build2DRows(result: SimulationResult2D): (string | number)[][] {
  const bc = result.parameters.boundaryConditions;
  return [
    [`# FEM Thermal Analyzer Export`],
    [`# Run ID: ${result.runId}`],
    [`# Exported: ${new Date().toISOString()}`],
    [],
    ["Parameters"],
    ["width", result.parameters.width],
    ["height", result.parameters.height],
    ["nx", result.parameters.nx],
    ["ny", result.parameters.ny],
    ["conductivity", result.parameters.conductivity],
    sideRow("left", bc.left),
    sideRow("right", bc.right),
    sideRow("top", bc.top),
    sideRow("bottom", bc.bottom),
    ["converged", String(result.solverInfo.converged)],
    ["iterations", result.solverInfo.iterations],
    ["finalDeltaT", result.solverInfo.finalDeltaT],
    [],
    ["Nodes"],
    ["id", "x_m", "y_m", "temperature_C"],
    ...result.nodes.map((n) => [n.id, n.x, n.y, n.temperature]),
    [],
    ["Elements"],
    ["id", "n1", "n2", "n3", "qx_W_m2", "qy_W_m2"],
    ...result.elements.map((e) => [
      e.id,
      e.nodeIds[0],
      e.nodeIds[1],
      e.nodeIds[2],
      e.heatFlux.qx,
      e.heatFlux.qy,
    ]),
  ];
}

function build3DRows(result: SimulationResult3D): (string | number)[][] {
  const bc = result.parameters.boundaryConditions;
  return [
    [`# FEM Thermal Analyzer Export`],
    [`# Run ID: ${result.runId}`],
    [`# Exported: ${new Date().toISOString()}`],
    [],
    ["Parameters"],
    ["width", result.parameters.width],
    ["height", result.parameters.height],
    ["depth", result.parameters.depth],
    ["nx", result.parameters.nx],
    ["ny", result.parameters.ny],
    ["nz", result.parameters.nz],
    ["conductivity", result.parameters.conductivity],
    sideRow("left", bc.left),
    sideRow("right", bc.right),
    sideRow("front", bc.front),
    sideRow("back", bc.back),
    sideRow("bottom", bc.bottom),
    sideRow("top", bc.top),
    ["converged", String(result.solverInfo.converged)],
    ["iterations", result.solverInfo.iterations],
    ["finalDeltaT", result.solverInfo.finalDeltaT],
    [],
    ["Nodes"],
    ["id", "x_m", "y_m", "z_m", "temperature_C"],
    ...result.nodes.map((n) => [n.id, n.x, n.y, n.z, n.temperature]),
    [],
    ["Elements"],
    ["id", "n1", "n2", "n3", "n4", "qx_W_m2", "qy_W_m2", "qz_W_m2"],
    ...result.elements.map((e) => [
      e.id,
      e.nodeIds[0],
      e.nodeIds[1],
      e.nodeIds[2],
      e.nodeIds[3],
      e.heatFlux.qx,
      e.heatFlux.qy,
      e.heatFlux.qz,
    ]),
  ];
}

export function buildResultCsvRows(
  result: SimulationResult,
  displayNodes: SimulationNode[],
  scrubLabel: string,
): (string | number)[][] {
  if (isResult1D(result)) return build1DRows(result, displayNodes, scrubLabel);
  if (isResult2D(result)) return build2DRows(result);
  return build3DRows(result);
}
