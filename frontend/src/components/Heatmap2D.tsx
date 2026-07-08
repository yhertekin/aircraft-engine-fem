import type { SimulationNode2D } from "../types/simulation";
import { tempToColor } from "../utils/color";

interface Props {
  nodes: SimulationNode2D[];
  nx: number;
  ny: number;
  width: number;
  height: number;
}

export default function Heatmap2D({ nodes, nx, ny, width, height }: Props) {
  const temps = nodes.map((n) => n.temperature);
  const minT = Math.min(...temps);
  const maxT = Math.max(...temps);

  const grid: (SimulationNode2D | undefined)[][] = Array.from(
    { length: ny },
    () => Array(nx).fill(undefined),
  );
  for (const n of nodes) {
    const col = Math.round((n.x / width) * (nx - 1));
    const row = Math.round((n.y / height) * (ny - 1));
    grid[row][col] = n;
  }

  const rows = Array.from({ length: ny }, (_, i) => ny - 1 - i); // top (y=max) first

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
        Plate Heatmap
      </span>

      <div
        style={{
          display: "flex",
          alignItems: "center",
          gap: 8,
          margin: "14px 0 10px",
        }}
      >
        <span style={{ fontSize: 10, color: "#6B7FA3", fontFamily: "monospace" }}>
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
        <span style={{ fontSize: 10, color: "#6B7FA3", fontFamily: "monospace" }}>
          {maxT.toFixed(0)}°C
        </span>
      </div>

      <div
        style={{
          display: "grid",
          gridTemplateColumns: `repeat(${nx}, 1fr)`,
          gap: 2,
          aspectRatio: `${width} / ${height}`,
        }}
      >
        {rows.flatMap((row) =>
          Array.from({ length: nx }, (_, col) => {
            const node = grid[row][col];
            const color = node ? tempToColor(node.temperature, minT, maxT) : "#0A0E1A";
            return (
              <div
                key={`${row}-${col}`}
                title={
                  node
                    ? `(${node.x.toFixed(2)}, ${node.y.toFixed(2)}) — ${node.temperature.toFixed(1)}°C`
                    : undefined
                }
                style={{ background: color, borderRadius: 2 }}
              />
            );
          }),
        )}
      </div>
    </div>
  );
}
