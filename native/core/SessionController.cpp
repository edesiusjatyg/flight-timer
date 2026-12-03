#include "SessionController.h"
#include <QScopedValueRollback>
#include <QUuid>
#include <algorithm>
namespace Flight {
SessionController::SessionController(LocalStore &store,const RouteCatalog &catalog,QObject *parent,Clock clock)
    :QObject(parent),m_store(store),m_catalog(catalog) {
    m_clock.start();
    m_now=clock?std::move(clock):Clock([this](){return m_clock.elapsed();});
    m_timer.setInterval(200);
    connect(&m_timer,&QTimer::timeout,this,&SessionController::evaluate);
}
bool SessionController::initialize(const AppState &state) {
    m_state=state; m_running=false; m_dirty=false; m_displayId=m_state.activeSessionId;
    if(auto s=active();s && s->status==Status::Running) {
        s->status=Status::Paused; s->pauseReason="Sesi dipulihkan dari checkpoint.";
    }
    m_timer.start();
    // Also materialize an empty first-launch profile, and repair a recovered backup.
    const bool saved=persist(); emit changed(); return saved;
}
Session *SessionController::active() {
    for(auto &s:m_state.sessions) if(s.id==m_state.activeSessionId) return &s;
    return nullptr;
}
qint64 SessionController::elapsed() const { return std::max(qint64(0),m_now()-m_segmentStart); }
std::optional<Session> SessionController::session() const {
    for(const auto &s:m_state.sessions) if(s.id==m_displayId) {
        Session result=s;
        if(m_running && s.status==Status::Running) result.activeMs=std::min(s.targetMs,m_segmentBase+elapsed());
        return result;
    }
    return std::nullopt;
}
void SessionController::freeze() {
    if(m_running) {
        if(auto s=active()) s->activeMs=std::min(s->targetMs,m_segmentBase+elapsed());
        m_running=false;
    }
}
bool SessionController::reject(const QString &message) { emit appError(message); return false; }
bool SessionController::persist() {
    m_dirty=true;
    emit persistenceStatus("Menyimpan…",false);
    AppState candidate=m_state; candidate.revision++;
    QString error;
    if(!m_store.save(candidate,error)) {
        if(auto s=active();s && s->status==Status::Running) {
            freeze();
            if(s->activeMs>=s->targetMs) {
                s->status=Status::Completed; s->endedAt=QDateTime::currentDateTimeUtc(); m_state.activeSessionId.clear();
            } else { s->status=Status::Paused; s->pauseReason="Penyimpanan gagal. Simpan ulang sebelum lanjut."; }
        }
        emit persistenceStatus("Gagal menyimpan. Coba lagi.",false);
        emit appError("Data belum tersimpan: "+error); return false;
    }
    m_state.revision=candidate.revision; m_dirty=false; m_lastCheckpoint=m_now();
    emit persistenceStatus(QString(),true); return true;
}
bool SessionController::startSession(const QString &routeId,const QString &activity,bool demo,qint64 customDurationSeconds) {
    if(m_busy) return false;
    QScopedValueRollback<bool> busy(m_busy,true);
    if(auto s=active()) { m_displayId=s->id; emit changed(); return reject("Masih ada perjalanan aktif. Lanjutkan atau akhiri sesi tersebut."); }
    if(m_dirty) return reject("Simpan perubahan terlebih dahulu dengan Coba Lagi.");
    if(customDurationSeconds!=0 && (demo || customDurationSeconds<60 || customDurationSeconds>86400
        || customDurationSeconds%60!=0)) return reject("Durasi khusus harus 1–1440 menit dan tidak dapat digunakan pada Demo.");
    const auto route=m_catalog.find(routeId);
    if(!route || !route->enabled) return reject("Rute tidak tersedia.");
    if(activity.size()>120) return reject("Aktivitas maksimal 120 karakter.");
    Session s; s.id=QUuid::createUuid().toString(QUuid::WithoutBraces); s.route=*route;
    s.activity=activity.trimmed(); s.demo=demo; s.customDuration=customDurationSeconds>0;
    s.targetMs=demo?60000:(s.customDuration?customDurationSeconds*1000:route->durationSeconds*1000);
    s.startedAt=QDateTime::currentDateTimeUtc(); s.status=Status::Running;
    m_state.sessions.append(s); m_state.activeSessionId=s.id; m_displayId=s.id;
    if(!persist()) {
        auto failed=active(); failed->status=Status::Paused; failed->pauseReason="Mulai belum tersimpan. Coba simpan lagi, lalu lanjutkan.";
        emit changed(); return false;
    }
    m_segmentBase=0; m_segmentStart=m_now(); m_running=true;
    emit changed(); return true;
}
bool SessionController::pauseSession(const QString &reason) {
    if(m_busy) return false;
    QScopedValueRollback<bool> busy(m_busy,true);
    auto s=active(); if(!s) return true;
    if(s->status==Status::Running) {
        freeze();
        if(s->activeMs>=s->targetMs) { s->status=Status::Completed; s->endedAt=QDateTime::currentDateTimeUtc(); m_state.activeSessionId.clear(); }
        else { s->status=Status::Paused; s->pauseReason=reason; }
    }
    const bool ok=persist(); emit changed(); return ok;
}
bool SessionController::resumeSession() {
    if(m_busy) return false;
    QScopedValueRollback<bool> busy(m_busy,true);
    if(m_dirty) return reject("Simpan perubahan terlebih dahulu dengan Coba Lagi.");
    auto s=active();
    if(!s || s->status!=Status::Paused) return reject("Tidak ada sesi dijeda yang dapat dilanjutkan.");
    s->status=Status::Running; s->pauseReason.clear();
    if(!persist()) { s->status=Status::Paused; s->pauseReason="Lanjutkan belum tersimpan. Coba simpan lagi."; emit changed(); return false; }
    m_segmentBase=s->activeMs; m_segmentStart=m_now(); m_running=true; m_suspended=false;
    emit changed(); return true;
}
bool SessionController::cancelSession() {
    if(m_busy) return false;
    QScopedValueRollback<bool> busy(m_busy,true);
    auto s=active(); if(!s) return true; // A retry cannot add a second final result.
    freeze();
    s->status=s->activeMs>=s->targetMs?Status::Completed:Status::Cancelled;
    s->endedAt=QDateTime::currentDateTimeUtc(); s->pauseReason.clear(); m_state.activeSessionId.clear();
    const bool ok=persist(); emit changed(); return ok;
}
bool SessionController::retrySave() {
    if(m_busy) return false;
    QScopedValueRollback<bool> busy(m_busy,true);
    if(!m_dirty) return true;
    const bool ok=persist(); emit changed(); return ok;
}
bool SessionController::updatePreferences(const Preferences &p) {
    if(m_busy) return false;
    QScopedValueRollback<bool> busy(m_busy,true);
    if(p.lightingMode!="day" && p.lightingMode!="night") return reject("Pilihan pencahayaan tidak valid.");
    if(m_dirty) return reject("Simpan perubahan sebelum mengubah pengaturan.");
    // A preferences write must not accidentally persist old active time.
    if(m_running) { if(auto s=active()) s->activeMs=std::min(s->targetMs,m_segmentBase+elapsed()); }
    m_state.preferences=p;
    if(auto s=active();s && s->activeMs>=s->targetMs) {
        m_running=false; s->status=Status::Completed; s->endedAt=QDateTime::currentDateTimeUtc(); m_state.activeSessionId.clear();
    }
    const bool ok=persist();
    if(!ok && m_running) {
        freeze(); if(auto s=active()) { s->status=Status::Paused; s->pauseReason="Penyimpanan gagal. Simpan ulang sebelum lanjut."; }
    }
    emit changed(); return ok;
}
bool SessionController::prepareClose() {
    if(m_running) return pauseSession("Dijeda saat aplikasi ditutup.");
    return retrySave();
}
void SessionController::suspend() {
    m_suspended=true;
    if(m_running) pauseSession("Dijeda karena komputer sleep.");
}
void SessionController::resumed() {
    if(m_busy) return;
    QScopedValueRollback<bool> busy(m_busy,true);
    if(m_running) {
        // Missed suspend notification: discard uncheckpointed time, never count sleep.
        m_running=false;
        if(auto s=active()) { s->status=Status::Paused; s->pauseReason="Komputer kembali dari sleep. Dipulihkan dari checkpoint terakhir."; }
        persist();
    }
    m_suspended=false; emit changed();
}
void SessionController::evaluate() {
    if(m_busy || !m_running || m_suspended) return;
    QScopedValueRollback<bool> busy(m_busy,true);
    auto s=active(); if(!s) { m_running=false; return; }
    const qint64 now=m_now();
    if(m_segmentBase+elapsed()>=s->targetMs) {
        freeze(); s->status=Status::Completed; s->endedAt=QDateTime::currentDateTimeUtc(); s->pauseReason.clear();
        m_state.activeSessionId.clear(); persist();
    } else if(now-m_lastCheckpoint>=5000) {
        s->activeMs=std::min(s->targetMs,m_segmentBase+elapsed());
        if(!persist()) {
            freeze(); s->status=Status::Paused; s->pauseReason="Checkpoint gagal disimpan. Simpan ulang sebelum lanjut.";
        }
    }
    emit changed();
}
}
