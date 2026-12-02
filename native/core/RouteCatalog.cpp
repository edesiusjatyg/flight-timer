#include "RouteCatalog.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
namespace Flight {
bool RouteCatalog::load(QString &error) {
    QFile file(QStringLiteral(":/assets/routes.json"));
    if (!file.open(QIODevice::ReadOnly)) { error="Katalog lokal tidak dapat dibuka: "+file.errorString(); return false; }
    QJsonParseError parseError;
    const auto doc=QJsonDocument::fromJson(file.readAll(),&parseError);
    if (parseError.error!=QJsonParseError::NoError || !doc.isArray()) { error="Format katalog lokal tidak valid."; return false; }
    QVector<Route> routes; QSet<QString> ids;
    for (const auto &v:doc.array()) {
        Route r;
        if (!v.isObject() || !parseRoute(v.toObject(),r,error)) return false;
        if(ids.contains(r.id)) { error="ID rute duplikat di katalog."; return false; }
        ids.insert(r.id); if(r.enabled) routes.append(r);
    }
    if(routes.isEmpty()) { error="Katalog tidak memiliki rute aktif."; return false; }
    m_routes=routes; return true;
}
const Route *RouteCatalog::find(const QString &id) const {
    for (const auto &route:m_routes) if(route.id==id) return &route;
    return nullptr;
}
}
