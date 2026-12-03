#include "core/SessionController.h"
#include <QFile>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>
using namespace Flight;
class FailingStore : public LocalStore {
public:
    using LocalStore::LocalStore;
    bool fail=false;
    int writes=0;
    bool save(const AppState &s,QString &error) override {
        ++writes;
        if(fail) { error="Injected write failure"; return false; }
        return LocalStore::save(s,error);
    }
};
class StageFailingStore : public LocalStore {
public:
    using LocalStore::LocalStore;
    QString failName;
protected:
    bool writeFile(const QString &path,const QByteArray &bytes,QString &error) override {
        if(!failName.isEmpty() && QFileInfo(path).fileName()==failName) { error="Injected atomic replacement failure"; return false; }
        return LocalStore::writeFile(path,bytes,error);
    }
};
class CoreTests : public QObject {
    Q_OBJECT
    RouteCatalog catalog;
private slots:
    void initTestCase() { QString error; QVERIFY2(catalog.load(error),qPrintable(error)); }
    void catalogAndGeography() {
        QCOMPARE(catalog.routes().size(),6);
        const QVector<qint64> durations={5700,4500,6300,22800,24000,21600};
        for(qsizetype i=0;i<catalog.routes().size();++i) QCOMPARE(catalog.routes()[i].durationSeconds,durations[i]);
        const auto &r=catalog.routes()[0];
        QVERIFY(distanceKm(r)>600 && distanceKm(r)<750);
        QVERIFY((surfacePoint(0,0)-QVector3D(1,0,0)).length()<1e-5);
        QVERIFY((surfacePoint(90,0)-QVector3D(0,1,0)).length()<1e-5);
        QVERIFY((surfacePoint(0,90)-QVector3D(0,0,-1)).length()<1e-5);
        for(const auto &route:catalog.routes()) {
            QVERIFY((routePoint(route,0).normalized()-surfacePoint(route.origin.lat,route.origin.lon)).length()<1e-5);
            QVERIFY((routePoint(route,1).normalized()-surfacePoint(route.destination.lat,route.destination.lon)).length()<1e-5);
            for(double t:{0.,0.5,1.}) { QVERIFY(std::isfinite(routePoint(route,t).length())); QVERIFY(routeTangent(route,t).length()>0.99f); }
        }
        auto degenerate=r; degenerate.destination=degenerate.origin;
        QVERIFY(routeTangent(degenerate,0.5).length()>0.99f);
        degenerate.origin.lat=0; degenerate.origin.lon=0; degenerate.destination.lat=0; degenerate.destination.lon=180;
        QVERIFY(std::isfinite(routePoint(degenerate,0.5).length()));
        QVERIFY(routeTangent(degenerate,1).length()>0.99f);
        QCOMPARE(formatTime(400LL*60000),QString("06:40:00"));
        QCOMPARE(formatTime(1),QString("00:00:01"));
    }
    void pauseResumeAndCompletion() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({})); QVERIFY(c.startSession("CGK-SUB","Focus",true));
        const auto id=c.session()->id;
        QVERIFY(!c.startSession("DPS-SUB","duplicate",true)); QCOMPARE(c.state().sessions.size(),1);
        now=10000; c.evaluate(); QCOMPARE(c.session()->activeMs,10000);
        now=15000; QVERIFY(c.pauseSession()); QCOMPARE(c.session()->activeMs,15000);
        now=10000000; c.evaluate(); QCOMPARE(c.session()->activeMs,15000);
        QVERIFY(c.resumeSession()); now+=45000; c.evaluate();
        QCOMPARE(c.session()->status,Status::Completed); QCOMPARE(c.session()->activeMs,60000);
        QCOMPARE(c.session()->id,id); QVERIFY(c.state().activeSessionId.isEmpty());
        const auto writes=store.writes; now+=100000; c.evaluate(); QCOMPARE(store.writes,writes);
        QVERIFY(c.cancelSession()); QCOMPARE(c.session()->status,Status::Completed);
        QCOMPARE(c.stats().focusMs,0); QCOMPARE(c.stats().completed,0);
        auto loaded=store.load(); QVERIFY(loaded.ok); QCOMPARE(loaded.state.sessions.size(),1);
    }
    void longDurationAndPartialStats() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({})); QVERIFY(c.startSession("SIN-NGO","",false));
        QCOMPARE(c.session()->targetMs,24000000);
        now=23999999; c.evaluate(); QCOMPARE(c.session()->status,Status::Running);
        now=24000000; c.evaluate(); QCOMPARE(c.session()->status,Status::Completed);
        QCOMPARE(c.stats().focusMs,24000000); QCOMPARE(c.stats().completed,1); QCOMPARE(c.stats().cities,1);
        const auto completedDistance=c.stats().distanceKm;
        QVERIFY(c.startSession("CGK-SUB","",false)); now+=20000; QVERIFY(c.cancelSession());
        QCOMPARE(c.stats().focusMs,24020000); QCOMPARE(c.stats().completed,1);
        QCOMPARE(c.stats().distanceKm,completedDistance);
        QVERIFY(c.cancelSession()); QCOMPARE(c.stats().focusMs,24020000);
    }
    void realFlightDefaultAndCustomStartValidation() {
        QTemporaryDir dir; LocalStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({}));
        QVERIFY(c.startSession("CGK-SUB","Default duration",false));
        QCOMPARE(c.session()->targetMs,c.session()->route.durationSeconds*1000);
        QVERIFY(!c.session()->customDuration); QVERIFY(!c.session()->demo);
        const auto saved=store.load(); QVERIFY(saved.ok);
        QCOMPARE(toJson(saved.state)["schema_version"].toInt(),2);
        QCOMPARE(toJson(saved.state)["sessions"].toArray().first().toObject()["duration_mode"].toString(),QString("real_flight"));
        QVERIFY(c.cancelSession());

        QVERIFY(!c.startSession("CGK-SUB","Too short",false,59));
        QVERIFY(!c.startSession("CGK-SUB","Not whole minutes",false,61));
        QVERIFY(!c.startSession("CGK-SUB","Too long",false,86460));
        QVERIFY(!c.startSession("CGK-SUB","Negative",false,-60));
        QVERIFY(!c.startSession("CGK-SUB","Demo conflict",true,60));
        QCOMPARE(c.state().sessions.size(),1);
        QVERIFY(c.startSession("CGK-SUB","Minimum",false,60));
        QCOMPARE(c.session()->targetMs,60000); QVERIFY(c.session()->customDuration);
        QVERIFY(c.cancelSession());
        QVERIFY(c.startSession("CGK-SUB","Maximum",false,86400));
        QCOMPARE(c.session()->targetMs,86400000); QVERIFY(c.session()->customDuration);
        QVERIFY(c.cancelSession());
    }
    void customDurationPauseCompletionAndReload() {
        QTemporaryDir dir; LocalStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({}));
        QVERIFY(c.startSession("CGK-SUB","Custom focus",false,120));
        const Route originalRoute=c.session()->route;
        QCOMPARE(c.session()->targetMs,120000);
        QVERIFY(c.session()->customDuration); QVERIFY(!c.session()->demo);
        QCOMPARE(c.session()->route.durationSeconds,originalRoute.durationSeconds);
        QCOMPARE(c.session()->route.origin.iata,originalRoute.origin.iata);
        QCOMPARE(c.session()->route.destination.iata,originalRoute.destination.iata);

        now=30000; QVERIFY(c.pauseSession());
        auto persisted=store.load(); QVERIFY(persisted.ok);
        auto persistedJson=toJson(persisted.state)["sessions"].toArray().first().toObject();
        QCOMPARE(persistedJson["duration_mode"].toString(),QString("custom"));
        QCOMPARE(persisted.state.sessions.first().targetMs,120000);

        SessionController restored(store,catalog,nullptr,[&](){return now;});
        QVERIFY(restored.initialize(persisted.state));
        QVERIFY(restored.session()->customDuration);
        QCOMPARE(restored.session()->targetMs,120000);
        QCOMPARE(restored.session()->route.id,originalRoute.id);
        QCOMPARE(restored.session()->route.durationSeconds,originalRoute.durationSeconds);
        QCOMPARE(restored.session()->route.origin.iata,originalRoute.origin.iata);
        QCOMPARE(restored.session()->route.destination.iata,originalRoute.destination.iata);

        QVERIFY(restored.resumeSession()); now+=90000; restored.evaluate();
        QCOMPARE(restored.session()->status,Status::Completed);
        QCOMPARE(restored.session()->activeMs,120000);
        QCOMPARE(restored.stats().focusMs,120000);
        QCOMPARE(restored.stats().completed,1);
        QCOMPARE(restored.stats().cities,1);
        QVERIFY(std::abs(restored.stats().distanceKm-distanceKm(originalRoute))<0.001);
        persisted=store.load(); QVERIFY(persisted.ok);
        QVERIFY(persisted.state.sessions.first().customDuration);
        QCOMPARE(persisted.state.sessions.first().targetMs,120000);
        QCOMPARE(persisted.state.sessions.first().route.durationSeconds,originalRoute.durationSeconds);
    }
    void schemaOneMigrationAndSchemaTwoDurationValidation() {
        const auto route=catalog.routes().first();
        const auto started=QDateTime::currentDateTimeUtc();
        Session real; real.id="legacy-real"; real.route=route; real.targetMs=route.durationSeconds*1000;
        real.activeMs=real.targetMs; real.status=Status::Completed; real.startedAt=started; real.endedAt=started;
        Session demo=real; demo.id="legacy-demo"; demo.demo=true; demo.targetMs=60000; demo.activeMs=60000;
        AppState legacy; legacy.sessions.append(real); legacy.sessions.append(demo);
        auto legacyJson=toJson(legacy); legacyJson["schema_version"]=1;
        auto legacySessions=legacyJson["sessions"].toArray();
        for(int i=0;i<legacySessions.size();++i) {
            auto item=legacySessions[i].toObject(); item.remove("duration_mode"); legacySessions[i]=item;
        }
        legacyJson["sessions"]=legacySessions;
        AppState migrated; QString error; QVERIFY2(parseState(legacyJson,migrated,error),qPrintable(error));
        QCOMPARE(migrated.sessions.size(),2);
        QVERIFY(!migrated.sessions[0].customDuration); QVERIFY(!migrated.sessions[0].demo);
        QVERIFY(!migrated.sessions[1].customDuration); QVERIFY(migrated.sessions[1].demo);
        QCOMPARE(migrated.sessions[0].targetMs,route.durationSeconds*1000);
        QCOMPARE(migrated.sessions[1].targetMs,60000);

        QTemporaryDir migrationDir; QFile legacyFile(migrationDir.filePath("state.json"));
        QVERIFY(legacyFile.open(QIODevice::WriteOnly));
        legacyFile.write(QJsonDocument(legacyJson).toJson()); legacyFile.close();
        LocalStore migrationStore(migrationDir.path()); auto loadedLegacy=migrationStore.load();
        QVERIFY(loadedLegacy.ok); QCOMPARE(loadedLegacy.state.sessions.size(),2);
        ++loadedLegacy.state.revision; QVERIFY(migrationStore.save(loadedLegacy.state,error));
        QFile upgradedFile(migrationDir.filePath("state.json")); QVERIFY(upgradedFile.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(upgradedFile.readAll()).object()["schema_version"].toInt(),SchemaVersion);
        upgradedFile.close();
        QFile backupFile(migrationDir.filePath("state.backup.json")); QVERIFY(backupFile.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(backupFile.readAll()).object()["schema_version"].toInt(),1);

        Session custom; custom.id="custom-active"; custom.route=route; custom.targetMs=120000;
        custom.customDuration=true; custom.status=Status::Paused; custom.startedAt=started;
        AppState customState; customState.activeSessionId=custom.id; customState.sessions.append(custom);
        auto customJson=toJson(customState); AppState checked;
        QVERIFY2(parseState(customJson,checked,error),qPrintable(error));
        auto items=customJson["sessions"].toArray(); auto item=items.first().toObject();
        item["duration_mode"]="unrecognized"; items[0]=item; customJson["sessions"]=items;
        QVERIFY(!parseState(customJson,checked,error));

        for(const qint64 invalidTarget:{59000,61000,121000,86460000}) {
            customJson=toJson(customState); items=customJson["sessions"].toArray(); item=items.first().toObject();
            item["target_ms"]=double(invalidTarget); items[0]=item; customJson["sessions"]=items;
            QVERIFY(!parseState(customJson,checked,error));
        }
        customJson=toJson(customState); items=customJson["sessions"].toArray(); item=items.first().toObject();
        item["is_demo"]=true; item["target_ms"]=60000; items[0]=item; customJson["sessions"]=items;
        QVERIFY(!parseState(customJson,checked,error));
        customJson=toJson(customState); items=customJson["sessions"].toArray(); item=items.first().toObject();
        item.remove("duration_mode"); items[0]=item; customJson["sessions"]=items;
        QVERIFY(!parseState(customJson,checked,error));
    }
    void checkpointRecoveryAndClose() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({})); QVERIFY(c.startSession("CGK-SUB","",false));
        now=4999; c.evaluate(); QCOMPARE(store.load().state.sessions[0].activeMs,0);
        now=5000; c.evaluate(); QCOMPARE(store.load().state.sessions[0].activeMs,5000);
        now=9999; // Simulated crash: load only the last committed checkpoint.
        SessionController restored(store,catalog,nullptr,[&](){return now;});
        QVERIFY(restored.initialize(store.load().state));
        QCOMPARE(restored.session()->status,Status::Paused); QCOMPARE(restored.session()->activeMs,5000);
        now+=100000000; restored.evaluate(); QCOMPARE(restored.session()->activeMs,5000);
        QVERIFY(restored.resumeSession()); now+=1250; QVERIFY(restored.prepareClose());
        QCOMPARE(restored.session()->status,Status::Paused); QCOMPARE(store.load().state.sessions[0].activeMs,6250);
    }
    void suspendAndMissedNotification() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({})); QVERIFY(c.startSession("CGK-SUB","",true));
        now=5000; c.evaluate(); now=8000; c.suspend(); now=1000000; c.resumed(); c.evaluate();
        QCOMPARE(c.session()->status,Status::Paused); QCOMPARE(c.session()->activeMs,8000);
        QVERIFY(c.resumeSession()); now+=5000; c.evaluate(); now+=1000000; c.resumed(); c.evaluate();
        QCOMPARE(c.session()->status,Status::Paused); QCOMPARE(c.session()->activeMs,13000);
    }
    void failedCheckpointFreezesAndRetryIsStable() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;});
        QVERIFY(c.initialize({})); QVERIFY(c.startSession("CGK-SUB","",true));
        auto id=c.session()->id; store.fail=true; now=5000; c.evaluate();
        QCOMPARE(c.session()->status,Status::Paused); QCOMPARE(c.session()->activeMs,5000);
        QVERIFY(c.hasUnsavedChanges()); QVERIFY(!c.resumeSession()); QVERIFY(!c.prepareClose());
        now=500000; c.evaluate(); QCOMPARE(c.session()->activeMs,5000);
        store.fail=false; QVERIFY(c.retrySave()); QCOMPARE(c.session()->id,id);
        QVERIFY(c.resumeSession()); now+=55000; store.fail=true; c.evaluate();
        QCOMPARE(c.session()->status,Status::Completed); QVERIFY(c.hasUnsavedChanges());
        const auto writes=store.writes; now+=1000000; c.evaluate(); QCOMPARE(store.writes,writes);
        store.fail=false; QVERIFY(c.retrySave()); QCOMPARE(c.state().sessions.size(),1);
        QCOMPARE(store.load().state.sessions[0].activeMs,60000);
    }
    void failedStartAndResumeNeverCount() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;}); QVERIFY(c.initialize({}));
        store.fail=true; QVERIFY(!c.startSession("CGK-SUB","",true));
        QCOMPARE(c.session()->status,Status::Paused); now=30000; c.evaluate(); QCOMPARE(c.session()->activeMs,0);
        store.fail=false; QVERIFY(c.retrySave()); store.fail=true; QVERIFY(!c.resumeSession());
        QCOMPARE(c.session()->status,Status::Paused); now+=100000; c.evaluate(); QCOMPARE(c.session()->activeMs,0);
        store.fail=false; QVERIFY(c.retrySave()); QVERIFY(c.resumeSession()); now+=60000; c.evaluate();
        QCOMPARE(c.session()->status,Status::Completed);
    }
    void corruptionAndSchema() {
        QTemporaryDir dir; LocalStore store(dir.path()); QString error;
        AppState a; a.revision=1; QVERIFY(store.save(a,error));
        a.revision=2; a.preferences.autoRotate=false; QVERIFY(store.save(a,error));
        QFile file(dir.filePath("state.json")); QVERIFY(file.open(QIODevice::WriteOnly)); file.write("broken"); file.close();
        auto recovered=store.load(); QVERIFY(recovered.ok); QVERIFY(recovered.recoveredBackup); QCOMPARE(recovered.state.revision,1);
        a=recovered.state; a.revision=2; QVERIFY(store.save(a,error));
        QVERIFY(!QDir(dir.path()).entryList({"*.corrupt-*"},QDir::Files).isEmpty());
        QVERIFY(!store.save(a,error)); // reject stale / duplicate revision
        auto object=toJson(a); object["schema_version"]=SchemaVersion+1;
        QVERIFY(file.open(QIODevice::WriteOnly)); file.write(QJsonDocument(object).toJson()); file.close();
        auto future=store.load(); QVERIFY(!future.ok); QVERIFY(future.incompatible); QVERIFY(!future.needsReset);
        QVERIFY(!store.save(a,error));
        QVERIFY(file.open(QIODevice::WriteOnly)); file.write("broken"); file.close();
        QFile backup(dir.filePath("state.backup.json")); QVERIFY(backup.open(QIODevice::WriteOnly)); backup.write("broken"); backup.close();
        QVERIFY(store.load().needsReset); QVERIFY(store.archiveAndReset(error)); QVERIFY(store.load().ok);
        QCOMPARE(QDir(dir.path()).entryList({"*.preserved-*"},QDir::Files).size(),2);
    }
    void invalidStateRejected() {
        AppState state,parsed; QString error; auto json=toJson(state);
        json["active_session_id"]="missing"; QVERIFY(!parseState(json,parsed,error));
        json=toJson(state); json["revision"]=-1; QVERIFY(!parseState(json,parsed,error));
        json=toJson(state); json["preferences"]=QJsonObject{{"auto_rotate",true},{"lighting_mode","other"}};
        QVERIFY(!parseState(json,parsed,error));
        QTemporaryDir dir; LocalStore store(dir.path());
        QFile blocker(dir.filePath("not-a-directory")); QVERIFY(blocker.open(QIODevice::WriteOnly)); blocker.close();
        LocalStore blocked(blocker.fileName()); state.revision=1; QVERIFY(!blocked.save(state,error));
    }
    void preferencesUseSameClockAndFailuresFreeze() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;}); QVERIFY(c.initialize({}));
        QVERIFY(!c.startSession("missing-route","",false));
        QVERIFY(!c.startSession("CGK-SUB",QString(121,'x'),false));
        QVERIFY(c.startSession("CGK-SUB","",true));
        now=2000; QVERIFY(c.updatePreferences({false,"day"}));
        QCOMPARE(c.session()->activeMs,2000); QCOMPARE(store.load().state.sessions[0].activeMs,2000);
        now=5000; c.evaluate(); QCOMPARE(c.session()->activeMs,5000); // no double count
        QVERIFY(!c.updatePreferences({true,"invalid"}));
        store.fail=true; now=6000; QVERIFY(!c.updatePreferences({true,"night"}));
        QCOMPARE(c.session()->status,Status::Paused); QCOMPARE(c.session()->activeMs,6000);
        now=1000000; c.evaluate(); QCOMPARE(c.session()->activeMs,6000);
        store.fail=false; QVERIFY(c.retrySave()); QVERIFY(c.resumeSession()); now+=54000;
        QVERIFY(c.updatePreferences({false,"day"}));
        QCOMPARE(c.session()->status,Status::Completed); QCOMPARE(c.session()->activeMs,60000);
        QVERIFY(store.load().ok);
    }
    void failedCancelRetryAndInvalidTerminalSnapshot() {
        QTemporaryDir dir; FailingStore store(dir.path()); qint64 now=0;
        SessionController c(store,catalog,nullptr,[&](){return now;}); QVERIFY(c.initialize({}));
        QVERIFY(c.startSession("CGK-SUB","",false)); const auto id=c.session()->id;
        now=25000; store.fail=true; QVERIFY(!c.cancelSession());
        QCOMPARE(c.session()->status,Status::Cancelled); QCOMPARE(c.stats().focusMs,25000);
        QVERIFY(c.cancelSession()); QCOMPARE(c.state().sessions.size(),1);
        now+=100000; c.evaluate(); QCOMPARE(c.session()->activeMs,25000);
        store.fail=false; QVERIFY(c.retrySave()); QCOMPARE(c.session()->id,id);
        QCOMPARE(c.stats().focusMs,25000); QCOMPARE(store.load().state.sessions.size(),1);
        auto json=toJson(c.state()); auto sessions=json["sessions"].toArray(); auto s=sessions[0].toObject();
        s["accumulated_active_ms"]=s["target_ms"]; sessions[0]=s; json["sessions"]=sessions;
        AppState checked; QString error; QVERIFY(!parseState(json,checked,error));
    }
    void backupAndPrimaryReplacementFailuresKeepValidCopy() {
        QTemporaryDir dir; StageFailingStore store(dir.path()); QString error;
        AppState a; a.revision=1; QVERIFY(store.save(a,error));
        a.revision=2; QVERIFY(store.save(a,error));
        a.revision=3; a.preferences.autoRotate=false;
        store.failName="state.backup.json"; QVERIFY(!store.save(a,error));
        auto r=store.load(); QVERIFY(r.ok); QCOMPARE(r.state.revision,2);
        store.failName="state.json"; QVERIFY(!store.save(a,error));
        r=store.load(); QVERIFY(r.ok); QCOMPARE(r.state.revision,2);
        QFile main(dir.filePath("state.json")); QVERIFY(main.open(QIODevice::WriteOnly)); main.write("bad"); main.close();
        r=store.load(); QVERIFY(r.ok); QVERIFY(r.recoveredBackup); QCOMPARE(r.state.revision,2);
        store.failName.clear(); QVERIFY(store.save(a,error)); QCOMPARE(store.load().state.revision,3);
    }
};
QTEST_GUILESS_MAIN(CoreTests)
#include "CoreTests.moc"
