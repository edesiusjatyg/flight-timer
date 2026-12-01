import { test } from "node:test";
import assert from "node:assert/strict";
import { advance } from "../lib/timer";
import { catalog, distance } from "../lib/catalog";
const base = {
  state: "running" as const,
  accumulated_active_ms: 10000,
  target_ms: 60000,
  last_checkpoint_at: new Date(100000),
  pause_reason: null,
};
test("heartbeat adds only server elapsed time and clamps at target", () => {
  const s = advance(base, 115000);
  assert.equal(s.accumulated_active_ms, 25000);
  assert.equal(s.state, "running");
  const done = advance(s, 160000);
  assert.equal(done.accumulated_active_ms, 60000);
  assert.equal(done.state, "completed");
});
test("lost lease freezes at last checkpoint instead of completing", () => {
  const s = advance(base, 240000);
  assert.equal(s.state, "paused");
  assert.equal(s.accumulated_active_ms, 10000);
});
test("paused and final states never accrue time", () => {
  for (const state of ["paused", "completed", "cancelled"] as const) {
    const s = advance({ ...base, state }, 99999999);
    assert.equal(s.accumulated_active_ms, 10000);
    assert.equal(s.state, state);
  }
});
test("clock rollback cannot subtract focus time", () =>
  assert.equal(advance(base, 90000).accumulated_active_ms, 10000));
test("six directed routes retain specified long durations and plausible distances", () => {
  assert.deepEqual(
    catalog.map((r) => r.minutes),
    [95, 75, 105, 380, 400, 360],
  );
  assert.equal(new Set(catalog.map((r) => r.id)).size, 6);
  for (const r of catalog) assert.ok(distance(r) > 200 && distance(r) < 6000);
  assert.ok(distance(catalog[0]) > 600 && distance(catalog[0]) < 750);
});
