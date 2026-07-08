import type { Dim } from "../../types/simulation";

const OPTIONS: { value: Dim; label: string }[] = [
  { value: 1, label: "1D" },
  { value: 2, label: "2D" },
  { value: 3, label: "3D" },
];

interface Props {
  dim: Dim;
  onChange: (dim: Dim) => void;
}

export default function DimensionSelector({ dim, onChange }: Props) {
  return (
    <div>
      <span
        style={{
          fontSize: 10,
          color: "#6B7FA3",
          letterSpacing: "0.14em",
          textTransform: "uppercase",
        }}
      >
        Dimension
      </span>
      <div style={{ display: "flex", gap: 5, marginTop: 10 }}>
        {OPTIONS.map(({ value, label }) => (
          <button
            key={value}
            onClick={() => onChange(value)}
            style={{
              flex: 1,
              padding: "7px 4px",
              background: dim === value ? "#1E2740" : "transparent",
              border: `1px solid ${dim === value ? "#00D4FF33" : "#1E2740"}`,
              borderRadius: 3,
              color: dim === value ? "#00D4FF" : "#6B7FA3",
              fontSize: 11,
              fontWeight: 700,
              cursor: "pointer",
            }}
          >
            {label}
          </button>
        ))}
      </div>
    </div>
  );
}
