import type { RefObject } from "react";
import { exportSvgAsPng } from "../utils/exportChart";
import { timestampedFilename } from "../utils/download";

interface Props {
  containerRef: RefObject<HTMLDivElement | null>;
  baseFilename: string;
}

export default function ChartExportButton({ containerRef, baseFilename }: Props) {
  return (
    <button
      onClick={() => {
        if (containerRef.current) {
          exportSvgAsPng(
            containerRef.current,
            timestampedFilename(baseFilename, "png"),
          );
        }
      }}
      style={{
        background: "transparent",
        border: "none",
        color: "#6B7FA3",
        fontSize: 10,
        cursor: "pointer",
        textDecoration: "underline",
      }}
    >
      Export PNG
    </button>
  );
}
