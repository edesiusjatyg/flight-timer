"use client";
import dynamic from "next/dynamic";
import { Component, useCallback, useEffect, useRef, useState } from "react";
import {
  Plane,
  Globe2,
  Clock3,
  MapPin,
  Settings,
  History,
  LogOut,
  Play,
  Pause,
  Square,
  RotateCcw,
  Sun,
  Moon,
  X,
  Check,
  LoaderCircle,
  Navigation,
} from "lucide-react";
import { catalog, distance, type Route } from "@/lib/catalog";
const Globe = dynamic(() => import("./Globe"), {
  ssr: false,
  loading: () => (
    <div className="scene-loading">
      <LoaderCircle className="spin" />
      Menyiapkan Bumi…
    </div>
  ),
});
type Session = {
  id: string;
  route_snapshot: Route;
  activity: string;
  state: "running" | "paused" | "completed" | "cancelled";
  target_ms: number;
  accumulated_active_ms: number;
  version: number;
  run_id: string | null;
  run_sequence: number;
  is_demo: boolean;
  pause_reason: string | null;
  started_at: string;
};
type User = { id: string; username: string };
async function api(path: string, body?: unknown) {
  const res = await fetch("/api/" + path, {
    method: body === undefined ? "GET" : "POST",
    headers:
      body === undefined ? undefined : { "Content-Type": "application/json" },
    body: body === undefined ? undefined : JSON.stringify(body),
    cache: "no-store",
  });
  const data = await res.json();
  if (!res.ok)
    throw Object.assign(new Error(data.error), { status: res.status });
  return data;
}
function time(ms: number) {
  const s = Math.max(0, Math.ceil(ms / 1000));
  return [Math.floor(s / 3600), Math.floor(s / 60) % 60, s % 60]
    .map((n) => String(n).padStart(2, "0"))
    .join(":");
}
function duration(min: number) {
  return `${Math.floor(min / 60) ? Math.floor(min / 60) + "j " : ""}${min % 60 ? (min % 60) + "m" : ""}`.trim();
}
class SceneBoundary extends Component<
  { children: React.ReactNode },
  { error: boolean }
> {
  state = { error: false };
  static getDerivedStateFromError() {
    return { error: true };
  }
  render() {
    return this.state.error ? (
      <div className="scene-loading">
        Globe tidak dapat dimuat. Kontrol timer tetap tersedia.
      </div>
    ) : (
      this.props.children
    );
  }
}
export default function FlightApp() {
  const [user, setUser] = useState<User | null>(null),
    [loading, setLoading] = useState(true),
    [configured, setConfigured] = useState(true),
    [register, setRegister] = useState(false),
    [error, setError] = useState(""),
    [busy, setBusy] = useState(false);
  const [routes, setRoutes] = useState<Route[]>(catalog),
    [selected, setSelected] = useState(catalog[0]),
    [activity, setActivity] = useState(""),
    [demo, setDemo] = useState(false),
    [session, setSession] = useState<Session | null>(null),
    [remaining, setRemaining] = useState(0),
    [modal, setModal] = useState<
      "route" | "boarding" | "settings" | "history" | "cancel" | null
    >(null),
    [rotate, setRotate] = useState(true),
    [night, setNight] = useState(true),
    [reset, setReset] = useState(0),
    [history, setHistory] = useState<Session[]>([]),
    [stats, setStats] = useState({
      focus_ms: 0,
      completed: 0,
      cities: 0,
      distance: 0,
    }),
    [offset, setOffset] = useState(0),
    [historyDemo, setHistoryDemo] = useState(false),
    [online, setOnline] = useState(true);
  const [needsRecovery, setNeedsRecovery] = useState(false);
  const dialogRef = useRef<HTMLElement>(null);
  const snapshot = useRef<{ s: Session | null; at: number }>({
      s: null,
      at: 0,
    }),
    pending = useRef(false),
    seq = useRef(0),
    completeRetry = useRef(0);
  const receive = useCallback((s: Session | null) => {
    snapshot.current = { s, at: performance.now() };
    seq.current = s?.run_sequence ?? 0;
    setSession(s);
    setRemaining(s ? Math.max(0, s.target_ms - s.accumulated_active_ms) : 0);
  }, []);
  useEffect(() => {
    if (!modal) return;
    const before = document.activeElement as HTMLElement | null;
    const dialog = dialogRef.current;
    const selectors =
      'button:not(:disabled),a[href],input:not(:disabled),select:not(:disabled),[tabindex="0"]';
    const focusable = () =>
      Array.from(dialog?.querySelectorAll<HTMLElement>(selectors) ?? []);
    focusable()[0]?.focus();
    const key = (e: KeyboardEvent) => {
      if (e.key === "Escape") {
        e.preventDefault();
        setModal(null);
      }
      if (e.key === "Tab") {
        const nodes = focusable(),
          first = nodes[0],
          last = nodes[nodes.length - 1];
        if (e.shiftKey && document.activeElement === first) {
          e.preventDefault();
          last?.focus();
        } else if (!e.shiftKey && document.activeElement === last) {
          e.preventDefault();
          first?.focus();
        }
      }
    };
    document.addEventListener("keydown", key);
    return () => {
      document.removeEventListener("keydown", key);
      before?.focus();
    };
  }, [modal]);
  const refreshStats = useCallback(async () => {
    setStats(await api("stats"));
  }, []);
  const bootstrap = useCallback(async () => {
    const [u, r, p, s] = await Promise.all([
      api("auth/me"),
      api("routes"),
      api("preferences"),
      api("focus/bootstrap", {}),
    ]);
    setUser(u);
    setRoutes(r);
    if (r.length) setSelected(r[0]);
    setRotate(
      p.auto_rotate &&
        !window.matchMedia("(prefers-reduced-motion: reduce)").matches,
    );
    setNight(p.lighting_mode === "night");
    receive(s);
    setNeedsRecovery(false);
    await refreshStats();
  }, [receive, refreshStats]);
  useEffect(() => {
    api("health")
      .then((h) => {
        setConfigured(h.configured);
        if (h.configured) return bootstrap();
      })
      .catch((e) => {
        if (e.status !== 401) setError(e.message);
      })
      .finally(() => setLoading(false));
  }, [bootstrap]);
  const control = useCallback(
    async (op: string) => {
      if (pending.current) return;
      const s = snapshot.current.s;
      if (!s) return;
      pending.current = true;
      try {
        const result = await api(`focus/${s.id}/${op}`, {
          version: s.version,
          run_id: s.run_id,
          sequence: ++seq.current,
          request_key: crypto.randomUUID(),
        });
        receive(result);
        if (["completed", "cancelled"].includes(result.state))
          await refreshStats();
      } catch (e: any) {
        setError(e.message);
        setNeedsRecovery(true);
        if (e.status === 409) {
          try {
            const current = await api("focus/current");
            receive(
              current?.state === "running"
                ? {
                    ...current,
                    state: "paused",
                    pause_reason:
                      "Perjalanan dikendalikan tab lain. Pulihkan untuk mengambil kendali.",
                  }
                : current,
            );
            setNeedsRecovery(true);
          } catch {}
        } else {
          const local = snapshot.current.s;
          if (local?.state === "running")
            receive({
              ...local,
              state: "paused",
              pause_reason:
                "Sinkronisasi terputus. Muat ulang saat tersambung.",
            });
        }
      } finally {
        pending.current = false;
      }
    },
    [receive, refreshStats],
  );
  useEffect(() => {
    const ticker = setInterval(() => {
      const { s, at } = snapshot.current;
      if (!s) return;
      const left = Math.max(
        0,
        s.target_ms -
          s.accumulated_active_ms -
          (s.state === "running" ? performance.now() - at : 0),
      );
      setRemaining(left);
      if (
        left === 0 &&
        s.state === "running" &&
        performance.now() > completeRetry.current
      ) {
        completeRetry.current = performance.now() + 3000;
        void control("heartbeat");
      }
    }, 200);
    const heartbeat = setInterval(() => {
      if (snapshot.current.s?.state === "running") void control("heartbeat");
    }, 15000);
    const leave = () => {
      const s = snapshot.current.s;
      if (s?.state === "running") {
        const payload = JSON.stringify({
          version: s.version,
          run_id: s.run_id,
        });
        navigator.sendBeacon(
          `/api/focus/${s.id}/pause`,
          new Blob([payload], { type: "application/json" }),
        );
      }
    };
    const visibility = () => {
      if (
        document.visibilityState === "hidden" &&
        snapshot.current.s?.state === "running"
      )
        void control("heartbeat");
    };
    const offline = () => {
      setOnline(false);
      setNeedsRecovery(true);
      const s = snapshot.current.s;
      if (s?.state === "running")
        receive({
          ...s,
          state: "paused",
          pause_reason: "Anda offline. Sambungkan kembali lalu muat ulang.",
        });
    };
    const on = () => {
      setOnline(true);
      setError(
        "Koneksi kembali. Muat ulang untuk memulihkan checkpoint server.",
      );
    };
    const pageshow = (e: PageTransitionEvent) => {
      if (e.persisted) void bootstrap().catch((e) => setError(e.message));
    };
    window.addEventListener("pagehide", leave);
    window.addEventListener("pageshow", pageshow);
    document.addEventListener("visibilitychange", visibility);
    window.addEventListener("offline", offline);
    window.addEventListener("online", on);
    return () => {
      clearInterval(ticker);
      clearInterval(heartbeat);
      window.removeEventListener("pagehide", leave);
      window.removeEventListener("pageshow", pageshow);
      document.removeEventListener("visibilitychange", visibility);
      window.removeEventListener("offline", offline);
      window.removeEventListener("online", on);
    };
  }, [control, receive, bootstrap]);
  async function action(fn: () => Promise<void>) {
    if (busy) return;
    setBusy(true);
    setError("");
    try {
      await fn();
    } catch (e: any) {
      setError(e.message);
    } finally {
      setBusy(false);
    }
  }
  async function authenticate(e: React.FormEvent<HTMLFormElement>) {
    e.preventDefault();
    const f = new FormData(e.currentTarget);
    if (register && f.get("password") !== f.get("confirm"))
      return setError("Konfirmasi password tidak sama.");
    await action(async () => {
      await api(register ? "auth/register" : "auth/login", {
        username: f.get("username"),
        password: f.get("password"),
      });
      await bootstrap();
    });
  }
  async function start() {
    await action(async () => {
      receive(
        await api("focus/start", {
          route_id: selected.id,
          activity,
          is_demo: demo,
          request_key: crypto.randomUUID(),
        }),
      );
      setModal(null);
    });
  }
  async function openHistory(next = 0) {
    await action(async () => {
      const rows = await api("history?offset=" + next);
      setHistory(next ? [...history, ...rows] : rows);
      setOffset(next);
      setModal("history");
    });
  }
  const active = session && ["running", "paused"].includes(session.state),
    done = session?.state === "completed",
    route = active || done ? session.route_snapshot : selected,
    progress = session
      ? Math.min(1, (session.target_ms - remaining) / session.target_ms)
      : 0;
  return (
    <main className="app">
      <header className="topbar">
        <a className="brand" href="/">
          <span className="brand-mark">
            <Plane size={22} />
          </span>
          flight<span className="brand-light">timer</span>
          <span className="brand-dot">.</span>
        </a>
        <nav>
          <span className="nav-label">YOUR TIME. YOUR DESTINATION.</span>
          {user && (
            <>
              <button
                className="icon-button"
                aria-label="Riwayat"
                onClick={() => openHistory()}
              >
                <History size={19} />
              </button>
              <button
                className="icon-button"
                aria-label="Pengaturan"
                onClick={() => setModal("settings")}
              >
                <Settings size={19} />
              </button>
              <span className="avatar">
                {user.username.slice(0, 1).toUpperCase()}
              </span>
            </>
          )}
        </nav>
      </header>
      {error && (
        <div role="alert" className="toast">
          <span>{error}</span>
          <button aria-label="Tutup pesan" onClick={() => setError("")}>
            <X size={16} />
          </button>
        </div>
      )}
      <div className="scene">
        <SceneBoundary>
          <Globe
            route={route}
            progress={progress}
            night={night}
            rotate={rotate}
            reset={reset}
          />
        </SceneBoundary>
      </div>
      <div className="coordinate">
        EARTH / 01<span>BLUE PLANET · ENDLESS POSSIBILITIES</span>
      </div>
      <div className="scene-tools">
        <button
          aria-label="Reset kamera"
          title="Reset kamera"
          onClick={() => setReset((x) => x + 1)}
        >
          <RotateCcw size={18} />
        </button>
        <button
          aria-label="Ganti pencahayaan"
          title="Ganti pencahayaan"
          onClick={() => setNight(!night)}
        >
          {night ? <Sun size={18} /> : <Moon size={18} />}
        </button>
      </div>
      {loading ? (
        <div className="auth-card">
          <LoaderCircle className="spin" /> Memuat perjalanan…
        </div>
      ) : !user ? (
        <section className="auth-layout">
          <div className="hero-copy">
            <div className="eyebrow">
              <span /> A LITTLE FOCUS. A WORLD OF POSSIBILITIES.
            </div>
            <h1>
              Let your focus
              <br />
              take <em>flight.</em>
            </h1>
            <p>
              Ubah waktu fokus menjadi perjalanan.
              <br />
              Pilih tujuan, tenangkan pikiran, dan berangkat.
            </p>
            <div className="hero-meta">
              <Globe2 size={16} /> 6 rute pilihan <span>·</span>
              <Clock3 size={16} /> Waktu untuk dirimu
            </div>
          </div>
          <form className="auth-card" onSubmit={authenticate}>
            <span className="eyebrow">WELCOME ABOARD</span>
            <h2>
              {register ? "Mulai perjalananmu." : "Siap untuk berangkat?"}
            </h2>
            <p>
              {register
                ? "Buat akun untuk menyimpan setiap perjalanan."
                : "Masuk dan temukan ruang untuk fokus."}
            </p>
            {!configured && (
              <div className="notice">
                Database belum tersambung. Atur DATABASE_URL dan ikuti
                how-to-init.md untuk memulai.
              </div>
            )}
            <label>
              Username
              <input
                name="username"
                placeholder="Nama penumpang"
                required
                minLength={3}
                maxLength={24}
                pattern="[a-zA-Z0-9_]+"
                autoComplete="username"
              />
            </label>
            <label>
              Password
              <input
                name="password"
                type="password"
                placeholder="Minimal 8 karakter"
                required
                minLength={8}
                maxLength={128}
                autoComplete={register ? "new-password" : "current-password"}
              />
            </label>
            {register && (
              <label>
                Konfirmasi password
                <input
                  name="confirm"
                  type="password"
                  placeholder="Ulangi password"
                  required
                  autoComplete="new-password"
                />
              </label>
            )}
            <button className="primary" disabled={busy || !configured}>
              {busy ? (
                <LoaderCircle className="spin" size={18} />
              ) : (
                <Plane size={18} />
              )}{" "}
              {register ? "Buat Akun" : "Masuk ke Kabin"}
            </button>
            <div className="auth-switch">
              {register ? "Sudah punya akun?" : "Belum punya akun?"}{" "}
              <button
                type="button"
                onClick={() => {
                  setRegister(!register);
                  setError("");
                }}
              >
                {register ? "Masuk" : "Daftar sekarang"}
              </button>
            </div>
            <div className="auth-note">
              Perjalananmu tersimpan, kapan pun kamu kembali.
            </div>
          </form>
        </section>
      ) : (
        <>
          <section className="journey-heading">
            <div className="eyebrow">
              <span />{" "}
              {active
                ? "YOUR JOURNEY IS IN PROGRESS"
                : done
                  ? "WELCOME TO YOUR DESTINATION"
                  : "YOUR NEXT CHAPTER STARTS HERE"}
            </div>
            <h1>
              {done ? (
                "Touchdown."
              ) : active ? (
                "Stay in your flow."
              ) : (
                <>
                  Where will your
                  <br />
                  <em>focus take you?</em>
                </>
              )}
            </h1>
            <p>
              {active
                ? session.activity || "Satu perjalanan. Satu hal yang berarti."
                : done
                  ? "Satu tujuan tercapai. Waktu yang berarti."
                  : `Selamat datang, ${user.username}. Saatnya memberi ruang untuk hal yang berarti.`}
            </p>
          </section>
          <div className="flight-status">
            <span className="status-line" />
            {active
              ? (session.is_demo ? "MODE DEMO · " : "") +
                (session.state === "running" ? "IN FLIGHT" : "PAUSED")
              : done
                ? "ARRIVED"
                : "READY FOR TAKEOFF"}
            <span className="status-sub">
              {route.origin.iata} <span className="dashed">······</span>{" "}
              <Plane size={14} /> <span className="dashed">······</span>{" "}
              {route.destination.iata}
            </span>
          </div>
          <section className="journey-panel">
            {active || done ? (
              <>
                <div className="panel-top">
                  <span className="eyebrow">
                    {session.is_demo
                      ? "MODE DEMO · 60 DETIK"
                      : "YOUR BOARDING PASS"}
                  </span>
                  <span className={"pill " + (done ? "arrived" : "")}>
                    {done
                      ? "Mendarat"
                      : session.state === "paused"
                        ? "Dijeda"
                        : online
                          ? "Tersinkron"
                          : "Offline"}
                  </span>
                </div>
                <div className="route-row">
                  <div>
                    <strong>{route.origin.iata}</strong>
                    <span>{route.origin.city}</span>
                  </div>
                  <div className="route-track">
                    <span />
                    <Plane size={22} />
                    <span />
                  </div>
                  <div className="align-right">
                    <strong>{route.destination.iata}</strong>
                    <span>{route.destination.city}</span>
                  </div>
                </div>
                <div className="timer">
                  {done ? "00:00:00" : time(remaining)}
                </div>
                <div className="timer-caption">
                  {done
                    ? "TUJUAN TERCAPAI"
                    : remaining === 0 && session.state === "running"
                      ? "MENUNGGU KONFIRMASI SERVER"
                      : "WAKTU FOKUS TERSISA"}
                </div>
                <div className="progress-track">
                  <div style={{ width: `${progress * 100}%` }} />
                </div>
                <div className="progress-label">
                  <span>{Math.round(progress * 100)}% perjalanan</span>
                  <span>{distance(route).toLocaleString()} km jarak rute</span>
                </div>
                {session.state === "paused" && (
                  <p className="pause-reason">{session.pause_reason}</p>
                )}
                {session.state === "running" && (
                  <p className="eta">
                    Estimasi tiba{" "}
                    {new Date(Date.now() + remaining).toLocaleTimeString(
                      "id-ID",
                      { hour: "2-digit", minute: "2-digit" },
                    )}{" "}
                    · waktu lokal
                  </p>
                )}
                <div className="flight-actions">
                  {done ? (
                    <button
                      className="primary"
                      onClick={() => {
                        receive(null);
                        setModal("route");
                      }}
                    >
                      <Plane size={18} /> Perjalanan Berikutnya
                    </button>
                  ) : (
                    <>
                      <button
                        className="primary"
                        disabled={busy || !online}
                        onClick={() =>
                          action(() =>
                            needsRecovery
                              ? bootstrap()
                              : control(
                                  session.state === "running"
                                    ? "pause"
                                    : "resume",
                                ),
                          )
                        }
                      >
                        {session.state === "running" ? (
                          <Pause size={18} />
                        ) : (
                          <Play size={18} />
                        )}{" "}
                        {needsRecovery
                          ? "Pulihkan Perjalanan"
                          : session.state === "running"
                            ? "Jeda Perjalanan"
                            : "Lanjutkan Perjalanan"}
                      </button>
                      <button
                        className="secondary square"
                        aria-label="Akhiri sesi"
                        onClick={() => setModal("cancel")}
                      >
                        <Square size={17} />
                      </button>
                    </>
                  )}
                </div>
              </>
            ) : (
              <>
                <div className="panel-top">
                  <span className="eyebrow">A WINDOW TO DEEP WORK</span>
                  <Navigation size={18} />
                </div>
                <h2>
                  Perjalanan berikutnya
                  <br />
                  dimulai dari sini.
                </h2>
                <p>
                  Pilih rute. Temukan fokusmu.
                  <br />
                  Nikmati setiap menit perjalanan.
                </p>
                <button className="primary" onClick={() => setModal("route")}>
                  <Plane size={18} /> Mulai Perjalanan
                </button>
                <div className="panel-foot">
                  <span>Durasi penerbangan referensi</span>
                  <span>01 : 15 — 06 : 40</span>
                </div>
              </>
            )}
          </section>
          <section className="stats-strip">
            <div>
              <Clock3 />
              <span>
                <strong>
                  {Math.floor(stats.focus_ms / 60000).toLocaleString()}{" "}
                  <small>menit</small>
                </strong>
                <label>Total waktu fokus</label>
              </span>
            </div>
            <div>
              <Plane />
              <span>
                <strong>{stats.completed}</strong>
                <label>Penerbangan selesai</label>
              </span>
            </div>
            <div>
              <MapPin />
              <span>
                <strong>{stats.cities}</strong>
                <label>Tujuan dikunjungi</label>
              </span>
            </div>
            <div>
              <Globe2 />
              <span>
                <strong>
                  {stats.distance.toLocaleString()} <small>km</small>
                </strong>
                <label>Jarak terkumpul</label>
              </span>
            </div>
          </section>
        </>
      )}
      <footer className="footer">
        <span>LESS DISTRACTION. MORE DIRECTION.</span>
        <span>Terbang lebih jauh, satu fokus pada satu waktu.</span>
      </footer>
      {modal && user && (
        <div
          className="modal-backdrop"
          onClick={(e) => {
            if (e.target === e.currentTarget) setModal(null);
          }}
        >
          <section
            ref={dialogRef}
            role="dialog"
            aria-modal="true"
            aria-labelledby="dialog-title"
            className="modal"
          >
            <button
              className="close icon-button"
              aria-label="Tutup dialog"
              onClick={() => setModal(null)}
            >
              <X />
            </button>
            {modal === "route" && (
              <>
                <span className="eyebrow">PLAN YOUR FLIGHT</span>
                <h2 id="dialog-title">Pilih tujuan fokusmu.</h2>
                <p>Durasi mengikuti referensi penerbangan nyata.</p>
                <label>
                  Bandara asal
                  <select
                    value={selected.origin.iata}
                    onChange={(e) =>
                      setSelected(
                        routes.find((r) => r.origin.iata === e.target.value)!,
                      )
                    }
                  >
                    {[
                      ...new Map(
                        routes.map((r) => [r.origin.iata, r.origin]),
                      ).values(),
                    ].map((a) => (
                      <option key={a.iata} value={a.iata}>
                        {a.city} ({a.iata})
                      </option>
                    ))}
                  </select>
                </label>
                <div className="route-options">
                  {routes
                    .filter((r) => r.origin.iata === selected.origin.iata)
                    .map((r) => (
                      <button
                        key={r.id}
                        className={selected.id === r.id ? "selected" : ""}
                        onClick={() => setSelected(r)}
                      >
                        <MapPin size={18} />
                        <span>
                          <strong>{r.destination.city}</strong>
                          <small>
                            {r.destination.iata} · {r.destination.country}
                          </small>
                        </span>
                        <b>{duration(r.minutes)}</b>
                        {selected.id === r.id && <Check size={16} />}
                      </button>
                    ))}
                </div>
                <label>
                  Aktivitas <span className="muted">(opsional)</span>
                  <input
                    value={activity}
                    onChange={(e) => setActivity(e.target.value)}
                    maxLength={120}
                    placeholder="Apa yang ingin kamu selesaikan?"
                  />
                </label>
                <label className="checkbox">
                  <input
                    type="checkbox"
                    checked={demo}
                    onChange={(e) => setDemo(e.target.checked)}
                  />
                  <span>
                    Mode demo · 60 detik
                    <small>Tidak dihitung dalam statistik normal.</small>
                  </span>
                </label>
                <button
                  className="primary"
                  onClick={() => setModal("boarding")}
                >
                  Lihat Boarding Pass <Plane size={18} />
                </button>
              </>
            )}
            {modal === "boarding" && (
              <>
                <span className="eyebrow">CLEARED FOR TAKEOFF</span>
                <h2 id="dialog-title">Boarding pass.</h2>
                <div className="ticket">
                  <div className="route-row">
                    <div>
                      <strong>{selected.origin.iata}</strong>
                      <span>{selected.origin.city}</span>
                    </div>
                    <Plane />
                    <div className="align-right">
                      <strong>{selected.destination.iata}</strong>
                      <span>{selected.destination.city}</span>
                    </div>
                  </div>
                  <div className="ticket-details">
                    <div>
                      <small>PENUMPANG</small>
                      {user.username}
                    </div>
                    <div>
                      <small>DURASI</small>
                      {demo ? "60 detik · Demo" : duration(selected.minutes)}
                    </div>
                    <div>
                      <small>AKTIVITAS</small>
                      {activity || "Waktu untuk fokus"}
                    </div>
                    <div>
                      <small>JARAK RUTE</small>
                      {distance(selected)} km
                    </div>
                  </div>
                  <div className="barcode" />
                  <span className="eyebrow">FLIGHT TIMER · {selected.id}</span>
                </div>
                <p className="small">
                  Referensi normal: {duration(selected.minutes)}.{" "}
                  <a href={selected.source} target="_blank" rel="noreferrer">
                    Sumber maskapai
                  </a>
                  . Durasi operasional dapat berbeda.
                </p>
                <button disabled={busy} className="primary" onClick={start}>
                  {busy ? (
                    <LoaderCircle className="spin" size={18} />
                  ) : (
                    <Plane size={18} />
                  )}{" "}
                  Mulai Penerbangan
                </button>
                <button
                  className="text-button"
                  onClick={() => setModal("route")}
                >
                  Ubah rute
                </button>
              </>
            )}
            {modal === "cancel" && (
              <>
                <span className="eyebrow">END THIS JOURNEY?</span>
                <h2 id="dialog-title">Akhiri perjalanan?</h2>
                <p>
                  Waktu fokus yang sudah tersimpan tetap dicatat. Kamu dapat
                  memulai perjalanan baru setelah ini.
                </p>
                <button
                  className="primary danger"
                  onClick={() =>
                    action(async () => {
                      await control("cancel");
                      if (snapshot.current.s?.state === "cancelled") {
                        receive(null);
                        setModal(null);
                      } else if (snapshot.current.s?.state === "completed")
                        setModal(null);
                    })
                  }
                  disabled={busy}
                >
                  Akhiri dan Simpan
                </button>
                <button className="text-button" onClick={() => setModal(null)}>
                  Kembali ke perjalanan
                </button>
              </>
            )}
            {modal === "history" && (
              <>
                <span className="eyebrow">YOUR FLIGHT LOG</span>
                <h2 id="dialog-title">Setiap menit berarti.</h2>
                <p>Perjalanan yang selesai dan dibatalkan.</p>
                <div className="tabs">
                  <button
                    className={!historyDemo ? "selected" : ""}
                    onClick={() => setHistoryDemo(false)}
                  >
                    Perjalanan
                  </button>
                  <button
                    className={historyDemo ? "selected" : ""}
                    onClick={() => setHistoryDemo(true)}
                  >
                    Demo
                  </button>
                </div>
                <div className="history-list">
                  {history.filter((s) => s.is_demo === historyDemo).length ===
                    0 && (
                    <div className="empty">
                      <Plane />
                      <h3>Belum ada perjalanan.</h3>
                      <p>Perjalananmu berikutnya menunggu.</p>
                    </div>
                  )}
                  {history
                    .filter((s) => s.is_demo === historyDemo)
                    .map((s) => (
                      <div className="history-item" key={s.id}>
                        <div className="history-icon">
                          <Plane size={20} />
                        </div>
                        <div>
                          <strong>
                            {s.route_snapshot.origin.iata} ·{" "}
                            {s.route_snapshot.destination.iata}
                          </strong>
                          <span>{s.activity || "Waktu untuk fokus"}</span>
                          <small>
                            {new Date(s.started_at).toLocaleString("id-ID")}
                          </small>
                        </div>
                        <div className="align-right">
                          <span className="pill">
                            {s.state === "completed" ? "Selesai" : "Dibatalkan"}
                          </span>
                          <span>
                            {time(s.accumulated_active_ms)} /{" "}
                            {time(s.target_ms)}
                          </span>
                        </div>
                      </div>
                    ))}
                </div>
                {history.length >= offset + 20 && (
                  <button
                    className="secondary"
                    onClick={() => openHistory(offset + 20)}
                    disabled={busy}
                  >
                    Muat lebih banyak
                  </button>
                )}
              </>
            )}
            {modal === "settings" && (
              <>
                <span className="eyebrow">MAKE YOURSELF AT HOME</span>
                <h2 id="dialog-title">Pengaturan kabin.</h2>
                <label className="setting-row">
                  Rotasi otomatis
                  <input
                    type="checkbox"
                    checked={rotate}
                    onChange={(e) => {
                      const v = e.target.checked;
                      setRotate(v);
                      void action(async () => {
                        await api("preferences", {
                          auto_rotate: v,
                          lighting_mode: night ? "night" : "day",
                        });
                      });
                    }}
                  />
                </label>
                <label className="setting-row">
                  Pencahayaan
                  <select
                    value={night ? "night" : "day"}
                    onChange={(e) => {
                      const v = e.target.value;
                      setNight(v === "night");
                      void action(async () => {
                        await api("preferences", {
                          auto_rotate: rotate,
                          lighting_mode: v,
                        });
                      });
                    }}
                  >
                    <option value="night">Malam</option>
                    <option value="day">Siang</option>
                  </select>
                </label>
                <button
                  className="secondary"
                  onClick={() => setReset((x) => x + 1)}
                >
                  <RotateCcw size={16} /> Reset kamera
                </button>
                <hr />
                <h3>Ganti password</h3>
                <form
                  onSubmit={(e) => {
                    e.preventDefault();
                    const form = e.currentTarget;
                    const f = new FormData(form);
                    void action(async () => {
                      await api("auth/password", {
                        oldPassword: f.get("oldPassword"),
                        password: f.get("password"),
                      });
                      form.reset();
                      setModal(null);
                    });
                  }}
                >
                  <label>
                    Password lama
                    <input
                      name="oldPassword"
                      type="password"
                      autoComplete="current-password"
                      required
                      maxLength={128}
                    />
                  </label>
                  <label>
                    Password baru
                    <input
                      name="password"
                      type="password"
                      autoComplete="new-password"
                      required
                      minLength={8}
                      maxLength={128}
                    />
                  </label>
                  <button className="secondary" disabled={busy}>
                    Simpan Password
                  </button>
                </form>
                <p className="small muted">
                  Pemulihan password mandiri belum tersedia. Simpan password di
                  password manager.
                </p>
                <button
                  className="text-button logout"
                  disabled={busy}
                  onClick={() =>
                    action(async () => {
                      if (snapshot.current.s?.state === "running")
                        await control("pause");
                      await api("auth/logout", {});
                      setUser(null);
                      receive(null);
                      setModal(null);
                    })
                  }
                >
                  <LogOut size={16} /> Keluar dari akun
                </button>
              </>
            )}
          </section>
        </div>
      )}
    </main>
  );
}
