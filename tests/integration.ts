// Run against a disposable database only. DATABASE_URL must match the running app.
import { loadEnvConfig } from "@next/env";
import assert from "node:assert/strict";
import { randomUUID } from "node:crypto";
import { pool } from "../lib/db";
loadEnvConfig(process.cwd());
const base = process.env.TEST_BASE_URL ?? "http://localhost:3000";
const origin = new URL(base).origin;
class Browser {
  cookie = "";
  async call(path: string, body?: unknown, expected = 200) {
    const res = await fetch(base + "/api/" + path, {
      method: body === undefined ? "GET" : "POST",
      headers: {
        origin,
        "Content-Type": "application/json",
        cookie: this.cookie,
      },
      body: body === undefined ? undefined : JSON.stringify(body),
    });
    const set = res.headers.get("set-cookie");
    if (set) this.cookie = set.split(";")[0];
    const data = await res.json();
    assert.equal(res.status, expected, `${path}: ${JSON.stringify(data)}`);
    return data;
  }
}
const a = new Browser(),
  b = new Browser(),
  otherTab = new Browser();
const username = "test_" + randomUUID().slice(0, 12).replaceAll("-", "");
const key = () => randomUUID();
const ctl = (s: any, extra = {}) => ({
  version: s.version,
  run_id: s.run_id,
  request_key: key(),
  ...extra,
});
async function main() {
  await a.call("auth/register", { username, password: "Test-pass-123" });
  await b.call("auth/register", {
    username: username + "b",
    password: "Test-pass-123",
  });
  assert.equal((await a.call("routes")).length, 6);
  const input = {
    route_id: "CGK-SUB",
    activity: "Integration test",
    is_demo: true,
    request_key: key(),
  };
  let s = await a.call("focus/start", input);
  assert.equal(s.target_ms, 60000);
  assert.equal((await a.call("focus/start", input)).id, s.id);
  await a.call("focus/start", { ...input, request_key: key() }, 409);
  await b.call(`focus/${s.id}/pause`, ctl(s), 404);
  await pool().query(
    "UPDATE focus_sessions SET last_checkpoint_at=now()-interval '10 seconds' WHERE id=$1",
    [s.id],
  );
  s = await a.call(`focus/${s.id}/heartbeat`, ctl(s, { sequence: 1 }));
  assert.ok(
    s.accumulated_active_ms >= 10000 && s.accumulated_active_ms < 15000,
  );
  const old = s;
  const oldTab = ctl(s, { sequence: 3 });
  otherTab.cookie = a.cookie;
  s = await otherTab.call("focus/bootstrap", {});
  assert.equal(s.state, "paused");
  assert.equal(s.accumulated_active_ms, old.accumulated_active_ms);
  assert.equal(s.run_id, null);
  await a.call(`focus/${s.id}/heartbeat`, oldTab, 409);
  const paused = s.accumulated_active_ms;
  const firstResume = ctl(s);
  s = await otherTab.call(`focus/${s.id}/resume`, firstResume);
  assert.equal(s.state, "running");
  assert.notEqual(s.run_id, old.run_id);
  const firstRun = s.run_id;
  s = await otherTab.call("focus/bootstrap", {});
  s = await otherTab.call(`focus/${s.id}/resume`, ctl(s));
  const replay = await otherTab.call(`focus/${s.id}/resume`, firstResume);
  assert.equal(replay.run_id, firstRun);
  assert.notEqual(replay.run_id, s.run_id);
  assert.equal((await otherTab.call("focus/current")).run_id, null);
  s = await otherTab.call(`focus/${s.id}/heartbeat`, ctl(s, { sequence: 1 }));
  const dup = ctl(s, { sequence: 3 });
  s = await otherTab.call(`focus/${s.id}/heartbeat`, dup);
  assert.equal(
    (await otherTab.call(`focus/${s.id}/heartbeat`, dup)).accumulated_active_ms,
    s.accumulated_active_ms,
  );
  await pool().query(
    "UPDATE focus_sessions SET last_checkpoint_at=now()-interval '121 seconds' WHERE id=$1",
    [s.id],
  );
  const before = s.accumulated_active_ms;
  s = await otherTab.call(`focus/${s.id}/heartbeat`, ctl(s, { sequence: 4 }));
  assert.equal(s.state, "paused");
  assert.equal(s.accumulated_active_ms, before);
  assert.ok(before >= paused);
  s = await otherTab.call(`focus/${s.id}/resume`, ctl(s));
  await pool().query(
    "UPDATE focus_sessions SET last_checkpoint_at=now()-interval '60 seconds' WHERE id=$1",
    [s.id],
  );
  s = await otherTab.call(`focus/${s.id}/heartbeat`, ctl(s, { sequence: 1 }));
  assert.equal(s.state, "completed");
  assert.equal(s.accumulated_active_ms, 60000);
  assert.equal(
    (await otherTab.call(`focus/${s.id}/cancel`, ctl(s))).state,
    "completed",
  );
  assert.equal((await a.call("stats")).completed, 0);
  assert.equal((await a.call("stats")).focus_ms, 0);
  assert.equal((await a.call("history")).length, 1);
  // Normal durations cannot be overridden and partial cancellation counts once.
  s = await a.call("focus/start", {
    route_id: "SIN-NGO",
    target_ms: 1000,
    request_key: key(),
  });
  assert.equal(s.target_ms, 400 * 60000);
  await pool().query(
    "UPDATE focus_sessions SET last_checkpoint_at=now()-interval '20 seconds' WHERE id=$1",
    [s.id],
  );
  const cancel = ctl(s);
  s = await a.call(`focus/${s.id}/cancel`, cancel);
  assert.equal(s.state, "cancelled");
  assert.ok(s.accumulated_active_ms >= 20000);
  const repeated = await a.call(`focus/${s.id}/cancel`, cancel);
  assert.equal(repeated.accumulated_active_ms, s.accumulated_active_ms);
  assert.equal((await a.call("stats")).focus_ms, s.accumulated_active_ms);
  assert.equal((await b.call("history")).length, 0);
  // Simultaneous starts serialize to one active session.
  const starts = await Promise.allSettled([
    a.call("focus/start", { route_id: "CGK-SUB", request_key: key() }),
    a.call("focus/start", { route_id: "CGK-SUB", request_key: key() }),
  ]);
  assert.equal(starts.filter((v) => v.status === "fulfilled").length, 1);
  const csrf = await fetch(base + "/api/focus/bootstrap", {
    method: "POST",
    headers: {
      origin: "https://example.invalid",
      "Content-Type": "application/json",
      cookie: a.cookie,
    },
    body: "{}",
  });
  assert.equal(csrf.status, 403);
  const secondLogin = new Browser();
  await secondLogin.call("auth/login", { username, password: "Test-pass-123" });
  await a.call("auth/password", {
    oldPassword: "Test-pass-123",
    password: "Updated-pass-123",
  });
  await secondLogin.call("auth/me", undefined, 401);
  await a.call("auth/logout", {});
  await a.call("auth/me", undefined, 401);
  await a.call("auth/login", { username, password: "Updated-pass-123" });
  assert.equal((await a.call("focus/bootstrap", {})).state, "paused");
  console.log(
    "Integration passed: initialization, auth, ownership, idempotency, lease expiry, multi-tab recovery, completion, demo exclusion, partial statistics, concurrent start, CSRF, password revocation and logout.",
  );
}
main()
  .catch((e) => {
    console.error(e);
    process.exitCode = 1;
  })
  .finally(() => pool().end());
