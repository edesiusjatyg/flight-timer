#include "Types.h"
#include <QJsonArray>
#include <QSet>
#include <algorithm>
#include <cmath>

namespace Flight {
namespace {
constexpr double Pi = 3.14159265358979323846;
constexpr qint64 MinCustomDurationSeconds = 60;
constexpr qint64 MaxCustomDurationSeconds = 24 * 60 * 60;
double radians(double degrees) { return degrees * Pi / 180.0; }
bool integer(const QJsonValue &v, qint64 &out, qint64 min, qint64 max) {
    if (!v.isDouble()) return false;
    const double d = v.toDouble();
    if (!std::isfinite(d) || d < double(min) || d > double(max) || std::floor(d) != d) return false;
    out = qint64(d); return true;
}
bool text(const QJsonObject &o, const char *key, QString &out, int max, bool empty = false) {
    if (!o.value(key).isString()) return false;
    out = o.value(key).toString();
    return out.size() <= max && (empty || !out.trimmed().isEmpty());
}
bool parseAirport(const QJsonObject &o, Airport &a) {
    if (!text(o,"id",a.id,32) || !text(o,"name",a.name,200) || !text(o,"iata",a.iata,3)
        || a.iata.size()!=3 || !text(o,"city",a.city,120) || !text(o,"country",a.country,120)
        || !text(o,"timezone",a.timezone,100) || !o["latitude"].isDouble() || !o["longitude"].isDouble()) return false;
    a.lat=o["latitude"].toDouble(); a.lon=o["longitude"].toDouble();
    return std::isfinite(a.lat) && std::isfinite(a.lon) && std::abs(a.lat)<=90 && std::abs(a.lon)<=180;
}
}
QString statusName(Status s) {
    switch(s) { case Status::Running: return "running"; case Status::Paused: return "paused";
        case Status::Completed: return "completed"; case Status::Cancelled: return "cancelled"; }
    return {};
}
QJsonObject toJson(const Airport &a) {
    return {{"id",a.id},{"name",a.name},{"iata",a.iata},{"city",a.city},{"country",a.country},
        {"timezone",a.timezone},{"latitude",a.lat},{"longitude",a.lon}};
}
QJsonObject toJson(const Route &r) {
    return {{"id",r.id},{"origin",toJson(r.origin)},{"destination",toJson(r.destination)},
        {"duration_seconds",r.durationSeconds},{"duration_basis",r.durationBasis},
        {"source_url",r.sourceUrl},{"verified_at",r.verifiedAt},{"enabled",r.enabled}};
}
bool parseRoute(const QJsonObject &o, Route &r, QString &error) {
    if (!text(o,"id",r.id,64) || !parseAirport(o["origin"].toObject(),r.origin)
        || !parseAirport(o["destination"].toObject(),r.destination)
        || !integer(o["duration_seconds"],r.durationSeconds,1,7*24*3600)
        || !text(o,"duration_basis",r.durationBasis,1000) || !text(o,"source_url",r.sourceUrl,2000)
        || !text(o,"verified_at",r.verifiedAt,40) || !o["enabled"].isBool()) {
        error=QStringLiteral("Katalog atau snapshot rute tidak valid."); return false;
    }
    r.enabled=o["enabled"].toBool(); return true;
}
QJsonObject toJson(const AppState &s) {
    QJsonArray sessions;
    for (const auto &v:s.sessions) sessions.append(QJsonObject{
        {"id",v.id},{"route_snapshot",toJson(v.route)},{"activity",v.activity},
        {"target_ms",v.targetMs},{"accumulated_active_ms",v.activeMs},{"state",statusName(v.status)},
        {"started_at",v.startedAt.toUTC().toString(Qt::ISODateWithMs)},
        {"ended_at",v.endedAt.isValid()?QJsonValue(v.endedAt.toUTC().toString(Qt::ISODateWithMs)):QJsonValue(QJsonValue::Null)},
        {"pause_reason",v.pauseReason},{"is_demo",v.demo},
        {"duration_mode",v.customDuration?QStringLiteral("custom"):QStringLiteral("real_flight")}});
    return {{"schema_version",SchemaVersion},{"revision",s.revision},{"active_session_id",s.activeSessionId},
        {"sessions",sessions},{"preferences",QJsonObject{{"auto_rotate",s.preferences.autoRotate},{"lighting_mode",s.preferences.lightingMode}}}};
}
bool parseState(const QJsonObject &o, AppState &result, QString &error) {
    qint64 schema;
    if (!integer(o["schema_version"],schema,1,1000000)) { error="Schema data tidak valid."; return false; }
    if (schema>SchemaVersion) { error="Data dibuat oleh versi aplikasi yang lebih baru. Gunakan versi terbaru."; return false; }
    if (schema!=1 && schema!=SchemaVersion) { error="Schema data tidak didukung."; return false; }
    AppState s;
    auto invalid=[&](){ error="Struktur data lokal tidak valid. File asli dipertahankan."; return false; };
    if (!integer(o["revision"],s.revision,0,9007199254740990LL) || !text(o,"active_session_id",s.activeSessionId,64,true)
        || !o["sessions"].isArray() || !o["preferences"].isObject()) return invalid();
    const auto p=o["preferences"].toObject();
    if (!p["auto_rotate"].isBool() || !p["lighting_mode"].isString()) return invalid();
    s.preferences={p["auto_rotate"].toBool(),p["lighting_mode"].toString()};
    if (s.preferences.lightingMode!="day" && s.preferences.lightingMode!="night") return invalid();
    QSet<QString> ids; QString active;
    for (const auto &value:o["sessions"].toArray()) {
        if (!value.isObject()) return invalid();
        const auto v=value.toObject(); Session f; QString name;
        if (!text(v,"id",f.id,64) || ids.contains(f.id) || !text(v,"activity",f.activity,120,true)
            || !parseRoute(v["route_snapshot"].toObject(),f.route,error)
            || !integer(v["target_ms"],f.targetMs,1,7LL*24*3600*1000)
            || !integer(v["accumulated_active_ms"],f.activeMs,0,f.targetMs)
            || !text(v,"state",name,20) || !text(v,"pause_reason",f.pauseReason,1000,true)
            || !v["is_demo"].isBool() || !v["started_at"].isString()) return invalid();
        ids.insert(f.id); f.demo=v["is_demo"].toBool();
        if (schema==1) {
            f.customDuration=false;
        } else {
            QString durationMode;
            if (!text(v,"duration_mode",durationMode,32)) return invalid();
            if (durationMode=="real_flight") f.customDuration=false;
            else if (durationMode=="custom") f.customDuration=true;
            else return invalid();
        }
        if (f.customDuration) {
            const qint64 durationSeconds=f.targetMs/1000;
            if (f.demo || f.targetMs%1000!=0 || durationSeconds<MinCustomDurationSeconds
                || durationSeconds>MaxCustomDurationSeconds || durationSeconds%60!=0) return invalid();
        } else if (f.targetMs != (f.demo?60000:f.route.durationSeconds*1000)) return invalid();
        f.startedAt=QDateTime::fromString(v["started_at"].toString(),Qt::ISODateWithMs);
        if (!f.startedAt.isValid()) return invalid();
        if (name=="running") f.status=Status::Running;
        else if(name=="paused") f.status=Status::Paused;
        else if(name=="completed") f.status=Status::Completed;
        else if(name=="cancelled") f.status=Status::Cancelled;
        else return invalid();
        const bool live=f.status==Status::Running || f.status==Status::Paused;
        if (live) { if (!active.isEmpty() || !v["ended_at"].isNull() || f.activeMs>=f.targetMs) return invalid(); active=f.id; }
        else {
            if (!v["ended_at"].isString()) return invalid();
            f.endedAt=QDateTime::fromString(v["ended_at"].toString(),Qt::ISODateWithMs);
            if (!f.endedAt.isValid() || (f.status==Status::Completed && f.activeMs!=f.targetMs)
                || (f.status==Status::Cancelled && f.activeMs>=f.targetMs)) return invalid();
        }
        s.sessions.append(f);
    }
    if (active!=s.activeSessionId) return invalid();
    result=s; return true;
}
double distanceKm(const Route &r) {
    const double h=std::pow(std::sin(radians(r.destination.lat-r.origin.lat)/2),2)
        +std::cos(radians(r.origin.lat))*std::cos(radians(r.destination.lat))*std::pow(std::sin(radians(r.destination.lon-r.origin.lon)/2),2);
    return 12742.0*std::asin(std::sqrt(std::clamp(h,0.0,1.0)));
}
// Right-handed axes: +Y north; lon 0 at +X; east goes toward -Z.
// Sphere UV u=(lon+180)/360; v=(lat+90)/180 for vertically mirrored QImage.
QVector3D surfacePoint(double lat,double lon) {
    const double p=radians(lat),t=radians(lon);
    return {float(std::cos(p)*std::cos(t)),float(std::sin(p)),float(-std::cos(p)*std::sin(t))};
}
QVector3D routePoint(const Route &r,double progress) {
    const double t=std::clamp(progress,0.0,1.0);
    auto a=surfacePoint(r.origin.lat,r.origin.lon),b=surfacePoint(r.destination.lat,r.destination.lon);
    const double dot=std::clamp(double(QVector3D::dotProduct(a,b)),-1.0,1.0), angle=std::acos(dot);
    QVector3D v;
    if (dot>0.999999) v=(a*float(1-t)+b*float(t)).normalized();
    else if (dot< -0.999999) {
        auto axis=QVector3D::crossProduct(a,std::abs(a.y())<0.9f?QVector3D(0,1,0):QVector3D(1,0,0)).normalized();
        v=a*float(std::cos(Pi*t))+axis*float(std::sin(Pi*t));
    } else v=(a*float(std::sin((1-t)*angle))+b*float(std::sin(t*angle)))/float(std::sin(angle));
    return v.normalized()*float(1.015+0.12*std::sin(Pi*t));
}
QVector3D routeTangent(const Route &r,double t) {
    auto tangent=routePoint(r,std::min(1.0,t+0.0005))-routePoint(r,std::max(0.0,t-0.0005));
    if(tangent.lengthSquared()<1e-12f) {
        const auto up=routePoint(r,t).normalized();
        tangent=QVector3D::crossProduct(std::abs(up.y())<0.9f?QVector3D(0,1,0):QVector3D(1,0,0),up);
    }
    return tangent.normalized();
}
Stats statistics(const AppState &state) {
    Stats s; QSet<QString> cities;
    for(const auto &v:state.sessions) {
        if(v.demo || (v.status!=Status::Completed && v.status!=Status::Cancelled)) continue;
        s.focusMs+=v.activeMs;
        if(v.status==Status::Completed) { ++s.completed; cities.insert(v.route.destination.city+"/"+v.route.destination.country); s.distanceKm+=distanceKm(v.route); }
    }
    s.cities=int(cities.size()); return s;
}
QString formatTime(qint64 ms) {
    const qint64 seconds=(std::max(qint64(0),ms)+999)/1000;
    return QString("%1:%2:%3").arg(seconds/3600,2,10,QChar('0')).arg(seconds/60%60,2,10,QChar('0')).arg(seconds%60,2,10,QChar('0'));
}
}
