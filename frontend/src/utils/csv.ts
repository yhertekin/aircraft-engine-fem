import { downloadBlob } from "./download";

export function csvEscape(value: string | number): string {
  const str = String(value);
  return /[",\n]/.test(str) ? `"${str.replace(/"/g, '""')}"` : str;
}

export function downloadCsv(
  filename: string,
  rows: (string | number)[][],
): void {
  const content = rows.map((row) => row.map(csvEscape).join(",")).join("\n");
  downloadBlob(new Blob([content], { type: "text/csv;charset=utf-8;" }), filename);
}
