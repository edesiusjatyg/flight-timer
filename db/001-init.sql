CREATE TABLE IF NOT EXISTS users (id uuid PRIMARY KEY, username text NOT NULL, username_normalized text NOT NULL UNIQUE, password_hash text NOT NULL, created_at timestamptz NOT NULL DEFAULT now());
CREATE TABLE IF NOT EXISTS auth_sessions (id uuid PRIMARY KEY, user_id uuid NOT NULL REFERENCES users(id) ON DELETE CASCADE, token_hash text NOT NULL UNIQUE, expires_at timestamptz NOT NULL, revoked_at timestamptz);
CREATE INDEX IF NOT EXISTS auth_user_idx ON auth_sessions(user_id);
CREATE TABLE IF NOT EXISTS auth_attempts (key_hash text PRIMARY KEY, attempt_count integer NOT NULL DEFAULT 0, window_started_at timestamptz NOT NULL DEFAULT now(), blocked_until timestamptz);
CREATE TABLE IF NOT EXISTS routes (id text PRIMARY KEY, data jsonb NOT NULL, enabled boolean NOT NULL DEFAULT true);
CREATE TABLE IF NOT EXISTS focus_sessions (id uuid PRIMARY KEY, user_id uuid NOT NULL REFERENCES users(id) ON DELETE CASCADE, route_snapshot jsonb NOT NULL, activity text NOT NULL DEFAULT '', target_ms bigint NOT NULL CHECK(target_ms>0), accumulated_active_ms bigint NOT NULL DEFAULT 0 CHECK(accumulated_active_ms>=0 AND accumulated_active_ms<=target_ms), state text NOT NULL CHECK(state IN ('running','paused','completed','cancelled')), run_id uuid, run_sequence integer NOT NULL DEFAULT 0, last_checkpoint_at timestamptz NOT NULL, version integer NOT NULL DEFAULT 1, pause_reason text, started_at timestamptz NOT NULL DEFAULT now(), ended_at timestamptz, is_demo boolean NOT NULL DEFAULT false);
CREATE UNIQUE INDEX IF NOT EXISTS one_active_focus ON focus_sessions(user_id) WHERE state IN ('running','paused');
CREATE INDEX IF NOT EXISTS focus_history_idx ON focus_sessions(user_id, started_at DESC);
CREATE TABLE IF NOT EXISTS request_results (user_id uuid NOT NULL REFERENCES users(id) ON DELETE CASCADE, request_key uuid NOT NULL, operation text NOT NULL, result_reference uuid NOT NULL REFERENCES focus_sessions(id), result jsonb, created_at timestamptz NOT NULL DEFAULT now(), PRIMARY KEY(user_id,request_key,operation));
CREATE TABLE IF NOT EXISTS preferences (user_id uuid PRIMARY KEY REFERENCES users(id) ON DELETE CASCADE, auto_rotate boolean NOT NULL DEFAULT true, lighting_mode text NOT NULL DEFAULT 'night' CHECK(lighting_mode IN ('day','night')));

ALTER TABLE request_results ADD COLUMN IF NOT EXISTS result jsonb;
