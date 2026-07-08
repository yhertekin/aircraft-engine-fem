export function thermalState(ratio: number) {
  if (ratio > 0.75) return { label: "Critical", color: "#FF4D00" };
  if (ratio > 0.5) return { label: "Hot", color: "#FFAA00" };
  if (ratio > 0.25) return { label: "Warm", color: "#00D4FF" };
  return { label: "Cold", color: "#6B7FA3" };
}
