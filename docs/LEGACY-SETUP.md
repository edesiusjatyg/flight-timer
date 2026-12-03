# Archived web setup

These steps apply only to the superseded web implementation.

# Initialize Flight Timer

## What you need

- Node.js 22 LTS or newer, npm, and the source repository.
- A PostgreSQL database (Xata's PostgreSQL offering is supported).
- The **full PostgreSQL connection string**. An Xata API key is not sufficient. Copy the PostgreSQL connection URL from your Xata database's connection settings. It looks like `postgresql://USER:PASSWORD@HOST:5432/DATABASE?sslmode=require`.

## 1. Install

```sh
npm ci
cp .env.example .env.local
```

Edit `.env.local` locally:

```dotenv
DATABASE_URL=postgresql://USER:PASSWORD@HOST:5432/DATABASE?sslmode=require
APP_ORIGIN=http://localhost:3000
```

Keep the TLS options supplied by your database provider. Do not disable certificate verification. URL-encode special characters in a password if manually assembling a URL. Never commit `.env.local` or use `NEXT_PUBLIC_DATABASE_URL`.

## 2. Create all tables and seed routes

From the repository root:

```sh
npm run db:init
```

The command reads `.env.local`, opens one transaction, obtains a migration lock, creates the schema from `db/001-init.sql`, creates indexes/constraints, and upserts all six routes. It prints:

```text
Database initialized: schema ready, 6 routes seeded. Existing users and sessions preserved.
```

It is safe to run this command again. It does not delete users or flight history. There are no default accounts or passwords. Create your own account in the app.

Tables created: `users`, `auth_sessions`, `auth_attempts`, `routes`, `focus_sessions`, `request_results`, and `preferences`. Airport data is held inside catalog route JSON and copied into immutable flight snapshots. This implementation uses parameterized PostgreSQL queries directly rather than an ORM. Schema changes after this initial version should be added as new numbered migrations, not by resetting production.

If Xata supplies separate pooled and direct URLs, use its direct connection URL for initialization. Use its pooled PostgreSQL URL for the app if recommended by your Xata plan. Both must point at the same database/branch. The runtime pool is limited to three connections per function instance; size the provider pool for your deployment.

## 3. Run locally

```sh
npm run dev
```

Open `http://localhost:3000`, choose **Daftar sekarang**, and create an account. Select a route, enable **Mode demo**, review your boarding pass, and start a 60-second test flight.

Verify pause/resume, closing and reopening the tab (it must recover paused), completion, and the Demo history tab. Demo flights never count toward normal statistics. Real routes last 75–400 minutes.

## 4. Validate production build

```sh
npm test
npm run build
npm start
```

`npm run typecheck` is available separately. A production build does not require database credentials; registration and sessions require an initialized database at runtime. Integration tests are documented in README.

## 5. Deploy on Vercel

1. Import this GitHub repository as a Vercel project. Use the **Next.js** framework preset and Node.js **22.x** (or a newer supported LTS). Leave root directory at the repository root.
2. In **Settings → Environment Variables**, add `DATABASE_URL` for Production. Add `APP_ORIGIN` equal to your exact public HTTPS origin, for example `https://flight-timer.vercel.app`, with no trailing slash. `APP_ORIGIN` is an origin, not an API path.
3. Run `npm run db:init` locally against the production database once before testing the deployment. You can use your local `.env.local` with the production URL just for this operation. No migration command runs automatically during Vercel builds.
4. Deploy. If you only learn the assigned domain after the first deployment, set `APP_ORIGIN` to that domain and redeploy. A custom domain requires updating `APP_ORIGIN` and redeploying.
5. Pick a Vercel function region close to the database when your plan permits it.
6. Create a new account on the deployed app and run the 60-second demo. Test login/logout and reopen recovery. Check from a second browser that each account has separate history.

**Preview deployments:** use a separate test database or Xata branch and initialize that branch with the same command. Set Production and Preview variables separately. For changing preview URLs, leave `APP_ORIGIN` unset in Preview: the server falls back to Vercel's `VERCEL_URL`. Use the actual generated deployment URL when testing. Set `APP_ORIGIN` explicitly if using a stable preview domain. Do not point preview tests at production data.

## Troubleshooting

- **Database not configured:** set the server-side `DATABASE_URL`, then restart/redeploy.
- **Relation does not exist:** run `npm run db:init` against the exact database used by the app.
- **SSL/authentication/timeout errors:** copy the PostgreSQL URL again, preserve its TLS parameters, and verify the database allows connections from Vercel. An API endpoint or API key cannot replace the PostgreSQL URL.
- **Origin request rejected:** `APP_ORIGIN` must match the address bar's scheme and host exactly. Redeploy after changing Vercel environment variables.
- **Flight paused in background:** browsers may throttle heartbeat timers. After a 120-second gap the server keeps the last saved checkpoint and requires resume. This prevents a closed tab from completing a flight automatically.
- **Opened in another tab:** reload to recover paused and take control, then explicitly resume. Only one tab controls a flight.
- **Forgot password:** self-service password reset is intentionally outside this version. Use a password manager. Changing a known password is available in Settings and revokes other login sessions.

## Data maintenance

Keep provider backups enabled. Updates to route seeds preserve snapshots in existing flights. Do not reset or drop tables when deploying. Expired auth sessions, old rate-limit buckets, and old idempotency records may be cleaned by a separate maintenance job after an appropriate retention period; no periodic job is needed for timer correctness.
