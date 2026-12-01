"use client";
import { Canvas, useFrame, useLoader } from "@react-three/fiber";
import { OrbitControls, Line, Stars, Html } from "@react-three/drei";
import { Suspense, useMemo, useRef } from "react";
import * as THREE from "three";
import type { Route } from "@/lib/catalog";
export function position(lat: number, lon: number, r = 2) {
  const p = (lat * Math.PI) / 180,
    t = (lon * Math.PI) / 180;
  return new THREE.Vector3(
    r * Math.cos(p) * Math.cos(t),
    r * Math.sin(p),
    -r * Math.cos(p) * Math.sin(t),
  );
}
function routePoint(r: Route, t: number) {
  const a = position(r.origin.lat, r.origin.lon, 1),
    b = position(r.destination.lat, r.destination.lon, 1);
  const angle = a.angleTo(b);
  const v =
    angle < 0.0001
      ? a.clone()
      : a
          .clone()
          .multiplyScalar(Math.sin((1 - t) * angle) / Math.sin(angle))
          .add(b.clone().multiplyScalar(Math.sin(t * angle) / Math.sin(angle)));
  return v.normalize().multiplyScalar(2.025 + Math.sin(t * Math.PI) * 0.24);
}
function Earth({
  route,
  progress,
  night,
  rotate,
}: {
  route: Route;
  progress: number;
  night: boolean;
  rotate: boolean;
}) {
  const ref = useRef<THREE.Group>(null);
  const plane = useRef<THREE.Group>(null);
  const texture = useLoader(THREE.TextureLoader, "/earth.jpg");
  texture.colorSpace = THREE.SRGBColorSpace;
  const points = useMemo(
    () => Array.from({ length: 101 }, (_, i) => routePoint(route, i / 100)),
    [route],
  );
  useFrame((_, delta) => {
    if (ref.current && rotate) ref.current.rotation.y += delta * 0.025;
    if (plane.current) {
      const t = Math.min(1, Math.max(0, progress));
      const p = routePoint(route, t),
        next = routePoint(route, Math.min(1, t + 0.001));
      plane.current.position.copy(p);
      if (t < 1) {
        const direction = next.sub(p).normalize(),
          up = p.clone().normalize(),
          right = new THREE.Vector3().crossVectors(direction, up).normalize();
        const correctedUp = new THREE.Vector3().crossVectors(right, direction);
        plane.current.quaternion.setFromRotationMatrix(
          new THREE.Matrix4().makeBasis(
            right,
            correctedUp,
            direction.clone().negate(),
          ),
        );
      }
    }
  });
  return (
    <group
      ref={ref}
      rotation={[0.15, -Math.PI / 2 - (route.origin.lon * Math.PI) / 180, 0.05]}
    >
      <mesh>
        <sphereGeometry args={[2, 64, 64]} />
        <meshStandardMaterial map={texture} roughness={0.9} metalness={0.06} />
      </mesh>
      <mesh scale={1.018}>
        <sphereGeometry args={[2, 48, 48]} />
        <meshBasicMaterial
          color="#58cbe9"
          transparent
          opacity={night ? 0.075 : 0.12}
          side={THREE.BackSide}
        />
      </mesh>
      <Line points={points} color="#66f5d2" lineWidth={1.5} />
      {[route.origin, route.destination].map((a) => (
        <group key={a.iata} position={position(a.lat, a.lon, 2.03)}>
          <mesh>
            <sphereGeometry args={[0.032, 12, 12]} />
            <meshBasicMaterial color="#9affdf" />
          </mesh>
          <pointLight color="#61e9d0" intensity={0.12} />
        </group>
      ))}
      <group ref={plane} scale={0.095}>
        <mesh rotation={[-Math.PI / 2, 0, 0]}>
          <coneGeometry args={[0.42, 2.9, 12]} />
          <meshStandardMaterial color="white" metalness={0.5} roughness={0.3} />
        </mesh>
        <mesh position={[0, 0, 0.25]}>
          <boxGeometry args={[2.6, 0.12, 0.55]} />
          <meshStandardMaterial color="#eefaff" />
        </mesh>
        <mesh position={[0, 0.25, 0.95]}>
          <boxGeometry args={[0.12, 0.65, 0.55]} />
          <meshStandardMaterial color="#63edd7" />
        </mesh>
        <mesh position={[0, 0, 1]}>
          <boxGeometry args={[1, 0.1, 0.35]} />
          <meshStandardMaterial color="white" />
        </mesh>
      </group>
    </group>
  );
}
export default function Globe(props: {
  route: Route;
  progress: number;
  night: boolean;
  rotate: boolean;
  reset: number;
}) {
  return (
    <Canvas
      key={props.reset}
      camera={{ position: [0, 0, 6.8], fov: 45 }}
      dpr={[1, 1.5]}
      gl={{ antialias: true }}
    >
      <ambientLight intensity={props.night ? 0.65 : 1.6} />
      <directionalLight
        position={[-3, 4, 5]}
        intensity={props.night ? 2 : 2.6}
        color="#d2f4ff"
      />
      <Suspense
        fallback={
          <Html center>
            <span className="globe-loading">Memuat Bumi…</span>
          </Html>
        }
      >
        <Earth {...props} />
        <Stars
          radius={70}
          depth={30}
          count={1300}
          factor={2}
          fade
          speed={0.2}
        />
      </Suspense>
      <OrbitControls
        enablePan={false}
        minDistance={4}
        maxDistance={9}
        enableDamping
      />
    </Canvas>
  );
}
