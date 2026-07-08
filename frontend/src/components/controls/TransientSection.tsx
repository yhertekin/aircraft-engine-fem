import Slider from "./Slider";

interface Props {
  transient: boolean;
  dt: number;
  numSteps: number;
  density: number;
  specificHeat: number;
  initialTemp: number;
  onChange: (patch: {
    transient?: boolean;
    dt?: number;
    numSteps?: number;
    density?: number;
    specificHeat?: number;
    initialTemp?: number;
  }) => void;
}

export default function TransientSection({
  transient,
  dt,
  numSteps,
  density,
  specificHeat,
  initialTemp,
  onChange,
}: Props) {
  return (
    <div style={{ borderTop: "1px solid #1E2740", paddingTop: 14 }}>
      <button
        onClick={() => onChange({ transient: !transient })}
        style={{
          width: "100%",
          display: "flex",
          justifyContent: "space-between",
          alignItems: "center",
          padding: "7px 10px",
          background: transient ? "#1E2740" : "transparent",
          border: `1px solid ${transient ? "#00D4FF33" : "#1E2740"}`,
          borderRadius: 3,
          color: transient ? "#00D4FF" : "#6B7FA3",
          fontSize: 11,
          cursor: "pointer",
        }}
      >
        <span
          style={{
            letterSpacing: "0.1em",
            textTransform: "uppercase",
            fontSize: 10,
          }}
        >
          Transient Analysis
        </span>
        <span>{transient ? "ON" : "OFF"}</span>
      </button>

      {transient && (
        <div
          style={{
            marginTop: 10,
            display: "flex",
            flexDirection: "column",
            gap: 12,
          }}
        >
          <Slider
            label="Time Step dt (s)"
            value={dt}
            min={0.1}
            max={10}
            step={0.1}
            onChange={(v) => onChange({ dt: v })}
          />
          <Slider
            label="Number of Steps"
            value={numSteps}
            min={10}
            max={500}
            step={10}
            onChange={(v) => onChange({ numSteps: v })}
          />
          <Slider
            label="Density (kg/m³)"
            value={density}
            min={100}
            max={20000}
            step={50}
            onChange={(v) => onChange({ density: v })}
          />
          <Slider
            label="Specific Heat (J/kg·K)"
            value={specificHeat}
            min={100}
            max={2000}
            step={10}
            onChange={(v) => onChange({ specificHeat: v })}
          />
          <Slider
            label="Initial Temp (°C)"
            value={initialTemp}
            min={-50}
            max={500}
            step={5}
            onChange={(v) => onChange({ initialTemp: v })}
          />
        </div>
      )}
    </div>
  );
}
