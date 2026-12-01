import { randomUUID } from "node:crypto";
import { transaction } from "./db";
import { HttpError } from "./auth";
import { advance } from "./timer";
import type { PoolClient } from "pg";
export function serialize(s: any) {
  return {
    ...s,
    target_ms: Number(s.target_ms),
    accumulated_active_ms: Number(s.accumulated_active_ms),
    server_now: Date.now(),
  };
}
async function save(c: PoolClient, s: any) {
  s.version++;
  if (["completed", "cancelled"].includes(s.state)) s.ended_at ??= new Date();
  await c.query(
    "UPDATE focus_sessions SET state=$2,accumulated_active_ms=$3,run_id=$4,run_sequence=$5,last_checkpoint_at=$6,version=$7,pause_reason=$8,ended_at=$9 WHERE id=$1",
    [
      s.id,
      s.state,
      s.accumulated_active_ms,
      s.run_id,
      s.run_sequence,
      s.last_checkpoint_at,
      s.version,
      s.pause_reason,
      s.ended_at,
    ],
  );
  return serialize(s);
}
export async function focus(
  userId: string,
  op: string,
  body: any,
  id?: string,
) {
  return transaction(async (c) => {
    await c.query("SELECT pg_advisory_xact_lock(hashtextextended($1,0))", [
      userId,
    ]);
    const key = ["start", "resume", "cancel"].includes(op)
      ? body.request_key
      : undefined;
    if (["start", "resume", "cancel"].includes(op) && !key)
      throw new HttpError(400, "Request key wajib diisi.");
    if (key) {
      const prior = await c.query(
        "SELECT r.result FROM request_results r WHERE r.user_id=$1 AND r.request_key=$2 AND r.operation=$3",
        [userId, key, op],
      );
      if (prior.rows[0]) return prior.rows[0].result;
    }
    let s = (
      await c.query(
        id
          ? "SELECT * FROM focus_sessions WHERE user_id=$1 AND id=$2 FOR UPDATE"
          : "SELECT * FROM focus_sessions WHERE user_id=$1 AND state IN ('running','paused') FOR UPDATE",
        id ? [userId, id] : [userId],
      )
    ).rows[0];
    if (op === "start") {
      if (s)
        throw new HttpError(
          409,
          "Masih ada perjalanan aktif. Lanjutkan atau akhiri perjalanan tersebut.",
        );
      const route = (
        await c.query("SELECT data FROM routes WHERE id=$1 AND enabled=true", [
          body.route_id,
        ])
      ).rows[0]?.data;
      if (!route) throw new HttpError(400, "Rute tidak tersedia.");
      s = (
        await c.query(
          "INSERT INTO focus_sessions(id,user_id,route_snapshot,activity,target_ms,state,run_id,last_checkpoint_at,is_demo) VALUES($1,$2,$3,$4,$5,'running',$6,now(),$7) RETURNING *",
          [
            randomUUID(),
            userId,
            route,
            body.activity ?? "",
            body.is_demo ? 60000 : route.minutes * 60000,
            randomUUID(),
            !!body.is_demo,
          ],
        )
      ).rows[0];
    } else if (!s) {
      if (["bootstrap", "current"].includes(op)) return null;
      throw new HttpError(404, "Perjalanan tidak ditemukan.");
    } else if (op === "bootstrap") {
      if (s.state === "running") {
        s.state = "paused";
        s.pause_reason = "Perjalanan dipulihkan. Lanjutkan saat siap.";
      }
      s.run_id = null;
    } else if (op === "current") {
      if (
        s.state === "running" &&
        Date.now() - new Date(s.last_checkpoint_at).getTime() > 120000
      ) {
        s.state = "paused";
        s.pause_reason = "Koneksi terputus. Lanjutkan saat siap.";
        s.run_id = null;
      } else {
        return serialize(s);
      }
    } else if (["completed", "cancelled"].includes(s.state)) {
      return serialize(s);
    } else if (op === "resume") {
      if (s.version !== body.version)
        throw new HttpError(409, "Status berubah. Muat ulang perjalanan.");
      if (s.state !== "paused")
        throw new HttpError(409, "Perjalanan sedang berjalan.");
      s.state = "running";
      s.run_id = randomUUID();
      s.run_sequence = 0;
      s.last_checkpoint_at = new Date();
      s.pause_reason = null;
    } else {
      if (s.run_id !== body.run_id)
        throw new HttpError(
          409,
          "Perjalanan berubah atau dibuka di tab lain. Muat ulang untuk mengambil kendali.",
        );
      if (op === "heartbeat" && body.sequence <= s.run_sequence)
        return serialize(s);
      if (s.version !== body.version)
        throw new HttpError(409, "Status berubah. Muat ulang perjalanan.");
      if (op === "heartbeat" && s.state !== "running")
        throw new HttpError(409, "Perjalanan sudah dijeda.");
      s = advance(s, Date.now());
      if (op === "heartbeat") s.run_sequence = body.sequence;
      if (op === "pause" && s.state !== "completed") {
        s.state = "paused";
        s.pause_reason = "Dijeda oleh Anda.";
      }
      if (op === "cancel" && s.state !== "completed") {
        s.state = "cancelled";
        s.run_id = null;
      }
      if (op === "complete" && s.state === "running")
        throw new HttpError(409, "Durasi fokus belum tercapai.");
    }
    const result = await save(c, s);
    if (key)
      await c.query(
        "INSERT INTO request_results(user_id,request_key,operation,result_reference,result) VALUES($1,$2,$3,$4,$5)",
        [userId, key, op, s.id, JSON.stringify(result)],
      );
    return result;
  });
}
