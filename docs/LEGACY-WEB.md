# Archived web implementation documentation

This describes the superseded PRD v2 implementation. Do not use it to build the native v4 application.

# Flight Timer

A responsive, flight-themed focus app with a textured 3D globe, persistent accounts, server-validated timer checkpoints, flight history, and a separate 60-second presentation mode.

**Start here: [how-to-init.md](how-to-init.md)** covers PostgreSQL/Xata initialization, environment configuration, local use, and Vercel deployment.

## Stack

Next.js App Router, React, TypeScript, Three.js/React Three Fiber/Drei, PostgreSQL (`pg` parameterized queries), Argon2id, Zod, and Lucide. Exact dependency resolutions are committed in `package-lock.json`.

## Commands

```sh
npm ci
npm run db:init
npm run dev
npm test
npm run typecheck
npm run build
npm start
```

Node.js 22+ recommended. Configure `.env.local` using `.env.example` before initializing the database. No database credentials are needed to compile the app.

## Design and behavior

- Indonesian product UI with a dark mint/cyan cabin, responsive panels, interactive globe, route arc, and an original geometric airplane.
- Six directed airline reference routes; normal duration cannot be edited by the client. Session route snapshots preserve history if the catalog changes.
- One active flight per account, enforced by a PostgreSQL partial unique index. Per-account advisory locks serialize state changes, including requests handled by different server instances.
- Heartbeats every 15 seconds, validated using server timestamps. A gap greater than 120 seconds freezes at the last checkpoint. Reopening always restores paused and invalidates the old run token.
- Monotonic browser elapsed time smooths the countdown, independent of animation frame rate and device wall-clock changes. Completion requires a server acknowledgement.
- Run tokens, versions, sequence numbers, and idempotency keys protect against conflicting tabs and duplicate requests. Completed/cancelled states are final.
- HttpOnly session cookies, hashed random tokens, Argon2id passwords, exact-origin validation, per-username database-backed authentication throttling, and account-scoped SQL queries.
- Page lifecycle pause is best effort; failed close signals recover from the last server checkpoint. This may lose roughly one heartbeat interval or more under network/background throttling.

## Source map

- `app/api/[...path]/route.ts`: authenticated API, validation, account actions, history/statistics.
- `lib/focus.ts`: transactional state machine and ownership.
- `lib/timer.ts`: pure server time advancement rules.
- `lib/catalog.ts`: curated routes, airport coordinates, distance calculation.
- `components/FlightApp.tsx`: session controller and responsive product flows.
- `components/Globe.tsx`: interactive Earth, great-circle route and airplane.
- `db/001-init.sql`, `scripts/init-db.ts`: schema and repeatable initialization/seed.
- `ASSETS.md`: imagery, data sources and licenses.

The initial PRD proposed Drizzle; this implementation uses direct parameterized PostgreSQL queries to keep locking, transitions, and database setup explicit. Airports are embedded in route records instead of a separate normalized airport table. All scene assets are included locally; optional Google Fonts gracefully fall back to system fonts.

## Verification

`npm test` checks deterministic timing, lost leases, paused/final states, long route durations and distances. `tests/integration.ts` runs HTTP/database scenarios against a running local app and a disposable initialized PostgreSQL database:

```sh
TEST_BASE_URL=http://localhost:3000 npx tsx tests/integration.ts
```

This creates unique test accounts and flight records. **Use only a disposable test database.** See `VERIFICATION.md` for actual checks performed and remaining deployment verification.
