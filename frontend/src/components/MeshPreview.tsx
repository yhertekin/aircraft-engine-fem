import type { SideBcType, SimulationParams } from "../types/simulation";

const HOT_COLOR = "#FF6400";
const COLD_COLOR = "#00D4FF";
const ACCENT = "#00D4FF";
const MUTED = "#6B7FA3";
const BORDER = "#1E2740";

interface Props {
  params: SimulationParams;
}

const labelStyle = {
  fontSize: 10,
  color: MUTED,
  letterSpacing: "0.14em",
  textTransform: "uppercase" as const,
};

function coldLabel(p: SimulationParams): string {
  if (p.coldBcType === "convective") return `Convective, h=${p.convH}`;
  if (p.coldBcType === "radiative") return `Radiative, ε=${p.emissivity}`;
  return `Fixed ${p.coldEnd}°C`;
}

function Preview1D({ params }: Props) {
  const n = params.nodes;
  const length = params.length;
  const positions = Array.from({ length: n }, (_, i) => (i / (n - 1)) * length);
  const spacing = length / (n - 1);
  const coldFilled = params.coldBcType === "dirichlet";

  return (
    <div
      style={{
        background: "#0F1525",
        border: `1px solid ${BORDER}`,
        borderRadius: 8,
        padding: "18px 24px",
      }}
    >
      <span style={labelStyle}>Mesh Preview</span>

      <div style={{ position: "relative", height: 54, marginTop: 16 }}>
        <div style={{ position: "relative", height: 4 }}>
          {positions.map((_, i) =>
            i === 0 ? null : (
              <div
                key={i}
                style={{
                  position: "absolute",
                  left: `${((i - 1) / (n - 1)) * 100}%`,
                  width: `${(1 / (n - 1)) * 100}%`,
                  top: 1,
                  borderTop: `2px dashed ${MUTED}66`,
                }}
              />
            ),
          )}
          {positions.map((_, i) => {
            const isHot = i === 0;
            const isCold = i === n - 1;
            const isBoundary = isHot || isCold;
            const filled = isHot || (isCold && coldFilled);
            const color = isHot ? HOT_COLOR : COLD_COLOR;
            const size = isBoundary ? 12 : 8;
            return (
              <div
                key={i}
                title={
                  isHot
                    ? `Hot end, Fixed ${params.hotEnd}°C`
                    : isCold
                      ? `Cold end, ${coldLabel(params)}`
                      : `Node ${i}`
                }
                style={{
                  position: "absolute",
                  left: `${(i / (n - 1)) * 100}%`,
                  top: "50%",
                  transform: "translate(-50%,-50%)",
                  width: size,
                  height: size,
                  borderRadius: "50%",
                  boxSizing: "border-box",
                  background: filled ? color : "#0A0E1A",
                  border: filled ? "none" : `2px solid ${color}`,
                }}
              />
            );
          })}
        </div>

        <div
          style={{
            display: "flex",
            justifyContent: "space-between",
            marginTop: 16,
          }}
        >
          {positions.map((pos, i) => (
            <span
              key={i}
              style={{ fontSize: 9, color: MUTED, fontFamily: "monospace" }}
            >
              {pos.toFixed(2)}m
            </span>
          ))}
        </div>
      </div>

      <div
        style={{
          display: "flex",
          justifyContent: "space-between",
          marginTop: 10,
          fontSize: 11,
        }}
      >
        <span style={{ color: HOT_COLOR }}>
          ● Hot: {params.hotEnd}°C (fixed)
        </span>
        <span style={{ color: COLD_COLOR }}>● Cold: {coldLabel(params)}</span>
      </div>

      <div style={{ marginTop: 8, fontSize: 10, color: MUTED, fontFamily: "monospace" }}>
        {n - 1} element{n - 1 === 1 ? "" : "s"}, Δx ≈ {spacing.toFixed(3)} m each
      </div>
    </div>
  );
}

type Side2D = "left" | "right" | "top" | "bottom";

function sideForCell2D(col: number, row: number, nx: number, ny: number): Side2D | null {
  if (col === 0) return "left";
  if (col === nx - 1) return "right";
  if (row === ny - 1) return "top";
  if (row === 0) return "bottom";
  return null;
}

function sideBc2D(
  params: SimulationParams,
  side: Side2D,
): { type: SideBcType; value: number; h: number } {
  if (side === "left") return { type: params.leftBcType, value: params.leftValue, h: params.leftH };
  if (side === "right") return { type: params.rightBcType, value: params.rightValue, h: params.rightH };
  if (side === "top") return { type: params.topBcType, value: params.topValue, h: params.topH };
  return { type: params.bottomBcType, value: params.bottomValue, h: params.bottomH };
}

function Preview2D({ params }: Props) {
  const { nx, ny, width, height } = params;
  const rows = Array.from({ length: ny }, (_, i) => ny - 1 - i); // render top (y=max) first

  return (
    <div
      style={{
        background: "#0F1525",
        border: `1px solid ${BORDER}`,
        borderRadius: 8,
        padding: "18px 24px",
      }}
    >
      <span style={labelStyle}>Mesh Preview</span>

      <div
        style={{
          marginTop: 16,
          display: "grid",
          gridTemplateColumns: `repeat(${nx}, 1fr)`,
          gap: 6,
          aspectRatio: `${width} / ${height}`,
        }}
      >
        {rows.flatMap((row) =>
          Array.from({ length: nx }, (_, col) => {
            const side = sideForCell2D(col, row, nx, ny);
            const bc = side ? sideBc2D(params, side) : null;
            const filled = bc?.type === "dirichlet";
            const hollow = bc?.type === "convective";
            const size = filled || hollow ? 12 : 6;
            const title = !side
              ? `Node (${col},${row})`
              : bc!.type === "insulated"
                ? `${side}: insulated`
                : bc!.type === "dirichlet"
                  ? `${side}: fixed ${bc!.value}°C`
                  : `${side}: convective, ambient ${bc!.value}°C, h=${bc!.h}`;
            return (
              <div
                key={`${row}-${col}`}
                title={title}
                style={{ display: "flex", alignItems: "center", justifyContent: "center" }}
              >
                <div
                  style={{
                    width: size,
                    height: size,
                    borderRadius: "50%",
                    boxSizing: "border-box",
                    background: filled ? ACCENT : "#0A0E1A",
                    border: hollow ? `2px solid ${ACCENT}` : filled ? "none" : `1px solid ${MUTED}`,
                  }}
                />
              </div>
            );
          }),
        )}
      </div>

      <div style={{ marginTop: 10, fontSize: 10, color: MUTED, fontFamily: "monospace" }}>
        {nx}×{ny} grid · {nx * ny} nodes · {2 * (nx - 1) * (ny - 1)} elements
      </div>
    </div>
  );
}

function Preview3DSummary({ params }: Props) {
  const { nx, ny, nz } = params;
  const nodeCount = nx * ny * nz;
  const elementCount = 6 * (nx - 1) * (ny - 1) * (nz - 1);

  return (
    <div
      style={{
        background: "#0F1525",
        border: `1px solid ${BORDER}`,
        borderRadius: 8,
        padding: "18px 24px",
      }}
    >
      <span style={labelStyle}>Mesh Preview</span>
      <div
        style={{
          marginTop: 16,
          fontSize: 13,
          color: "#E8EFF8",
          fontFamily: "monospace",
        }}
      >
        {nx}×{ny}×{nz} grid · {nodeCount} nodes · {elementCount} elements
      </div>
      <div style={{ marginTop: 8, fontSize: 10, color: MUTED }}>
        3D preview is data-only — spatial rendering isn't available yet.
      </div>
    </div>
  );
}

export default function MeshPreview({ params }: Props) {
  if (params.dim === 2) return <Preview2D params={params} />;
  if (params.dim === 3) return <Preview3DSummary params={params} />;
  return <Preview1D params={params} />;
}
