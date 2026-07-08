import { useState } from "react";
import Slider from "./Slider";

interface Props {
  heatGen: number;
  kTempCoeff: number;
  kRefTemp: number;
  onChange: (patch: {
    heatGen?: number;
    kTempCoeff?: number;
    kRefTemp?: number;
  }) => void;
}

export default function AdvancedPhysicsSection({
  heatGen,
  kTempCoeff,
  kRefTemp,
  onChange,
}: Props) {
  const [expanded, setExpanded] = useState(false);

  return (
    <div style={{ borderTop: "1px solid #1E2740", paddingTop: 14 }}>
      <button
        onClick={() => setExpanded((e) => !e)}
        style={{
          width: "100%",
          display: "flex",
          justifyContent: "space-between",
          alignItems: "center",
          background: "transparent",
          border: "none",
          padding: 0,
          cursor: "pointer",
        }}
      >
        <span
          style={{
            fontSize: 10,
            color: "#6B7FA3",
            letterSpacing: "0.12em",
            textTransform: "uppercase",
          }}
        >
          Advanced Physics
        </span>
        <span style={{ fontSize: 12, color: "#6B7FA3" }}>
          {expanded ? "−" : "+"}
        </span>
      </button>

      {expanded && (
        <div
          style={{
            marginTop: 10,
            display: "flex",
            flexDirection: "column",
            gap: 12,
          }}
        >
          <Slider
            label="Heat Generation (W/m)"
            value={heatGen}
            min={0}
            max={50000}
            step={100}
            onChange={(v) => onChange({ heatGen: v })}
          />
          <Slider
            label="k Temp. Coefficient (1/°C)"
            value={kTempCoeff}
            min={-0.01}
            max={0.01}
            step={0.0001}
            onChange={(v) => onChange({ kTempCoeff: v })}
          />
          <Slider
            label="k Reference Temp (°C)"
            value={kRefTemp}
            min={-50}
            max={500}
            step={5}
            onChange={(v) => onChange({ kRefTemp: v })}
          />
        </div>
      )}
    </div>
  );
}
