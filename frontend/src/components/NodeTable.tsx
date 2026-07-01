import type { SimulationNode, SimulationElement } from "../types/simulation";

function thermalState(ratio: number) {
  if (ratio > 0.75) return { label: "Critical", color: "#FF4D00" };
  if (ratio > 0.5) return { label: "Hot", color: "#FFAA00" };
  if (ratio > 0.25) return { label: "Warm", color: "#00D4FF" };
  return { label: "Cold", color: "#6B7FA3" };
}

interface Props {
  nodes: SimulationNode[];
  elements: SimulationElement[];
}

export default function NodeTable({ nodes, elements }: Props) {
  const temps = nodes.map((n) => n.temperature);
  const minT = Math.min(...temps);
  const maxT = Math.max(...temps);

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
        Node Data
      </span>

      <table
        style={{
          width: "100%",
          borderCollapse: "collapse",
          fontSize: 12,
          marginTop: 12,
        }}
      >
        <thead>
          <tr style={{ borderBottom: "1px solid #1E2740" }}>
            {["Node", "Position (m)", "Temperature (°C)", "State"].map((h) => (
              <th
                key={h}
                style={{
                  padding: "7px 10px",
                  textAlign: "left",
                  fontSize: 10,
                  color: "#6B7FA3",
                  fontWeight: 500,
                }}
              >
                {h}
              </th>
            ))}
          </tr>
        </thead>
        <tbody>
          {nodes.map((n) => {
            const ratio = (n.temperature - minT) / (maxT - minT);
            const state = thermalState(ratio);
            return (
              <tr key={n.id} style={{ borderBottom: "1px solid #0A0E1A" }}>
                <td
                  style={{
                    padding: "9px 10px",
                    color: "#6B7FA3",
                    fontFamily: "monospace",
                  }}
                >
                  N{n.id}
                </td>
                <td style={{ padding: "9px 10px", fontFamily: "monospace" }}>
                  {n.position.toFixed(3)}
                </td>
                <td
                  style={{
                    padding: "9px 10px",
                    fontFamily: "monospace",
                    color: "#E8EFF8",
                  }}
                >
                  {n.temperature.toFixed(1)}
                </td>
                <td style={{ padding: "9px 10px" }}>
                  <span
                    style={{
                      padding: "2px 7px",
                      borderRadius: 3,
                      fontSize: 10,
                      background: state.color + "22",
                      color: state.color,
                    }}
                  >
                    {state.label}
                  </span>
                </td>
              </tr>
            );
          })}
        </tbody>
      </table>

      <div
        style={{
          marginTop: 14,
          borderTop: "1px solid #1E2740",
          paddingTop: 14,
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
          Element Summary
        </span>
        <div
          style={{ display: "flex", gap: 8, marginTop: 10, flexWrap: "wrap" }}
        >
          {elements.map((e) => (
            <div
              key={e.id}
              style={{
                flex: 1,
                minWidth: 80,
                padding: "10px 12px",
                background: "#0A0E1A",
                border: "1px solid #1E2740",
                borderRadius: 5,
              }}
            >
              <div style={{ fontSize: 10, color: "#6B7FA3", marginBottom: 4 }}>
                Element {e.id}
              </div>
              <div
                style={{
                  fontFamily: "monospace",
                  fontSize: 13,
                  color: "#FF6400",
                }}
              >
                {Math.abs(e.heatFlux).toFixed(0)} W/m²
              </div>
              <div style={{ fontSize: 9, color: "#2A3555", marginTop: 3 }}>
                {e.from.toFixed(2)}m → {e.to.toFixed(2)}m
              </div>
            </div>
          ))}
        </div>
      </div>
    </div>
  );
}
