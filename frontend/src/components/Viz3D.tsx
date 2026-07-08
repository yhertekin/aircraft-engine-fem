import { useEffect, useMemo, useRef } from "react";
import { Canvas, useFrame, useThree } from "@react-three/fiber";
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import type { SimulationResult3D } from "../types/simulation";
import { tempToColor } from "../utils/color";

interface Props {
  result: SimulationResult3D;
}

function Controls() {
  const { camera, gl } = useThree();
  const controlsRef = useRef<OrbitControls | null>(null);

  useEffect(() => {
    const controls = new OrbitControls(camera, gl.domElement);
    controls.enableDamping = true;
    controlsRef.current = controls;
    return () => controls.dispose();
  }, [camera, gl]);

  useFrame(() => controlsRef.current?.update());
  return null;
}

function DomainWireframe({
  width,
  height,
  depth,
}: {
  width: number;
  height: number;
  depth: number;
}) {
  const geometry = useMemo(
    () => new THREE.EdgesGeometry(new THREE.BoxGeometry(width, depth, height)),
    [width, height, depth],
  );
  return (
    <lineSegments geometry={geometry}>
      <lineBasicMaterial color="#2A3555" />
    </lineSegments>
  );
}

function NodeSpheres({ result }: Props) {
  const meshRef = useRef<THREE.InstancedMesh>(null);
  const { nodes, parameters } = result;
  const { width, height, depth, nx, ny, nz } = parameters;

  const nodeRadius =
    0.15 *
    ((width / (nx - 1) + height / (ny - 1) + depth / (nz - 1)) / 3);

  useEffect(() => {
    const mesh = meshRef.current;
    if (!mesh) return;

    const temps = nodes.map((n) => n.temperature);
    const minT = Math.min(...temps);
    const maxT = Math.max(...temps);

    const dummy = new THREE.Object3D();
    const color = new THREE.Color();
    nodes.forEach((n, i) => {
      dummy.position.set(n.x - width / 2, n.z - depth / 2, n.y - height / 2);
      dummy.updateMatrix();
      mesh.setMatrixAt(i, dummy.matrix);
      color.set(tempToColor(n.temperature, minT, maxT));
      mesh.setColorAt(i, color);
    });
    mesh.instanceMatrix.needsUpdate = true;
    if (mesh.instanceColor) mesh.instanceColor.needsUpdate = true;
  }, [nodes, width, height, depth]);

  return (
    <instancedMesh ref={meshRef} args={[undefined, undefined, nodes.length]}>
      <sphereGeometry args={[nodeRadius, 12, 12]} />
      <meshStandardMaterial />
    </instancedMesh>
  );
}

export default function Viz3D({ result }: Props) {
  const { width, height, depth } = result.parameters;
  const maxExtent = Math.max(width, height, depth);
  const temps = result.nodes.map((n) => n.temperature);
  const minT = Math.min(...temps);
  const maxT = Math.max(...temps);

  return (
    <div
      style={{
        background: "#0F1525",
        border: "1px solid #1E2740",
        borderRadius: 8,
        padding: "18px 24px",
      }}
    >
      <span
        style={{
          fontSize: 10,
          color: "#6B7FA3",
          letterSpacing: "0.14em",
          textTransform: "uppercase",
        }}
      >
        3D Temperature Field
      </span>

      <div
        style={{
          display: "flex",
          alignItems: "center",
          gap: 8,
          margin: "14px 0 10px",
        }}
      >
        <span style={{ fontSize: 10, color: "#6B7FA3", fontFamily: "monospace" }}>
          {minT.toFixed(0)}°C
        </span>
        <div
          style={{
            flex: 1,
            height: 7,
            borderRadius: 3,
            background:
              "linear-gradient(to right,#0064FF,#00C8FF,#FFAA00,#FF6400,#FF0000)",
          }}
        />
        <span style={{ fontSize: 10, color: "#6B7FA3", fontFamily: "monospace" }}>
          {maxT.toFixed(0)}°C
        </span>
      </div>

      <div style={{ height: 420, borderRadius: 6, overflow: "hidden", background: "#0A0E1A" }}>
        <Canvas
          camera={{
            position: [maxExtent * 1.6, maxExtent * 1.3, maxExtent * 1.6],
            fov: 45,
          }}
        >
          <ambientLight intensity={0.7} />
          <pointLight position={[maxExtent * 2, maxExtent * 2.5, maxExtent * 2]} intensity={0.9} />
          <DomainWireframe width={width} height={height} depth={depth} />
          <NodeSpheres result={result} />
          <Controls />
        </Canvas>
      </div>

      <div style={{ marginTop: 8, fontSize: 10, color: "#6B7FA3" }}>
        Drag to rotate · scroll to zoom · nodes colored by temperature
      </div>
    </div>
  );
}
