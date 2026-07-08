import type { SimulationResult3D } from "../types/simulation";

interface Props {
  result: SimulationResult3D;
}

export default function ResultSummary3D({ result }: Props) {
  const temps = result.nodes.map((n) => n.temperature);
  const minT = Math.min(...temps);
  const maxT = Math.max(...temps);
  const meanT = temps.reduce((a, b) => a + b, 0) / temps.length;

  const stats = [
    { label: "Min Temp", value: `${minT.toFixed(1)}°C` },
    { label: "Max Temp", value: `${maxT.toFixed(1)}°C` },
    { label: "Mean Temp", value: `${meanT.toFixed(1)}°C` },
    { label: "Nodes", value: result.nodes.length.toLocaleString() },
    { label: "Elements", value: result.elements.length.toLocaleString() },
    { label: "Converged", value: result.solverInfo.converged ? "Yes" : "No" },
  ];

  return (
    <div
      style={{
        background: "#0F1525",
        border: "1px solid #1E2740",
        borderRadius: 8,
        padding: 18,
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
        3D Result Summary
      </span>
      <div style={{ display: "flex", gap: 8, marginTop: 12, flexWrap: "wrap" }}>
        {stats.map((s) => (
          <div
            key={s.label}
            style={{
              flex: 1,
              minWidth: 110,
              padding: "10px 12px",
              background: "#0A0E1A",
              border: "1px solid #1E2740",
              borderRadius: 5,
            }}
          >
            <div style={{ fontSize: 10, color: "#6B7FA3", marginBottom: 4 }}>{s.label}</div>
            <div style={{ fontFamily: "monospace", fontSize: 14, color: "#E8EFF8" }}>
              {s.value}
            </div>
          </div>
        ))}
      </div>
    </div>
  );
}
