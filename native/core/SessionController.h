#pragma once
#include "LocalStore.h"
#include "RouteCatalog.h"
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <functional>
#include <optional>
namespace Flight {
class SessionController : public QObject {
    Q_OBJECT
public:
    using Clock = std::function<qint64()>;
    SessionController(LocalStore &store, const RouteCatalog &catalog, QObject *parent=nullptr, Clock clock={});
    bool initialize(const AppState &state);
    const AppState &state() const { return m_state; }
    std::optional<Session> session() const;
    Stats stats() const { return statistics(m_state); }
    bool hasUnsavedChanges() const { return m_dirty; }
    QString dataDirectory() const { return m_store.directory(); }
    bool startSession(const QString &routeId, const QString &activity, bool demo,
                      qint64 customDurationSeconds=0);
    bool pauseSession(const QString &reason=QStringLiteral("Dijeda oleh Anda."));
    bool resumeSession();
    bool cancelSession();
    bool updatePreferences(const Preferences &preferences);
    bool retrySave();
    bool prepareClose();
    void suspend();
    void resumed();
    void evaluate();
signals:
    void changed();
    void persistenceStatus(const QString &message, bool success);
    void appError(const QString &message);
private:
    LocalStore &m_store;
    const RouteCatalog &m_catalog;
    AppState m_state;
    QElapsedTimer m_clock;
    Clock m_now;
    QTimer m_timer;
    QString m_displayId;
    qint64 m_segmentStart=0, m_segmentBase=0, m_lastCheckpoint=0;
    bool m_running=false, m_dirty=false, m_suspended=false, m_busy=false;
    Session *active();
    qint64 elapsed() const;
    void freeze();
    bool persist();
    bool reject(const QString &message);
};
}
