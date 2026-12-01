import { createHash, randomBytes, randomUUID } from "node:crypto";
import { cookies } from "next/headers";
import { pool } from "./db";
export const tokenHash = (t: string) =>
  createHash("sha256").update(t).digest("hex");
export class HttpError extends Error {
  constructor(
    public status: number,
    message: string,
  ) {
    super(message);
  }
}
export async function identity() {
  const t = (await cookies()).get("flight_session")?.value;
  if (!t) throw new HttpError(401, "Silakan masuk terlebih dahulu.");
  const { rows } = await pool().query(
    "SELECT u.id,u.username,a.id AS auth_id FROM auth_sessions a JOIN users u ON u.id=a.user_id WHERE token_hash=$1 AND revoked_at IS NULL AND expires_at>now()",
    [tokenHash(t)],
  );
  if (!rows[0])
    throw new HttpError(401, "Sesi login berakhir. Silakan masuk kembali.");
  return rows[0] as { id: string; username: string; auth_id: string };
}
export async function issueCookie(userId: string) {
  const token = randomBytes(32).toString("hex");
  await pool().query(
    "INSERT INTO auth_sessions(id,user_id,token_hash,expires_at) VALUES($1,$2,$3,now()+interval '30 days')",
    [randomUUID(), userId, tokenHash(token)],
  );
  (await cookies()).set("flight_session", token, {
    httpOnly: true,
    secure: process.env.NODE_ENV === "production",
    sameSite: "lax",
    path: "/",
    maxAge: 2592000,
  });
}
export function checkOrigin(req: Request) {
  const configured =
    process.env.APP_ORIGIN ||
    (process.env.VERCEL_URL
      ? `https://${process.env.VERCEL_URL}`
      : new URL(req.url).origin);
  if (req.headers.get("origin") !== new URL(configured).origin)
    throw new HttpError(
      403,
      "Origin permintaan tidak diizinkan. Periksa APP_ORIGIN.",
    );
}
