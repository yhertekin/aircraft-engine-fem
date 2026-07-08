import type { SideBcType } from "../../types/simulation";
import Slider from "./Slider";

const OPTIONS: { value: SideBcType; label: string }[] = [
  { value: "dirichlet", label: "Fixed Temp" },
  { value: "convective", label: "Convective" },
  { value: "insulated", label: "Insulated" },
];

interface Props {
  label: string;
  bcType: SideBcType;
  value: number;
  h: number;
  onChange: (patch: {
    bcType?: SideBcType;
    value?: number;
    h?: number;
  }) => void;
}

export default function SideBcSection({
  label,
  bcType,
  value,
  h,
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
        {label}
      </span>
      <div style={{ display: "flex", gap: 5, marginTop: 10 }}>
        {OPTIONS.map((opt) => (
          <button
            key={opt.value}
            onClick={() => onChange({ bcType: opt.value })}
            style={{
              flex: 1,
              padding: "7px 4px",
              background: bcType === opt.value ? "#1E2740" : "transparent",
              border: `1px solid ${bcType === opt.value ? "#00D4FF33" : "#1E2740"}`,
              borderRadius: 3,
              color: bcType === opt.value ? "#00D4FF" : "#6B7FA3",
              fontSize: 10,
              cursor: "pointer",
            }}
          >
            {opt.label}
          </button>
        ))}
      </div>

      {bcType !== "insulated" && (
        <div style={{ marginTop: 10 }}>
          <Slider
            label={bcType === "dirichlet" ? "Temperature (°C)" : "Ambient Temp (°C)"}
            value={value}
            min={-50}
            max={2000}
            step={5}
            onChange={(v) => onChange({ value: v })}
          />
        </div>
      )}

      {bcType === "convective" && (
        <div style={{ marginTop: 10 }}>
          <Slider
            label="Film Coeff. h (W/m²K)"
            value={h}
            min={1}
            max={200}
            step={1}
            onChange={(v) => onChange({ h: v })}
          />
        </div>
      )}
    </div>
  );
}
