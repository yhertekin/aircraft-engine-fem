import { useRef } from "react";
import {
  LineChart,
  Line,
  BarChart,
  Bar,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  ResponsiveContainer,
} from "recharts";
import type { SimulationNode, SimulationElement } from "../types/simulation";
import ChartExportButton from "./ChartExportButton";

interface Props {
  nodes: SimulationNode[];
  elements: SimulationElement[];
  fluxPinned?: boolean;
}

const gridColor = "#1E2740";
const axisColor = "#6B7FA3";
const tooltipStyle = {
  contentStyle: {
    background: "#0F1525",
    border: "1px solid #1E2740",
    borderRadius: 4,
    fontSize: 11,
  },
};

export default function ResultCharts({ nodes, elements, fluxPinned }: Props) {
  const tempCardRef = useRef<HTMLDivElement>(null);
  const fluxCardRef = useRef<HTMLDivElement>(null);

  const nodeData = nodes.map((n) => ({
    pos: n.position.toFixed(2) + "m",
    temp: parseFloat(n.temperature.toFixed(2)),
  }));

  const elemData = elements.map((e) => ({
    name: `E${e.id}`,
    flux: parseFloat(Math.abs(e.heatFlux).toFixed(2)),
  }));

  return (
    <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 14 }}>
      <div
        ref={tempCardRef}
        style={{
          background: "#0F1525",
          border: "1px solid #1E2740",
          borderRadius: 8,
          padding: 18,
        }}
      >
        <div style={{ display: "flex", justifyContent: "space-between", alignItems: "center" }}>
          <span
            style={{
              fontSize: 10,
              color: axisColor,
              letterSpacing: "0.14em",
              textTransform: "uppercase",
            }}
          >
            Temperature Distribution
          </span>
          <ChartExportButton
            containerRef={tempCardRef}
            baseFilename="thermal-temp-distribution"
          />
        </div>
        <ResponsiveContainer width="100%" height={200}>
          <LineChart data={nodeData} style={{ marginTop: 12 }}>
            <CartesianGrid strokeDasharray="3 3" stroke={gridColor} />
            <XAxis dataKey="pos" stroke={axisColor} tick={{ fontSize: 9 }} />
            <YAxis stroke={axisColor} tick={{ fontSize: 9 }} />
            <Tooltip {...tooltipStyle} />
            <Line
              type="monotone"
              dataKey="temp"
              name="Temp (°C)"
              stroke="#00D4FF"
              strokeWidth={2}
              dot={{ fill: "#00D4FF", r: 4 }}
              isAnimationActive={false}
            />
          </LineChart>
        </ResponsiveContainer>
      </div>

      <div
        ref={fluxCardRef}
        style={{
          background: "#0F1525",
          border: "1px solid #1E2740",
          borderRadius: 8,
          padding: 18,
        }}
      >
        <div style={{ display: "flex", justifyContent: "space-between", alignItems: "center" }}>
          <span
            style={{
              fontSize: 10,
              color: axisColor,
              letterSpacing: "0.14em",
              textTransform: "uppercase",
            }}
          >
            Heat Flux per Element
            {fluxPinned && (
              <span style={{ color: "#6B7FA3", textTransform: "none", letterSpacing: 0 }}>
                {" "}(final state)
              </span>
            )}
          </span>
          <ChartExportButton
            containerRef={fluxCardRef}
            baseFilename="thermal-flux-per-element"
          />
        </div>
        <ResponsiveContainer width="100%" height={200}>
          <BarChart data={elemData} style={{ marginTop: 12 }}>
            <CartesianGrid strokeDasharray="3 3" stroke={gridColor} />
            <XAxis dataKey="name" stroke={axisColor} tick={{ fontSize: 9 }} />
            <YAxis stroke={axisColor} tick={{ fontSize: 9 }} />
            <Tooltip {...tooltipStyle} />
            <Bar
              dataKey="flux"
              name="Heat Flux (W/m²)"
              fill="#FF640088"
              stroke="#FF6400"
              isAnimationActive={false}
              radius={[3, 3, 0, 0]}
            />
          </BarChart>
        </ResponsiveContainer>
      </div>
    </div>
  );
}
