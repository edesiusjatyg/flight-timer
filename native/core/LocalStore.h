#pragma once
#include "Types.h"
namespace Flight {
struct LoadResult {
    bool ok = false, recoveredBackup = false, needsReset = false, incompatible = false;
    AppState state;
    QString message;
};
class LocalStore {
public:
    explicit LocalStore(QString directory);
    virtual ~LocalStore() = default;
    LoadResult load();
    virtual bool save(const AppState &state, QString &error);
    bool archiveAndReset(QString &error);
    QString directory() const { return m_directory; }
protected:
    // A narrow I/O boundary lets tests fail backup and primary commits separately.
    virtual bool writeFile(const QString &path, const QByteArray &bytes, QString &error);
private:
    QString m_directory;
};
}
