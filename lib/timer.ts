export const LEASE_MS = 120000;
export type State = "running" | "paused" | "completed" | "cancelled";
export type ClockState = {
  state: State;
  accumulated_active_ms: number;
  target_ms: number;
  last_checkpoint_at: Date | string;
  pause_reason: string | null;
};
export function advance<T extends ClockState>(s: T, now: number): T {
  if (s.state !== "running") return { ...s };
  const elapsed = Math.max(0, now - new Date(s.last_checkpoint_at).getTime());
  if (elapsed > LEASE_MS)
    return {
      ...s,
      state: "paused",
      pause_reason: "Koneksi terputus. Lanjutkan saat siap.",
    };
  const active = Math.min(
    Number(s.target_ms),
    Number(s.accumulated_active_ms) + elapsed,
  );
  return {
    ...s,
    accumulated_active_ms: active,
    last_checkpoint_at: new Date(now),
    state: active >= Number(s.target_ms) ? "completed" : "running",
    pause_reason: null,
  };
}
