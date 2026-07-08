import { useRef } from "react";
import {
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  Legend,
  ResponsiveContainer,
} from "recharts";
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

export interface CompareSeries {
  id: string;
  label: string;
  color: string;
  points: { position: number; temperature: number }[];
}

interface Props {
  series: CompareSeries[];
}

export default function CompareChart({ series }: Props) {
  const cardRef = useRef<HTMLDivElement>(null);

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
          Compare Runs — Temperature Distribution
        </span>
        <ChartExportButton containerRef={cardRef} baseFilename="thermal-compare-runs" />
      </div>
      <ResponsiveContainer width="100%" height={260}>
        <LineChart style={{ marginTop: 12 }}>
          <CartesianGrid strokeDasharray="3 3" stroke={gridColor} />
          <XAxis
            type="number"
            dataKey="position"
            stroke={axisColor}
            tick={{ fontSize: 9 }}
            label={{ value: "m", position: "insideBottomRight", fontSize: 9, fill: axisColor }}
          />
          <YAxis stroke={axisColor} tick={{ fontSize: 9 }} />
          <Tooltip {...tooltipStyle} />
          <Legend wrapperStyle={{ fontSize: 10 }} />
          {series.map((s) => (
            <Line
              key={s.id}
              data={s.points}
              dataKey="temperature"
              name={s.label}
              stroke={s.color}
              type="monotone"
              dot={{ r: 3 }}
              isAnimationActive={false}
            />
          ))}
        </LineChart>
      </ResponsiveContainer>
    </div>
  );
}
