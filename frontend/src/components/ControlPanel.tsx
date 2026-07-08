import { useState } from "react";
import type { SimulationParams } from "../types/simulation";
import { MATERIALS } from "../constants/materials";
import { DEFAULT_PARAMS } from "../constants/simulation";
import Slider from "./controls/Slider";
import ColdBcSection from "./controls/ColdBcSection";
import AdvancedPhysicsSection from "./controls/AdvancedPhysicsSection";
import TransientSection from "./controls/TransientSection";
import DimensionSelector from "./controls/DimensionSelector";
import Controls2D from "./controls/Controls2D";
import Controls3D from "./controls/Controls3D";

interface Props {
  onRun: (params: SimulationParams) => void;
  isLoading: boolean;
  onParamsChange?: (params: SimulationParams) => void;
  onCancel?: () => void;
  statusLabel?: string;
}

export default function ControlPanel({
  onRun,
  isLoading,
  onParamsChange,
  onCancel,
  statusLabel,
}: Props) {
  const [params, setParams] = useState<SimulationParams>(DEFAULT_PARAMS);

  const patch = (p: Partial<SimulationParams>) => {
    const next = { ...params, ...p };
    setParams(next);
    onParamsChange?.(next);
  };

  return (
    <aside
      style={{
        width: 260,
        borderRight: "1px solid #1E2740",
        padding: "20px 16px",
        display: "flex",
        flexDirection: "column",
        gap: 14,
        overflowY: "auto",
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

      <DimensionSelector dim={params.dim} onChange={(d) => patch({ dim: d })} />

      {params.dim === 1 && (
        <>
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
            <Slider
              key={key}
              label={label}
              value={params[key]}
              min={min}
              max={max}
              step={step}
              onChange={(v) => patch({ [key]: v })}
            />
          ))}

          <ColdBcSection
            coldBcType={params.coldBcType}
            convH={params.convH}
            emissivity={params.emissivity}
            onChange={patch}
          />

          <AdvancedPhysicsSection
            heatGen={params.heatGen}
            kTempCoeff={params.kTempCoeff}
            kRefTemp={params.kRefTemp}
            onChange={patch}
          />

          <TransientSection
            transient={params.transient}
            dt={params.dt}
            numSteps={params.numSteps}
            density={params.density}
            specificHeat={params.specificHeat}
            initialTemp={params.initialTemp}
            onChange={patch}
          />
        </>
      )}

      {params.dim === 2 && <Controls2D params={params} onChange={patch} />}
      {params.dim === 3 && <Controls3D params={params} onChange={patch} />}

      <button
        onClick={() => (isLoading ? onCancel?.() : onRun(params))}
        style={{
          padding: "11px",
          marginTop: 4,
          background: isLoading ? "#1E2740" : "#00D4FF",
          color: isLoading ? "#FF4D00" : "#0A0E1A",
          border: isLoading ? "1px solid #FF4D0055" : "none",
          borderRadius: 4,
          fontSize: 11,
          fontWeight: 700,
          letterSpacing: "0.1em",
          textTransform: "uppercase",
          cursor: "pointer",
        }}
      >
        {isLoading ? `✕  ${statusLabel ?? "Cancel"}` : "▶  Run Simulation"}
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
          {MATERIALS.map(({ name, k, density, specificHeat }) => (
            <button
              key={name}
              onClick={() =>
                patch(
                  params.dim === 1
                    ? { conductivity: k, density, specificHeat }
                    : { conductivity: k },
                )
              }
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
