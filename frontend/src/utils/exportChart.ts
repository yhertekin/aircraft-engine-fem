import { downloadBlob } from "./download";

export async function exportSvgAsPng(
  container: HTMLElement,
  filename: string,
  backgroundColor = "#0F1525",
): Promise<void> {
  // recharts gives the main plot's <svg> the same class ("recharts-surface") as
  // the tiny per-series icon <svg>s a <Legend> renders, so the first DOM match
  // is not reliably the chart -- pick the largest-area <svg> in the container
  // instead of assuming document order.
  const svgs = Array.from(container.querySelectorAll("svg"));
  const svg = svgs.reduce<SVGSVGElement | null>((largest, candidate) => {
    const area = (el: Element) => {
      const r = el.getBoundingClientRect();
      return r.width * r.height;
    };
    return !largest || area(candidate) > area(largest) ? candidate : largest;
  }, null);
  if (!svg) return;

  const rect = svg.getBoundingClientRect();
  const width = Math.round(rect.width);
  const height = Math.round(rect.height);
  if (width === 0 || height === 0) return;

  const clone = svg.cloneNode(true) as SVGSVGElement;
  clone.setAttribute("width", String(width));
  clone.setAttribute("height", String(height));
  clone.setAttribute("xmlns", "http://www.w3.org/2000/svg");
  // No global stylesheet exists in this app -- font-family is only ever inherited
  // via cascade from an ancestor div's inline style, several levels above any
  // chart's <svg>. Cloning just the <svg> subtree loses that ancestor entirely, so
  // set it explicitly or the exported PNG silently renders axis text in the
  // browser's default SVG font instead of matching the live app.
  clone.style.fontFamily = "system-ui, sans-serif";

  const svgDataUrl =
    "data:image/svg+xml;charset=utf-8," +
    encodeURIComponent(new XMLSerializer().serializeToString(clone));

  const img = new Image();
  await new Promise<void>((resolve, reject) => {
    img.onload = () => resolve();
    img.onerror = () => reject(new Error("SVG image load failed"));
    img.src = svgDataUrl;
  });

  const canvas = document.createElement("canvas");
  canvas.width = width;
  canvas.height = height;
  const ctx = canvas.getContext("2d");
  if (!ctx) return;
  ctx.fillStyle = backgroundColor;
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  ctx.drawImage(img, 0, 0, canvas.width, canvas.height);

  await new Promise<void>((resolve) => {
    canvas.toBlob((blob) => {
      if (blob) downloadBlob(blob, filename);
      resolve();
    }, "image/png");
  });
}
