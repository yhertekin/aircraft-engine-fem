import { useEffect, useRef, useState } from "react";
import type {
  RunRecord,
  RunSummary,
  SimulationParams,
  SimulationResult,
  SimulationResult1D,
} from "./types/simulation";
import { isResult1D, isResult2D, isResult3D } from "./types/simulation";
import {
  cancelJob,
  clearRuns,
  getJobStatus,
  getRun,
  listRuns,
  submitSimulation,
} from "./api/simulation";
import ControlPanel from "./components/ControlPanel";
import HeatmapViz from "./components/HeatmapViz";
import ResultCharts from "./components/ResultCharts";
import NodeTable from "./components/NodeTable";
import TimeScrubber from "./components/TimeScrubber";
import TransientChart from "./components/TransientChart";
import RunHistoryPanel from "./components/RunHistoryPanel";
import CompareChart from "./components/CompareChart";
import MeshPreview from "./components/MeshPreview";
import Heatmap2D from "./components/Heatmap2D";
import NodeTable2D from "./components/NodeTable2D";
import NodeTable3D from "./components/NodeTable3D";
import ResultSummary3D from "./components/ResultSummary3D";
import Viz3D from "./components/Viz3D";
import { downloadCsv } from "./utils/csv";
import { timestampedFilename } from "./utils/download";
import { buildResultCsvRows } from "./utils/exportResult";
import { DEFAULT_PARAMS } from "./constants/simulation";

const compareColor = (i: number, n: number) =>
  `hsl(${Math.round((i * 300) / Math.max(1, n - 1))}, 80%, 60%)`;

type RunPhase = "idle" | "queued" | "running";

export default function App() {
  const [result, setResult] = useState<SimulationResult | null>(null);
  const [scrubIndex, setScrubIndex] = useState(0);
  const [runPhase, setRunPhase] = useState<RunPhase>("idle");
  const [queuePosition, setQueuePosition] = useState<number | null>(null);
  const [activeJobId, setActiveJobId] = useState<string | null>(null);
  const [error, setError] = useState<string | null>(null);
  const [previewParams, setPreviewParams] =
    useState<SimulationParams>(DEFAULT_PARAMS);
  const pollTimeoutRef = useRef<number | null>(null);
  const pollGenerationRef = useRef(0);
  const isLoading = runPhase !== "idle";

  const [runs, setRuns] = useState<RunSummary[]>([]);
  const [selectedRunIds, setSelectedRunIds] = useState<string[]>([]);
  const [runCache, setRunCache] = useState<Map<string, RunRecord>>(new Map());

  useEffect(() => {
    listRuns().then(setRuns).catch(() => {});
  }, []);

  useEffect(() => {
    const missing = selectedRunIds.filter((id) => !runCache.has(id));
    if (missing.length === 0) return;
    Promise.all(missing.map((id) => getRun(id))).then((records) => {
      setRunCache((prev) => {
        const next = new Map(prev);
        records.forEach((r) => next.set(r.id, r));
        return next;
      });
    });
    // runCache intentionally excluded: it's only read here to find what's
    // missing, and including it would refetch on every cache update.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [selectedRunIds]);

  const schedulePoll = (jobId: string, generation: number) => {
    pollTimeoutRef.current = window.setTimeout(async () => {
      if (generation !== pollGenerationRef.current) return;
      try {
        const status = await getJobStatus(jobId);
        if (generation !== pollGenerationRef.current) return;

        if (status.status === "queued") {
          setQueuePosition(status.queuePosition ?? null);
          setRunPhase("queued");
          schedulePoll(jobId, generation);
        } else if (status.status === "running") {
          setQueuePosition(null);
          setRunPhase("running");
          schedulePoll(jobId, generation);
        } else if (status.status === "completed" && status.result) {
          const data = status.result;
          setResult(data);
          setScrubIndex(
            isResult1D(data) && data.transient
              ? data.transient.history.length - 1
              : 0,
          );
          setRunCache((prev) =>
            new Map(prev).set(data.runId, {
              id: data.runId,
              createdAt: new Date().toISOString(),
              result: data,
            }),
          );
          setRuns(await listRuns());
          setRunPhase("idle");
          setActiveJobId(null);
        } else if (status.status === "failed") {
          setError(status.error ?? "Solver failed");
          setRunPhase("idle");
          setActiveJobId(null);
        } else {
          // cancelled -- not an error, no banner
          setRunPhase("idle");
          setActiveJobId(null);
        }
      } catch (e) {
        if (generation !== pollGenerationRef.current) return;
        setError(e instanceof Error ? e.message : "Unknown error");
        setRunPhase("idle");
        setActiveJobId(null);
      }
    }, 1200);
  };

  const handleRun = async (params: SimulationParams) => {
    if (pollTimeoutRef.current !== null) clearTimeout(pollTimeoutRef.current);
    const generation = ++pollGenerationRef.current;
    setError(null);
    setRunPhase("queued");
    setQueuePosition(null);
    try {
      const { jobId, status } = await submitSimulation(params);
      setActiveJobId(jobId);
      setRunPhase(status === "running" ? "running" : "queued");
      schedulePoll(jobId, generation);
    } catch (e: unknown) {
      setError(e instanceof Error ? e.message : "Unknown error");
      setRunPhase("idle");
    }
  };

  const handleCancel = async () => {
    if (!activeJobId) return;
    try {
      await cancelJob(activeJobId);
    } catch {
      // the poll loop settles the terminal state regardless
    }
    // Deliberately don't force runPhase to "idle" here -- let the next poll
    // tick observe "cancelled" and settle it, so the UI never shows idle
    // while the server still thinks a job is in flight.
  };

  useEffect(() => {
    return () => {
      if (pollTimeoutRef.current !== null) clearTimeout(pollTimeoutRef.current);
    };
  }, []);

  const toggleRunSelection = (id: string) =>
    setSelectedRunIds((prev) =>
      prev.includes(id) ? prev.filter((x) => x !== id) : [...prev, id],
    );

  const handleClearAll = async () => {
    await clearRuns().catch(() => {});
    setRuns([]);
    setSelectedRunIds([]);
  };

  const result1D: SimulationResult1D | null =
    result && isResult1D(result) ? result : null;
  const transientInfo = result1D?.transient ?? null;
  const isTransient = !!transientInfo;
  const isFinalFrame =
    !isTransient || scrubIndex === transientInfo!.history.length - 1;

  const handleExportCsv = () => {
    if (!result) return;
    const scrubLabel = isFinalFrame
      ? "final"
      : `t=${transientInfo!.history[scrubIndex].time}s`;
    downloadCsv(
      timestampedFilename(`thermal-${result.runId.slice(0, 8)}`, "csv"),
      buildResultCsvRows(result, displayNodes, scrubLabel),
    );
  };

  const displayNodes = result1D
    ? isTransient
      ? result1D.nodes.map((n, i) => ({
          ...n,
          temperature: transientInfo!.history[scrubIndex].temperatures[i],
        }))
      : result1D.nodes
    : [];

  const compareSeries = selectedRunIds
    .map((id) => runCache.get(id))
    .filter(
      (r): r is RunRecord & { result: SimulationResult1D } =>
        !!r && r.result.parameters.dim === 1,
    )
    .map((r, i, arr) => ({
      id: r.id,
      label: `${new Date(r.createdAt).toLocaleTimeString()} · ${r.result.parameters.coldBcType} · ${r.result.parameters.hotEnd}→${r.result.parameters.coldEnd}°C`,
      color: compareColor(i, arr.length),
      points: r.result.nodes.map((n) => ({
        position: n.position,
        temperature: n.temperature,
      })),
    }));

  return (
    <div
      style={{
        background: "#0A0E1A",
        minHeight: "100vh",
        color: "#E8EFF8",
        fontFamily: "system-ui, sans-serif",
      }}
    >
      {/* Header */}
      <div
        style={{
          borderBottom: "1px solid #1E2740",
          padding: "12px 20px",
          display: "flex",
          alignItems: "center",
          gap: 10,
        }}
      >
        <div
          style={{
            width: 7,
            height: 7,
            borderRadius: "50%",
            background: "#00D4FF",
            boxShadow: "0 0 8px #00D4FF",
          }}
        />
        <span
          style={{
            fontSize: 11,
            color: "#6B7FA3",
            letterSpacing: "0.14em",
            textTransform: "uppercase",
          }}
        >
          FEM Thermal Analyzer
        </span>
        <span
          style={{
            marginLeft: "auto",
            fontSize: 10,
            color: "#1E2740",
            fontFamily: "monospace",
          }}
        >
          aircraft-engine-fem v0.1.0
        </span>
      </div>

      <div style={{ display: "flex", height: "calc(100vh - 45px)" }}>
        <ControlPanel
          onRun={handleRun}
          isLoading={isLoading}
          onParamsChange={setPreviewParams}
          onCancel={handleCancel}
          statusLabel={
            runPhase === "queued"
              ? `Queued${queuePosition ? ` (${queuePosition})` : ""}`
              : runPhase === "running"
                ? "Solving..."
                : undefined
          }
        />

        <main
          style={{
            flex: 1,
            padding: 20,
            overflowY: "auto",
            display: "flex",
            flexDirection: "column",
            gap: 16,
          }}
        >
          {error && (
            <div
              style={{
                padding: "12px 16px",
                background: "#FF4D0022",
                border: "1px solid #FF4D00",
                borderRadius: 6,
                color: "#FF4D00",
                fontSize: 12,
              }}
            >
              [ERROR] {error}
            </div>
          )}

          {!result && !isLoading && compareSeries.length < 2 && (
            <MeshPreview params={previewParams} />
          )}

          {result && (
            <div
              style={{
                display: "flex",
                alignItems: "center",
                gap: 8,
                fontSize: 11,
                color: result.solverInfo.converged ? "#00D4FF" : "#FF4D00",
              }}
            >
              <span>
                {result.solverInfo.converged
                  ? "✓ Converged"
                  : "✗ Not converged"}
              </span>
              <span style={{ color: "#6B7FA3", fontFamily: "monospace" }}>
                {result.solverInfo.iterations} iter · ΔT{" "}
                {result.solverInfo.finalDeltaT.toExponential(2)}
              </span>
              <button
                onClick={handleExportCsv}
                style={{
                  marginLeft: "auto",
                  padding: "5px 10px",
                  background: "transparent",
                  border: "1px solid #00D4FF33",
                  borderRadius: 3,
                  color: "#00D4FF",
                  fontSize: 10,
                  cursor: "pointer",
                }}
              >
                Export CSV
              </button>
            </div>
          )}

          {compareSeries.length >= 2 && <CompareChart series={compareSeries} />}

          {result1D && (
            <>
              {isTransient && (
                <TimeScrubber
                  times={transientInfo!.history.map((h) => h.time)}
                  value={scrubIndex}
                  onChange={setScrubIndex}
                />
              )}

              <HeatmapViz nodes={displayNodes} />

              {isTransient && (
                <TransientChart
                  transient={transientInfo!}
                  highlightTime={transientInfo!.history[scrubIndex].time}
                />
              )}

              <ResultCharts
                nodes={displayNodes}
                elements={result1D.elements}
                fluxPinned={!isFinalFrame}
              />
              <NodeTable nodes={displayNodes} elements={result1D.elements} />
            </>
          )}

          {result && isResult2D(result) && (
            <>
              <Heatmap2D
                nodes={result.nodes}
                nx={result.parameters.nx}
                ny={result.parameters.ny}
                width={result.parameters.width}
                height={result.parameters.height}
              />
              <NodeTable2D nodes={result.nodes} elements={result.elements} />
            </>
          )}

          {result && isResult3D(result) && (
            <>
              <Viz3D result={result} />
              <ResultSummary3D result={result} />
              <NodeTable3D nodes={result.nodes} elements={result.elements} />
            </>
          )}
        </main>

        <RunHistoryPanel
          runs={runs}
          selectedIds={selectedRunIds}
          onToggleSelect={toggleRunSelection}
          onClearAll={handleClearAll}
          currentRunId={result?.runId ?? null}
          isLoading={isLoading}
        />
      </div>
    </div>
  );
}
