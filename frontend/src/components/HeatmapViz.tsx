import type { SimulationNode } from "../types/simulation";

function tempToColor(temp: number, min: number, max: number): string {
  const r = Math.max(0, Math.min(1, (temp - min) / (max - min)));
  let rr: number, g: number, b: number;
  if (r < 0.25) {
    const t = r / 0.25;
    rr = 0;
    g = Math.round(100 + t * 100);
    b = 255;
  } else if (r < 0.5) {
    const t = (r - 0.25) / 0.25;
    rr = Math.round(t * 255);
    g = 200;
    b = Math.round(255 - t * 255);
  } else if (r < 0.75) {
    const t = (r - 0.5) / 0.25;
    rr = 255;
    g = Math.round(200 - t * 100);
    b = 0;
  } else {
    const t = (r - 0.75) / 0.25;
    rr = 255;
    g = Math.round(100 - t * 100);
    b = 0;
  }
  return `rgb(${rr},${g},${b})`;
}

interface Props {
  nodes: SimulationNode[];
}

export default function HeatmapViz({ nodes }: Props) {
  const temps = nodes.map((n) => n.temperature);
  const minT = Math.min(...temps);
  const maxT = Math.max(...temps);

  const gradient = nodes
    .map(
      (n, i) =>
        `${tempToColor(n.temperature, minT, maxT)} ${((i / (nodes.length - 1)) * 100).toFixed(1)}%`,
    )
    .join(", ");

  return (
    <div
      style={{
        background: "#0F1525",
        border: "1px solid #1E2740",
        borderRadius: 8,
        padding: "18px 24px",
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
        Rod Heatmap
      </span>

      <div
        style={{
          display: "flex",
          alignItems: "center",
          gap: 8,
          margin: "14px 0 10px",
        }}
      >
        <span
          style={{ fontSize: 10, color: "#6B7FA3", fontFamily: "monospace" }}
        >
          {minT.toFixed(0)}°C
        </span>
        <div
          style={{
            flex: 1,
            height: 7,
            borderRadius: 3,
            background:
              "linear-gradient(to right,#0064FF,#00C8FF,#FFAA00,#FF6400,#FF0000)",
          }}
        />
        <span
          style={{ fontSize: 10, color: "#6B7FA3", fontFamily: "monospace" }}
        >
          {maxT.toFixed(0)}°C
        </span>
      </div>

      <div style={{ position: "relative", height: 54 }}>
        <div
          style={{
            height: 36,
            borderRadius: 5,
            background: `linear-gradient(to right,${gradient})`,
            position: "relative",
          }}
        >
          {nodes.map((n, i) => (
            <div
              key={i}
              title={`${n.temperature.toFixed(1)}°C`}
              style={{
                position: "absolute",
                left: `${(i / (nodes.length - 1)) * 100}%`,
                top: "50%",
                transform: "translate(-50%,-50%)",
                width: 10,
                height: 10,
                borderRadius: "50%",
                background: "#0A0E1A",
                border: "2px solid rgba(255,255,255,0.85)",
              }}
            />
          ))}
        </div>
        <div
          style={{
            display: "flex",
            justifyContent: "space-between",
            marginTop: 6,
          }}
        >
          {nodes.map((n) => (
            <span
              key={n.id}
              style={{ fontSize: 9, color: "#6B7FA3", fontFamily: "monospace" }}
            >
              {n.position.toFixed(2)}m
            </span>
          ))}
        </div>
      </div>
    </div>
  );
}
