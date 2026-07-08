import type { SimulationParams } from "../../types/simulation";
import Slider from "./Slider";
import SideBcSection from "./SideBcSection";

interface Props {
  params: SimulationParams;
  onChange: (patch: Partial<SimulationParams>) => void;
}

export default function Controls3D({ params, onChange }: Props) {
  return (
    <>
      <Slider
        label="Width (m)"
        value={params.width}
        min={0.5}
        max={10}
        step={0.5}
        onChange={(v) => onChange({ width: v })}
      />
      <Slider
        label="Height (m)"
        value={params.height}
        min={0.5}
        max={10}
        step={0.5}
        onChange={(v) => onChange({ height: v })}
      />
      <Slider
        label="Depth (m)"
        value={params.depth}
        min={0.5}
        max={10}
        step={0.5}
        onChange={(v) => onChange({ depth: v })}
      />
      <Slider
        label="Grid Nx"
        value={params.nx}
        min={2}
        max={12}
        step={1}
        onChange={(v) => onChange({ nx: v })}
      />
      <Slider
        label="Grid Ny"
        value={params.ny}
        min={2}
        max={12}
        step={1}
        onChange={(v) => onChange({ ny: v })}
      />
      <Slider
        label="Grid Nz"
        value={params.nz}
        min={2}
        max={12}
        step={1}
        onChange={(v) => onChange({ nz: v })}
      />
      <Slider
        label="Conductivity W/m·K"
        value={params.conductivity}
        min={1}
        max={400}
        step={1}
        onChange={(v) => onChange({ conductivity: v })}
      />

      <SideBcSection
        label="Left (x=0)"
        bcType={params.leftBcType}
        value={params.leftValue}
        h={params.leftH}
        onChange={(p) =>
          onChange({
            ...(p.bcType !== undefined ? { leftBcType: p.bcType } : {}),
            ...(p.value !== undefined ? { leftValue: p.value } : {}),
            ...(p.h !== undefined ? { leftH: p.h } : {}),
          })
        }
      />
      <SideBcSection
        label="Right (x=max)"
        bcType={params.rightBcType}
        value={params.rightValue}
        h={params.rightH}
        onChange={(p) =>
          onChange({
            ...(p.bcType !== undefined ? { rightBcType: p.bcType } : {}),
            ...(p.value !== undefined ? { rightValue: p.value } : {}),
            ...(p.h !== undefined ? { rightH: p.h } : {}),
          })
        }
      />
      <SideBcSection
        label="Front (y=0)"
        bcType={params.frontBcType}
        value={params.frontValue}
        h={params.frontH}
        onChange={(p) =>
          onChange({
            ...(p.bcType !== undefined ? { frontBcType: p.bcType } : {}),
            ...(p.value !== undefined ? { frontValue: p.value } : {}),
            ...(p.h !== undefined ? { frontH: p.h } : {}),
          })
        }
      />
      <SideBcSection
        label="Back (y=max)"
        bcType={params.backBcType}
        value={params.backValue}
        h={params.backH}
        onChange={(p) =>
          onChange({
            ...(p.bcType !== undefined ? { backBcType: p.bcType } : {}),
            ...(p.value !== undefined ? { backValue: p.value } : {}),
            ...(p.h !== undefined ? { backH: p.h } : {}),
          })
        }
      />
      <SideBcSection
        label="Bottom (z=0)"
        bcType={params.bottomBcType}
        value={params.bottomValue}
        h={params.bottomH}
        onChange={(p) =>
          onChange({
            ...(p.bcType !== undefined ? { bottomBcType: p.bcType } : {}),
            ...(p.value !== undefined ? { bottomValue: p.value } : {}),
            ...(p.h !== undefined ? { bottomH: p.h } : {}),
          })
        }
      />
      <SideBcSection
        label="Top (z=max)"
        bcType={params.topBcType}
        value={params.topValue}
        h={params.topH}
        onChange={(p) =>
          onChange({
            ...(p.bcType !== undefined ? { topBcType: p.bcType } : {}),
            ...(p.value !== undefined ? { topValue: p.value } : {}),
            ...(p.h !== undefined ? { topH: p.h } : {}),
          })
        }
      />
    </>
  );
}
