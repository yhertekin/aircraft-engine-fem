export function tempToColor(temp: number, min: number, max: number): string {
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
