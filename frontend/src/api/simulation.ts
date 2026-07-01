import axios from "axios";
import type { SimulationParams, SimulationResult } from "../types/simulation";

const API_URL = "http://localhost:3001";

export async function runSimulation(
  params: SimulationParams,
): Promise<SimulationResult> {
  const response = await axios.post<SimulationResult>(
    `${API_URL}/simulate`,
    params,
  );
  return response.data;
}
