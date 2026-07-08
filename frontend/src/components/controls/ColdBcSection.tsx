import type { ColdBcType, SimulationParams } from "../../types/simulation";
import Slider from "./Slider";

const OPTIONS: { value: ColdBcType; label: string }[] = [
  { value: "dirichlet", label: "Fixed Temp" },
  { value: "convective", label: "Convective" },
  { value: "radiative", label: "Radiative" },
];

interface Props {
  coldBcType: ColdBcType;
  convH: number;
  emissivity: number;
  onChange: (patch: Partial<SimulationParams>) => void;
}

export default function ColdBcSection({
  coldBcType,
  convH,
  emissivity,
  onChange,
}: Props) {
  return (
    <div style={{ borderTop: "1px solid #1E2740", paddingTop: 14 }}>
      <span
        style={{
          fontSize: 10,
          color: "#6B7FA3",
          letterSpacing: "0.12em",
          textTransform: "uppercase",
        }}
      >
        Cold End Boundary
      </span>
      <div style={{ display: "flex", gap: 5, marginTop: 10 }}>
        {OPTIONS.map(({ value, label }) => (
          <button
            key={value}
            onClick={() => onChange({ coldBcType: value })}
            style={{
              flex: 1,
              padding: "7px 4px",
              background: coldBcType === value ? "#1E2740" : "transparent",
              border: `1px solid ${coldBcType === value ? "#00D4FF33" : "#1E2740"}`,
              borderRadius: 3,
              color: coldBcType === value ? "#00D4FF" : "#6B7FA3",
              fontSize: 10,
              cursor: "pointer",
            }}
          >
            {label}
          </button>
        ))}
      </div>

      {coldBcType === "convective" && (
        <div style={{ marginTop: 10 }}>
          <Slider
            label="Film Coeff. h (W/m²K)"
            value={convH}
            min={1}
            max={200}
            step={1}
            onChange={(v) => onChange({ convH: v })}
          />
        </div>
      )}

      {coldBcType === "radiative" && (
        <div style={{ marginTop: 10 }}>
          <Slider
            label="Emissivity"
            value={emissivity}
            min={0.05}
            max={1}
            step={0.05}
            onChange={(v) => onChange({ emissivity: v })}
          />
        </div>
      )}
    </div>
  );
}
