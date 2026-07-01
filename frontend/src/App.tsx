import { useState } from "react";
import type { SimulationParams, SimulationResult } from "./types/simulation";
import { runSimulation } from "./api/simulation";
import ControlPanel from "./components/ControlPanel";
import HeatmapViz from "./components/HeatmapViz";
import ResultCharts from "./components/ResultCharts";
import NodeTable from "./components/NodeTable";

export default function App() {
  const [result, setResult] = useState<SimulationResult | null>(null);
  const [isLoading, setIsLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const handleRun = async (params: SimulationParams) => {
    setIsLoading(true);
    setError(null);
    try {
      const data = await runSimulation(params);
      setResult(data);
    } catch (e: unknown) {
      setError(e instanceof Error ? e.message : "Unknown error");
    } finally {
      setIsLoading(false);
    }
  };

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
        <ControlPanel onRun={handleRun} isLoading={isLoading} />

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

          {!result && !isLoading && (
            <div
              style={{
                flex: 1,
                display: "flex",
                flexDirection: "column",
                alignItems: "center",
                justifyContent: "center",
                gap: 12,
                color: "#6B7FA3",
              }}
            >
              <span style={{ fontSize: 40, opacity: 0.08 }}>⬡</span>
              <span style={{ fontSize: 13 }}>
                Configure parameters and run the simulation
              </span>
            </div>
          )}

          {result && (
            <>
              <HeatmapViz nodes={result.nodes} />
              <ResultCharts nodes={result.nodes} elements={result.elements} />
              <NodeTable nodes={result.nodes} elements={result.elements} />
            </>
          )}
        </main>
      </div>
    </div>
  );
}
