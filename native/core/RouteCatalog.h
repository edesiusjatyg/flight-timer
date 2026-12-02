#pragma once
#include "Types.h"
namespace Flight {
class RouteCatalog {
public:
    bool load(QString &error);
    const QVector<Route> &routes() const { return m_routes; }
    const Route *find(const QString &id) const;
private:
    QVector<Route> m_routes;
};
}
