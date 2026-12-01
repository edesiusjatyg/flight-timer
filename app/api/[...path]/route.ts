import { NextResponse } from "next/server";
import { cookies } from "next/headers";
import { randomUUID } from "node:crypto";
import { hash, verify } from "@node-rs/argon2";
import { z } from "zod";
import { pool, transaction } from "@/lib/db";
import {
  identity,
  issueCookie,
  checkOrigin,
  tokenHash,
  HttpError,
} from "@/lib/auth";
import { focus, serialize } from "@/lib/focus";
import { distance } from "@/lib/catalog";
export const runtime = "nodejs";
export const dynamic = "force-dynamic";
const credentials = z.object({
  username: z.string().regex(/^[a-zA-Z0-9_]{3,24}$/),
  password: z.string().min(8).max(128),
});
const control = z.object({
  request_key: z.uuid().optional(),
  version: z.number().int().positive().optional(),
  run_id: z.uuid().nullable().optional(),
  sequence: z.number().int().positive().optional(),
  route_id: z.string().max(32).optional(),
  activity: z.string().max(120).optional(),
  is_demo: z.boolean().optional(),
});
async function handle(req: Request) {
  try {
    const path = new URL(req.url).pathname.replace("/api/", "");
    const mut = req.method === "POST";
    if (mut) checkOrigin(req);
    const body = mut
      ? await req.json().catch(() => {
          throw new HttpError(400, "Permintaan tidak valid.");
        })
      : {};
    if (path === "health")
      return NextResponse.json({ configured: !!process.env.DATABASE_URL });
    if (mut && ["auth/login", "auth/register"].includes(path)) {
      const input = credentials.parse(body);
      const normalized = input.username.toLowerCase();
      // A database-backed username bucket avoids trusting spoofable forwarding headers.
      const bucket = tokenHash(normalized);
      await transaction(async (c) => {
        await c.query(
          "INSERT INTO auth_attempts(key_hash) VALUES($1) ON CONFLICT DO NOTHING",
          [bucket],
        );
        const a = (
          await c.query(
            "SELECT * FROM auth_attempts WHERE key_hash=$1 FOR UPDATE",
            [bucket],
          )
        ).rows[0];
        if (a.blocked_until && new Date(a.blocked_until).getTime() > Date.now())
          throw new HttpError(
            429,
            "Terlalu banyak percobaan. Coba lagi dalam 15 menit.",
          );
        await c.query(
          "UPDATE auth_attempts SET attempt_count=CASE WHEN window_started_at < now()-interval '15 minutes' THEN 1 ELSE attempt_count+1 END, window_started_at=CASE WHEN window_started_at < now()-interval '15 minutes' THEN now() ELSE window_started_at END, blocked_until=CASE WHEN attempt_count>=9 AND window_started_at>now()-interval '15 minutes' THEN now()+interval '15 minutes' ELSE NULL END WHERE key_hash=$1",
          [bucket],
        );
      });
      let user = (
        await pool().query("SELECT * FROM users WHERE username_normalized=$1", [
          normalized,
        ])
      ).rows[0];
      if (path === "auth/register") {
        if (user) throw new HttpError(409, "Username sudah digunakan.");
        const passwordHash = await hash(input.password, {
          memoryCost: 19456,
          timeCost: 2,
          parallelism: 1,
        });
        user = (
          await pool().query(
            "INSERT INTO users(id,username,username_normalized,password_hash) VALUES($1,$2,$3,$4) RETURNING id,username",
            [randomUUID(), input.username, normalized, passwordHash],
          )
        ).rows[0];
      } else if (!user || !(await verify(user.password_hash, input.password)))
        throw new HttpError(401, "Username atau password salah");
      await issueCookie(user.id);
      return NextResponse.json({ id: user.id, username: user.username });
    }
    const user = await identity();
    if (path === "auth/me" && !mut)
      return NextResponse.json({ id: user.id, username: user.username });
    if (path === "auth/logout" && mut) {
      await focus(user.id, "bootstrap", {});
      await pool().query(
        "UPDATE auth_sessions SET revoked_at=now() WHERE id=$1",
        [user.auth_id],
      );
      (await cookies()).delete("flight_session");
      return NextResponse.json({ ok: true });
    }
    if (path === "auth/password" && mut) {
      const v = z
        .object({
          oldPassword: z.string().max(128),
          password: z.string().min(8).max(128),
        })
        .parse(body);
      await transaction(async (c) => {
        const u = (
          await c.query("SELECT * FROM users WHERE id=$1 FOR UPDATE", [user.id])
        ).rows[0];
        if (!(await verify(u.password_hash, v.oldPassword)))
          throw new HttpError(400, "Password lama tidak sesuai.");
        await c.query("UPDATE users SET password_hash=$2 WHERE id=$1", [
          user.id,
          await hash(v.password, {
            memoryCost: 19456,
            timeCost: 2,
            parallelism: 1,
          }),
        ]);
        await c.query(
          "UPDATE auth_sessions SET revoked_at=now() WHERE user_id=$1 AND id<>$2",
          [user.id, user.auth_id],
        );
      });
      return NextResponse.json({ ok: true });
    }
    if (path === "routes" && !mut)
      return NextResponse.json(
        (
          await pool().query(
            "SELECT data FROM routes WHERE enabled=true ORDER BY id",
          )
        ).rows.map((r) => r.data),
      );
    if (path === "preferences") {
      if (mut) {
        const p = z
          .object({
            auto_rotate: z.boolean(),
            lighting_mode: z.enum(["day", "night"]),
          })
          .parse(body);
        await pool().query(
          "INSERT INTO preferences(user_id,auto_rotate,lighting_mode) VALUES($1,$2,$3) ON CONFLICT(user_id) DO UPDATE SET auto_rotate=$2,lighting_mode=$3",
          [user.id, p.auto_rotate, p.lighting_mode],
        );
        return NextResponse.json(p);
      }
      return NextResponse.json(
        (
          await pool().query(
            "SELECT auto_rotate,lighting_mode FROM preferences WHERE user_id=$1",
            [user.id],
          )
        ).rows[0] ?? { auto_rotate: true, lighting_mode: "night" },
      );
    }
    if (path === "history" && !mut) {
      const offset = Math.max(
        0,
        Number(new URL(req.url).searchParams.get("offset")) || 0,
      );
      const rows = (
        await pool().query(
          "SELECT * FROM focus_sessions WHERE user_id=$1 AND state IN ('completed','cancelled') ORDER BY started_at DESC LIMIT 20 OFFSET $2",
          [user.id, offset],
        )
      ).rows;
      return NextResponse.json(rows.map(serialize));
    }
    if (path === "stats" && !mut) {
      const rows = (
        await pool().query(
          "SELECT * FROM focus_sessions WHERE user_id=$1 AND state IN ('completed','cancelled') AND NOT is_demo",
          [user.id],
        )
      ).rows;
      const complete = rows.filter((r) => r.state === "completed");
      return NextResponse.json({
        focus_ms: rows.reduce((a, r) => a + Number(r.accumulated_active_ms), 0),
        completed: complete.length,
        cities: new Set(complete.map((r) => r.route_snapshot.destination.iata))
          .size,
        distance: complete.reduce((a, r) => a + distance(r.route_snapshot), 0),
      });
    }
    const parts = path.split("/");
    if (parts[0] === "focus" && [2, 3].includes(parts.length)) {
      const op = parts.length === 2 ? parts[1] : parts[2];
      const id = parts.length === 3 ? z.uuid().parse(parts[1]) : undefined;
      if (
        ![
          "bootstrap",
          "start",
          "current",
          "heartbeat",
          "pause",
          "resume",
          "cancel",
          "complete",
        ].includes(op) ||
        (op === "current" ? mut : !mut)
      )
        throw new HttpError(405, "Metode tidak diizinkan.");
      const data = control.parse(body);
      if (op === "heartbeat" && !data.sequence)
        throw new HttpError(400, "Sequence diperlukan.");
      const result = await focus(user.id, op, data, id);
      return NextResponse.json(
        op === "current" && result ? { ...result, run_id: null } : result,
      );
    }
    throw new HttpError(404, "Endpoint tidak ditemukan.");
  } catch (e: any) {
    const status =
      e instanceof HttpError
        ? e.status
        : e instanceof z.ZodError
          ? 400
          : e.code === "23505"
            ? 409
            : e.message === "DATABASE_NOT_CONFIGURED"
              ? 503
              : 500;
    const error =
      e instanceof HttpError
        ? e.message
        : e instanceof z.ZodError
          ? "Isian tidak valid. Periksa format dan panjang data."
          : status === 409
            ? "Data sudah ada. Coba kembali."
            : status === 503
              ? "Database belum dikonfigurasi. Ikuti how-to-init.md."
              : "Server belum dapat memproses permintaan. Periksa koneksi dan inisialisasi database.";
    if (status === 500) console.error("API error", e.code ?? e.name);
    return NextResponse.json({ error }, { status });
  }
}
export const GET = handle;
export const POST = handle;
