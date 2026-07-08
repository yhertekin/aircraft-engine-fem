interface Props {
  times: number[];
  value: number;
  onChange: (index: number) => void;
}

export default function TimeScrubber({ times, value, onChange }: Props) {
  const isFinal = value === times.length - 1;

  return (
    <div
      style={{
        background: "#0F1525",
        border: "1px solid #1E2740",
        borderRadius: 8,
        padding: "14px 18px",
        display: "flex",
        alignItems: "center",
        gap: 14,
      }}
    >
      <span
        style={{
          fontSize: 10,
          color: "#6B7FA3",
          letterSpacing: "0.12em",
          textTransform: "uppercase",
          whiteSpace: "nowrap",
        }}
      >
        t = {times[value].toFixed(2)}s
      </span>
      <input
        type="range"
        min={0}
        max={times.length - 1}
        step={1}
        value={value}
        onChange={(e) => onChange(parseInt(e.target.value, 10))}
        style={{ flex: 1, accentColor: "#00D4FF" }}
      />
      <button
        onClick={() => onChange(times.length - 1)}
        disabled={isFinal}
        style={{
          padding: "5px 10px",
          background: isFinal ? "#1E2740" : "transparent",
          border: `1px solid ${isFinal ? "#1E2740" : "#00D4FF33"}`,
          borderRadius: 3,
          color: isFinal ? "#6B7FA3" : "#00D4FF",
          fontSize: 10,
          cursor: isFinal ? "default" : "pointer",
        }}
      >
        Final
      </button>
    </div>
  );
}
