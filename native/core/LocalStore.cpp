#include "LocalStore.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>
namespace Flight {
namespace {
struct ReadResult { bool exists=false, valid=false, newer=false; AppState state; QString error; QByteArray bytes; };
ReadResult readState(const QString &path) {
    ReadResult r; QFile file(path); r.exists=file.exists();
    if(!r.exists) return r;
    if(!file.open(QIODevice::ReadOnly)) { r.error=file.errorString(); return r; }
    if(file.size()>64*1024*1024) { r.error="File data melebihi batas 64 MiB."; return r; }
    r.bytes=file.readAll();
    if(file.error()!=QFileDevice::NoError) { r.error=file.errorString(); return r; }
    QJsonParseError parse;
    const auto doc=QJsonDocument::fromJson(r.bytes,&parse);
    if(parse.error!=QJsonParseError::NoError || !doc.isObject()) { r.error="JSON data tidak valid."; return r; }
    const auto schema=doc.object().value("schema_version");
    r.newer=schema.isDouble() && schema.toDouble()>SchemaVersion;
    r.valid=parseState(doc.object(),r.state,r.error); return r;
}
bool writeAtomic(const QString &path,const QByteArray &bytes,QString &error) {
    QSaveFile file(path); file.setDirectWriteFallback(false);
    if(!file.open(QIODevice::WriteOnly)) { error=file.errorString(); return false; }
    if(file.write(bytes)!=bytes.size()) { error=file.errorString(); file.cancelWriting(); return false; }
    if(!file.commit()) { error=file.errorString(); return false; }
    return true;
}
}
LocalStore::LocalStore(QString directory):m_directory(QDir(directory).absolutePath()) {}
bool LocalStore::writeFile(const QString &path,const QByteArray &bytes,QString &error) {
    return writeAtomic(path,bytes,error);
}
LoadResult LocalStore::load() {
    LoadResult r;
    if(!QDir().mkpath(m_directory)) { r.message="Folder data tidak dapat dibuat: "+m_directory; return r; }
    const auto primary=readState(m_directory+"/state.json");
    if(primary.newer) { r.incompatible=true; r.message=primary.error; return r; }
    if(primary.valid) { r.ok=true; r.state=primary.state; return r; }
    const auto backup=readState(m_directory+"/state.backup.json");
    if(backup.newer) { r.incompatible=true; r.message=backup.error; return r; }
    if(backup.valid) {
        r.ok=true; r.recoveredBackup=true; r.state=backup.state;
        r.message="Data utama tidak tersedia atau rusak. Snapshot backup dipulihkan; waktu setelah backup mungkin belum tersimpan.";
        return r;
    }
    if(!primary.exists && !backup.exists) { r.ok=true; return r; }
    r.needsReset=true;
    r.message="Data utama dan backup tidak dapat dibaca. File tetap dipertahankan.\nUtama: "+primary.error+"\nBackup: "+backup.error;
    return r;
}
bool LocalStore::save(const AppState &state,QString &error) {
    AppState checked;
    const auto object=toJson(state);
    if(!parseState(object,checked,error)) return false;
    if(!QDir().mkpath(m_directory)) { error="Folder data tidak dapat ditulis."; return false; }
    const QString path=m_directory+"/state.json";
    const auto previous=readState(path);
    if(previous.newer) { error=previous.error; return false; }
    if(previous.valid && previous.state.revision>=state.revision) { error="Revision penyimpanan sudah berubah. Jangan jalankan dua penulis untuk profil yang sama."; return false; }
    if(previous.valid) {
        if(!writeFile(m_directory+"/state.backup.json",previous.bytes,error)) { error="Backup gagal: "+error; return false; }
    } else if(previous.exists) {
        // Preserve the bad primary before replacing it; never promote it to backup.
        const QString preserved=path+".corrupt-"+QUuid::createUuid().toString(QUuid::WithoutBraces);
        if(!QFile::copy(path,preserved)) { error="File rusak tidak dapat diamankan. Penyimpanan dibatalkan."; return false; }
    }
    return writeFile(path,QJsonDocument(object).toJson(QJsonDocument::Indented),error);
}
bool LocalStore::archiveAndReset(QString &error) {
    const QString tag=".preserved-"+QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QStringList names={"state.json","state.backup.json"};
    for(const auto &name:names) {
        const auto file=m_directory+"/"+name;
        if(QFile::exists(file) && !QFile::copy(file,file+tag)) { error="File lama tidak dapat diamankan; reset dibatalkan."; return false; }
    }
    for(const auto &name:names) {
        const auto file=m_directory+"/"+name;
        if(QFile::exists(file) && !QFile::remove(file)) { error="File lama sudah diamankan, tetapi reset tidak dapat dilanjutkan."; return false; }
    }
    AppState initial; initial.revision=1; return save(initial,error);
}
}
