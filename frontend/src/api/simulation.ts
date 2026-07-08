import axios from "axios";
import type {
  JobStatusResponse,
  JobSubmitResponse,
  RunRecord,
  RunSummary,
  SimulationParams,
} from "../types/simulation";

const API_URL = "http://localhost:3001";

export async function submitSimulation(
  params: SimulationParams,
): Promise<JobSubmitResponse> {
  const response = await axios.post<JobSubmitResponse>(
    `${API_URL}/simulate`,
    params,
  );
  return response.data;
}

export async function getJobStatus(
  jobId: string,
): Promise<JobStatusResponse> {
  const response = await axios.get<JobStatusResponse>(
    `${API_URL}/jobs/${jobId}`,
  );
  return response.data;
}

export async function cancelJob(jobId: string): Promise<void> {
  await axios.delete(`${API_URL}/jobs/${jobId}`);
}

export async function listRuns(): Promise<RunSummary[]> {
  const response = await axios.get<RunSummary[]>(`${API_URL}/runs`);
  return response.data;
}

export async function getRun(id: string): Promise<RunRecord> {
  const response = await axios.get<RunRecord>(`${API_URL}/runs/${id}`);
  return response.data;
}

export async function clearRuns(): Promise<void> {
  await axios.delete(`${API_URL}/runs`);
}
