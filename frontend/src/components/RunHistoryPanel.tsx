import type { RunSummary } from "../types/simulation";

function formatRunLabel(run: RunSummary): string {
  const time = new Date(run.createdAt).toLocaleTimeString();
  const p = run.parameters;
  if (p.dim === 2) {
    return `${time} · 2D · ${p.nx}×${p.ny} · left:${p.boundaryConditions.left.type}`;
  }
  if (p.dim === 3) {
    return `${time} · 3D · ${p.nx}×${p.ny}×${p.nz} · left:${p.boundaryConditions.left.type}`;
  }
  return `${time} · ${p.coldBcType} · ${p.hotEnd}→${p.coldEnd}°C`;
}

interface Props {
  runs: RunSummary[];
  selectedIds: string[];
  onToggleSelect: (id: string) => void;
  onClearAll: () => void;
  currentRunId: string | null;
  isLoading: boolean;
}

export default function RunHistoryPanel({
  runs,
  selectedIds,
  onToggleSelect,
  onClearAll,
  currentRunId,
  isLoading,
}: Props) {
  return (
    <aside
      style={{
        width: 240,
        borderLeft: "1px solid #1E2740",
        padding: "20px 16px",
        display: "flex",
        flexDirection: "column",
        gap: 10,
        overflowY: "auto",
      }}
    >
      <div style={{ display: "flex", justifyContent: "space-between", alignItems: "center" }}>
        <span
          style={{
            fontSize: 10,
            color: "#6B7FA3",
            letterSpacing: "0.14em",
            textTransform: "uppercase",
          }}
        >
          Run History
        </span>
        {runs.length > 0 && (
          <button
            onClick={onClearAll}
            style={{
              background: "transparent",
              border: "none",
              color: "#6B7FA3",
              fontSize: 10,
              cursor: "pointer",
              textDecoration: "underline",
            }}
          >
            Clear All
          </button>
        )}
      </div>

      {runs.length === 0 && !isLoading && (
        <span style={{ fontSize: 11, color: "#6B7FA3" }}>
          No runs yet. Run a simulation to see it here.
        </span>
      )}

      <div style={{ display: "flex", flexDirection: "column", gap: 6 }}>
        {runs.map((run) => {
          const isSelected = selectedIds.includes(run.id);
          const isCurrent = run.id === currentRunId;
          const compareEligible = run.parameters.dim === 1;
          return (
            <label
              key={run.id}
              style={{
                display: "flex",
                alignItems: "flex-start",
                gap: 8,
                padding: "8px 10px",
                background: isCurrent ? "#1E2740" : "transparent",
                border: `1px solid ${isSelected ? "#00D4FF66" : "#1E2740"}`,
                borderRadius: 4,
                cursor: "pointer",
              }}
            >
              <input
                type="checkbox"
                checked={isSelected}
                disabled={!compareEligible}
                title={compareEligible ? undefined : "Comparison is only available for 1D runs"}
                onChange={() => onToggleSelect(run.id)}
                style={{ marginTop: 2, accentColor: "#00D4FF" }}
              />
              <div style={{ display: "flex", flexDirection: "column", gap: 3 }}>
                <span style={{ fontSize: 10, color: "#E8EFF8", fontFamily: "monospace" }}>
                  {formatRunLabel(run)}
                </span>
                <div style={{ display: "flex", gap: 5 }}>
                  {run.transient && (
                    <span
                      style={{
                        fontSize: 9,
                        padding: "1px 5px",
                        borderRadius: 3,
                        background: "#00D4FF22",
                        color: "#00D4FF",
                      }}
                    >
                      T
                    </span>
                  )}
                  {!run.converged && (
                    <span
                      style={{
                        fontSize: 9,
                        padding: "1px 5px",
                        borderRadius: 3,
                        background: "#FF4D0022",
                        color: "#FF4D00",
                      }}
                    >
                      not converged
                    </span>
                  )}
                </div>
              </div>
            </label>
          );
        })}
      </div>
    </aside>
  );
}
