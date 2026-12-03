# Archived web verification

These historical results do not validate the native v4 application.

# Verification — 1 December 2026

## Passed

- `npm run build`: optimized Next.js production build and TypeScript compilation.
- `npm run typecheck`: strict TypeScript validation.
- `npm test`: five deterministic tests for server time advancement, completion clamping, lost leases, paused/final states, clock rollback, route durations, and great-circle distances.
- `npm run db:init` repeated against disposable local PostgreSQL: schema and six routes initialize without deleting existing data.
- `npx tsx tests/integration.ts` against the production Next.js server and disposable PostgreSQL:
  - Registration/login and account-scoped access.
  - Route catalog and server-enforced normal/demo durations.
  - Duplicate starts and concurrent starts produce one active flight.
  - Bootstrap pauses at the last saved checkpoint and invalidates old runs.
  - Retried resume returns its original response and cannot reveal a newer run token.
  - Read-only status never exposes a run token.
  - Duplicate heartbeats do not add time twice.
  - A 121-second heartbeat gap pauses without adding unconfirmed time.
  - Server-confirmed demo completion and final-state retries.
  - Demo sessions are excluded from normal statistics.
  - Partial cancellation time counts exactly once.
  - Cross-origin mutation rejection.
  - Password change revokes other authentication sessions.
  - Logout revokes the cookie and reopening restores paused.
- Production dependency audit: no reported vulnerabilities at verification time.
- Airport coordinates checked against the public-domain OurAirports-derived airport-codes dataset.
- NASA Earth texture downloaded from the official NASA 3D Resources repository and opened for inspection.

Integration tests advance persisted server checkpoints directly in a disposable database rather than waiting several hours. This tests timer state transitions, not browser scheduling.

## Pending on the deployed app

The managed browser preview relay failed to start (`timed out waiting for relay readiness`). Interactive visual and UI smoke testing could not be completed in this environment. No browser visual pass is claimed.

After Vercel deployment and database initialization, check:

1. Desktop and mobile form/layout readability, keyboard dialog handling, and touch controls.
2. Globe texture, airport marker positions, route arc, airplane orientation and progress at 0/50/100%.
3. Rotate/zoom/reset and day/night controls; inspect WebGL errors on the target device.
4. A full 60-second demo through the UI, including pause/resume and saved landing/history.
5. Tab close, refresh, offline recovery, background throttling, and two-tab takeover in real browsers.
6. Vercel-to-Xata TLS connectivity, production cookies/origin, persistent data after redeploy, and a second browser/account.

Xata credentials and Vercel deployment were not provided during implementation. The app has been tested with disposable PostgreSQL; no live database migration or hosting deployment has been performed.
