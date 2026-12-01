import { loadEnvConfig } from "@next/env";
import { readFile } from "node:fs/promises";
import { pool, transaction } from "../lib/db";
import { catalog } from "../lib/catalog";
loadEnvConfig(process.cwd());
async function main() {
  await transaction(async (c) => {
    await c.query("SELECT pg_advisory_xact_lock(8347621)");
    await c.query(
      await readFile(new URL("../db/001-init.sql", import.meta.url), "utf8"),
    );
    for (const route of catalog)
      await c.query(
        "INSERT INTO routes(id,data) VALUES($1,$2) ON CONFLICT(id) DO UPDATE SET data=EXCLUDED.data",
        [route.id, JSON.stringify(route)],
      );
  });
  console.log(
    "Database initialized: schema ready, 6 routes seeded. Existing users and sessions preserved.",
  );
}
main()
  .catch((e) => {
    console.error("Database initialization failed:", e.message);
    process.exitCode = 1;
  })
  .finally(() => (process.env.DATABASE_URL ? pool().end() : undefined));
