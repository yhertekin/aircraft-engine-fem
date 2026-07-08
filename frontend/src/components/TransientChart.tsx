import { useRef } from "react";
import {
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  ReferenceLine,
  ResponsiveContainer,
} from "recharts";
import type { TransientInfo } from "../types/simulation";
import ChartExportButton from "./ChartExportButton";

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

interface Props {
  transient: TransientInfo;
  highlightTime?: number;
}

export default function TransientChart({ transient, highlightTime }: Props) {
  const cardRef = useRef<HTMLDivElement>(null);
  const nodeCount = transient.history[0]?.temperatures.length ?? 0;

  const data = transient.history.map((snap) => {
    const row: Record<string, number> = { time: snap.time };
    snap.temperatures.forEach((t, i) => {
      row[`node${i}`] = t;
    });
    return row;
  });

  const colorFor = (i: number) =>
    `hsl(${Math.round((i * 300) / Math.max(1, nodeCount - 1))}, 80%, 60%)`;

  return (
    <div
      ref={cardRef}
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
          Temperature vs. Time
        </span>
        <ChartExportButton containerRef={cardRef} baseFilename="thermal-temp-vs-time" />
      </div>
      <ResponsiveContainer width="100%" height={220}>
        <LineChart data={data} style={{ marginTop: 12 }}>
          <CartesianGrid strokeDasharray="3 3" stroke={gridColor} />
          <XAxis
            dataKey="time"
            stroke={axisColor}
            tick={{ fontSize: 9 }}
            label={{ value: "s", position: "insideBottomRight", fontSize: 9, fill: axisColor }}
          />
          <YAxis stroke={axisColor} tick={{ fontSize: 9 }} />
          <Tooltip {...tooltipStyle} />
          {highlightTime !== undefined && (
            <ReferenceLine
              x={highlightTime}
              stroke="#00D4FF"
              strokeDasharray="3 3"
            />
          )}
          {Array.from({ length: nodeCount }, (_, i) => (
            <Line
              key={i}
              type="monotone"
              dataKey={`node${i}`}
              name={`Node ${i}`}
              stroke={colorFor(i)}
              dot={false}
              strokeWidth={1.5}
              isAnimationActive={false}
            />
          ))}
        </LineChart>
      </ResponsiveContainer>
    </div>
  );
}
