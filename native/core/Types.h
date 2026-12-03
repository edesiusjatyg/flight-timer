#pragma once
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QVector>
#include <QVector3D>

namespace Flight {
constexpr int SchemaVersion = 2;
struct Airport {
    QString id, name, iata, city, country, timezone;
    double lat = 0, lon = 0;
};
struct Route {
    QString id;
    Airport origin, destination;
    qint64 durationSeconds = 0;
    QString durationBasis, sourceUrl, verifiedAt;
    bool enabled = true;
};
enum class Status { Running, Paused, Completed, Cancelled };
QString statusName(Status state);
struct Session {
    QString id;
    Route route;
    QString activity;
    qint64 targetMs = 0, activeMs = 0;
    Status status = Status::Paused;
    QDateTime startedAt, endedAt;
    QString pauseReason;
    bool demo = false;
    bool customDuration = false;
};
struct Preferences { bool autoRotate = true; QString lightingMode = QStringLiteral("night"); };
struct AppState {
    qint64 revision = 0;
    QString activeSessionId;
    QVector<Session> sessions;
    Preferences preferences;
};
struct Stats { qint64 focusMs = 0; int completed = 0, cities = 0; double distanceKm = 0; };
QJsonObject toJson(const Airport &airport);
QJsonObject toJson(const Route &route);
QJsonObject toJson(const AppState &state);
bool parseRoute(const QJsonObject &json, Route &route, QString &error);
bool parseState(const QJsonObject &json, AppState &state, QString &error);
double distanceKm(const Route &route);
QVector3D surfacePoint(double lat, double lon);
QVector3D routePoint(const Route &route, double progress);
QVector3D routeTangent(const Route &route, double progress);
Stats statistics(const AppState &state);
QString formatTime(qint64 milliseconds);
}
