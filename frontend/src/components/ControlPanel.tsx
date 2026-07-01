import { useState } from "react";
import type { SimulationParams } from "../types/simulation";

const MATERIALS = [
  { name: "Steel", k: 50 },
  { name: "Aluminum", k: 205 },
  { name: "Titanium", k: 22 },
  { name: "Inconel 718", k: 11 },
];

interface Props {
  onRun: (params: SimulationParams) => void;
  isLoading: boolean;
}

export default function ControlPanel({ onRun, isLoading }: Props) {
  const [params, setParams] = useState<SimulationParams>({
    nodes: 4,
    length: 3.0,
    conductivity: 50.0,
    hotEnd: 100.0,
    coldEnd: 25.0,
  });

  const set = (key: keyof SimulationParams, value: number) =>
    setParams((p) => ({ ...p, [key]: value }));

  return (
    <aside
      style={{
        width: 260,
        borderRight: "1px solid #1E2740",
        padding: "20px 16px",
        display: "flex",
        flexDirection: "column",
        gap: 14,
      }}
    >
      <span
        style={{
          fontSize: 10,
          color: "#6B7FA3",
          letterSpacing: "0.14em",
          textTransform: "uppercase",
        }}
      >
        Simulation Parameters
      </span>

      {(
        [
          { label: "Hot End (°C)", key: "hotEnd", min: 0, max: 2000, step: 10 },
          {
            label: "Cold End (°C)",
            key: "coldEnd",
            min: -50,
            max: 500,
            step: 5,
          },
          { label: "Nodes", key: "nodes", min: 2, max: 20, step: 1 },
          {
            label: "Conductivity W/m·K",
            key: "conductivity",
            min: 1,
            max: 400,
            step: 1,
          },
          { label: "Length (m)", key: "length", min: 0.5, max: 20, step: 0.5 },
        ] as const
      ).map(({ label, key, min, max, step }) => (
        <div key={key}>
          <div
            style={{
              display: "flex",
              justifyContent: "space-between",
              marginBottom: 4,
            }}
          >
            <span style={{ fontSize: 11, color: "#6B7FA3" }}>{label}</span>
            <span
              style={{
                fontSize: 11,
                color: "#00D4FF",
                fontFamily: "monospace",
              }}
            >
              {params[key]}
            </span>
          </div>
          <input
            type="range"
            min={min}
            max={max}
            step={step}
            value={params[key]}
            onChange={(e) => set(key, parseFloat(e.target.value))}
            style={{ width: "100%", accentColor: "#00D4FF" }}
          />
        </div>
      ))}

      <button
        onClick={() => onRun(params)}
        disabled={isLoading}
        style={{
          padding: "11px",
          marginTop: 4,
          background: isLoading ? "#1E2740" : "#00D4FF",
          color: isLoading ? "#6B7FA3" : "#0A0E1A",
          border: "none",
          borderRadius: 4,
          fontSize: 11,
          fontWeight: 700,
          letterSpacing: "0.1em",
          textTransform: "uppercase",
          cursor: isLoading ? "wait" : "pointer",
        }}
      >
        {isLoading ? "⟳  Solving..." : "▶  Run Simulation"}
      </button>

      <div style={{ borderTop: "1px solid #1E2740", paddingTop: 14 }}>
        <span
          style={{
            fontSize: 10,
            color: "#6B7FA3",
            letterSpacing: "0.12em",
            textTransform: "uppercase",
          }}
        >
          Material Presets
        </span>
        <div
          style={{
            marginTop: 10,
            display: "flex",
            flexDirection: "column",
            gap: 5,
          }}
        >
          {MATERIALS.map(({ name, k }) => (
            <button
              key={name}
              onClick={() => set("conductivity", k)}
              style={{
                display: "flex",
                justifyContent: "space-between",
                padding: "7px 10px",
                background:
                  params.conductivity === k ? "#1E2740" : "transparent",
                border: `1px solid ${params.conductivity === k ? "#00D4FF33" : "#1E2740"}`,
                borderRadius: 3,
                color: params.conductivity === k ? "#00D4FF" : "#6B7FA3",
                fontSize: 11,
                cursor: "pointer",
              }}
            >
              <span>{name}</span>
              <span style={{ fontFamily: "monospace" }}>{k} W/m·K</span>
            </button>
          ))}
        </div>
      </div>
    </aside>
  );
}
