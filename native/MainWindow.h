#pragma once

#include "core/Types.h"
#include <QMainWindow>
#include <optional>

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QSpinBox;
class QVBoxLayout;
class QWidget;
class FlightSceneWidget;

namespace Flight {
class RouteCatalog;
class SessionController;
}

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Flight::SessionController &controller,
                        const Flight::RouteCatalog &catalog,
                        QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    enum class Page { Home, Routes, BoardingPass, History, Settings, Credits };

    Flight::SessionController &m_controller;
    const Flight::RouteCatalog &m_catalog;
    FlightSceneWidget *m_scene = nullptr;
    QString m_sceneUnavailableReason;
    QStackedWidget *m_panelStack = nullptr;
    std::optional<Flight::Session> m_displayedSession;
    Page m_page = Page::Home;
    Page m_pageBeforeCredits = Page::Home;
    QString m_selectedRouteId;
    QString m_historyFingerprint;
    bool m_updatingRouteControls = false;
    bool m_showReadyAfterFinal = false;
    bool m_lastPersistenceSuccess = true;
    bool m_closeInProgress = false;
    bool m_closePrepared = false;

    QPushButton *m_homeNavButton = nullptr;
    QPushButton *m_historyNavButton = nullptr;
    QPushButton *m_settingsNavButton = nullptr;
    QPushButton *m_creditsNavButton = nullptr;
    QPushButton *m_creditsBackButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_demoStatus = nullptr;
    QPushButton *m_retrySaveButton = nullptr;

    QLabel *m_sceneErrorLabel = nullptr;
    QLabel *m_diagnosticsLabel = nullptr;
    QPushButton *m_sceneResetButton = nullptr;
    QPushButton *m_openDataFolderButton = nullptr;

    QLabel *m_homeTitle = nullptr;
    QLabel *m_homeDescription = nullptr;
    QLabel *m_homeRoute = nullptr;
    QLabel *m_homeDuration = nullptr;
    QLabel *m_homeActivity = nullptr;
    QLabel *m_homeTimer = nullptr;
    QLabel *m_homeTimerCaption = nullptr;
    QLabel *m_homeProgressText = nullptr;
    QLabel *m_homeEta = nullptr;
    QLabel *m_homePauseReason = nullptr;
    QProgressBar *m_homeProgress = nullptr;
    QPushButton *m_homeResumeButton = nullptr;
    QPushButton *m_homePauseButton = nullptr;
    QPushButton *m_homeCancelButton = nullptr;
    QPushButton *m_homeNextButton = nullptr;

    QComboBox *m_originCombo = nullptr;
    QWidget *m_destinationChoices = nullptr;
    QVBoxLayout *m_routeChoicesLayout = nullptr;
    QLabel *m_routePreview = nullptr;
    QComboBox *m_durationMode = nullptr;
    QWidget *m_customDurationRow = nullptr;
    QSpinBox *m_customMinutes = nullptr;
    QLineEdit *m_activityInput = nullptr;
    QLabel *m_activityCount = nullptr;
    QCheckBox *m_demoCheck = nullptr;
    QLabel *m_boardingSummary = nullptr;
    QLabel *m_boardingCities = nullptr;
    QLabel *m_boardingDistance = nullptr;
    QLabel *m_boardingActivityLabel = nullptr;
    QLabel *m_boardingDuration = nullptr;
    QPushButton *m_startButton = nullptr;

    QPushButton *m_normalHistoryButton = nullptr;
    QPushButton *m_demoHistoryButton = nullptr;
    QWidget *m_historyRows = nullptr;
    QWidget *m_sessionActions = nullptr;
    QWidget *m_routeActions = nullptr;
    QWidget *m_boardingActions = nullptr;
    QVBoxLayout *m_historyRowsLayout = nullptr;
    QLabel *m_statFocus = nullptr;
    QLabel *m_statCompleted = nullptr;
    QLabel *m_statCities = nullptr;
    QLabel *m_statDistance = nullptr;
    bool m_showDemoHistory = false;

    QCheckBox *m_autoRotateCheck = nullptr;
    QComboBox *m_lightingCombo = nullptr;
    QLabel *m_dataDirectoryLabel = nullptr;
    QLabel *m_creditsText = nullptr;

    void createUi();
    QWidget *createPage(const QString &title, const QString &subtitle,
                        QVBoxLayout **contentLayout = nullptr);
    void setPage(Page page);
    void updateNavigation();
    void refreshFromController();
    void refresh(const std::optional<Flight::Session> &snapshot);
    void refreshScene(const std::optional<Flight::Session> &snapshot);
    void refreshHome(const std::optional<Flight::Session> &snapshot);
    void refreshRoutePreview();
    void refreshBoardingPass();
    void refreshHistory();
    void updateHistoryRows();
    void syncSettings();
    void setStatus(const QString &message, bool success);
    void updateSaveControls();
    void populateRoutePicker();
    void populateDestinations(const QString &originIata);
    void syncRouteControls();
    const Flight::Route *selectedRoute() const;
    bool hasLiveSession(const std::optional<Flight::Session> &snapshot) const;
    void openRoutePicker();
    void startSelectedFlight();
    void togglePauseResume();
    void confirmCancelFlight();
    void updatePreferences();
    void loadCredits();
};
