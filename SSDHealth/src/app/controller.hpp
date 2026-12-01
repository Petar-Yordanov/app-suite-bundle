#pragma once
#include "monitor.hpp"
#include "quiet_hours.hpp"
#include <QObject>
#include <QVariantList>
#include <QTimer>
#include <QThreadPool>
#include <memory>
#include <atomic>

class Controller final:public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList drives READ drives NOTIFY drivesChanged)
    Q_PROPERTY(QVariantList processes READ processes NOTIFY processesChanged)
    Q_PROPERTY(QVariantList groupIo READ groupIo NOTIFY groupIoChanged)
    Q_PROPERTY(QString groupIoStatus READ groupIoStatus NOTIFY groupIoChanged)
    Q_PROPERTY(bool groupIoEnabled READ groupIoEnabled WRITE setGroupIoEnabled NOTIFY groupIoEnabledChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QVariantList alerts READ alerts NOTIFY alertsChanged)
    Q_PROPERTY(QString diagnostics READ diagnostics NOTIFY diagnosticsChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(int unreadable READ unreadable NOTIFY processesChanged)
    Q_PROPERTY(int intervalMs READ intervalMs WRITE setIntervalMs NOTIFY intervalMsChanged)
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(int retentionDays READ retentionDays WRITE setRetentionDays NOTIFY retentionDaysChanged)
    Q_PROPERTY(bool quietEnabled READ quietEnabled WRITE setQuietEnabled NOTIFY quietHoursChanged)
    Q_PROPERTY(int quietStartHour READ quietStartHour WRITE setQuietStartHour NOTIFY quietHoursChanged)
    Q_PROPERTY(int quietEndHour READ quietEndHour WRITE setQuietEndHour NOTIFY quietHoursChanged)
    Q_PROPERTY(QString alertBanner READ alertBanner NOTIFY alertBannerChanged)
    Q_PROPERTY(int alertTempC READ alertTempC WRITE setAlertTempC NOTIFY alertSettingsChanged)
    Q_PROPERTY(int alertSparePercent READ alertSparePercent WRITE setAlertSparePercent NOTIFY alertSettingsChanged)
    Q_PROPERTY(int alertWriteMiB READ alertWriteMiB WRITE setAlertWriteMiB NOTIFY alertSettingsChanged)
public:
    explicit Controller(QObject* parent=nullptr);
    ~Controller() override;
    QVariantList drives() const {return drives_;}
    QVariantList processes() const {return processes_;}
    QVariantList groupIo() const {return groupIo_;}
    QString groupIoStatus() const {return groupIoStatus_;}
    bool groupIoEnabled() const {return groupIoEnabled_;}
    void setGroupIoEnabled(bool value);
    QVariantList history() const {return history_;}
    QVariantList alerts() const {return alerts_;}
    QString diagnostics() const {return diagnostics_;}
    QString error() const {return error_;}
    bool busy() const {return busy_.load();}
    bool paused() const {return paused_;}
    void setPaused(bool value);
    int unreadable() const{return unreadable_;}
    int intervalMs() const {return interval_;}
    void setIntervalMs(int value);
    bool darkTheme() const {return darkTheme_;}
    int retentionDays() const {return retentionDays_;}
    void setRetentionDays(int days);
    bool quietEnabled() const {return quietHours_.enabled;}
    void setQuietEnabled(bool enabled);
    int quietStartHour() const {return quietHours_.startMinute/60;}
    int quietEndHour() const {return quietHours_.endMinute/60;}
    void setQuietStartHour(int hour);
    void setQuietEndHour(int hour);
    QString alertBanner() const {return alertBanner_;}
    void setDarkTheme(bool value);
    int alertTempC() const {return alertSettings_.temperatureC;}
    int alertSparePercent() const {return alertSettings_.sparePercent;}
    int alertWriteMiB() const {return alertSettings_.writeRateMiB;}
    void setAlertTempC(int value);
    void setAlertSparePercent(int value);
    void setAlertWriteMiB(int value);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool exportJson(const QString& path);
    Q_INVOKABLE bool exportCsv(const QString& path);
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void dismissAlertBanner();
signals:
    void drivesChanged();void processesChanged();void historyChanged();void alertsChanged();
    void diagnosticsChanged();void errorChanged();void busyChanged();void intervalMsChanged();void alertSettingsChanged();void darkThemeChanged();void retentionDaysChanged();void quietHoursChanged();void alertBannerChanged();
    void pausedChanged();
    void groupIoChanged();void groupIoEnabledChanged();
    void newAlertPresentation(const QString& title,const QString& message,bool critical);
private:
    void sample(bool full);
    void onSnapshot(ssd::Snapshot data);
    std::shared_ptr<ssd::Monitor> monitor_;
    QTimer timer_;
    QThreadPool pool_;
    std::atomic_bool busy_{false};
    bool paused_{false},resetBeforeNextSample_{false};
    bool groupIoEnabled_{false};
    unsigned groupIoGeneration_{0};
    QVariantList groupIo_;
    QString groupIoStatus_{"Disabled"};
    QVariantList drives_,processes_,history_,alerts_;
    QString diagnostics_,error_;
    int unreadable_{0},interval_{4000};
    bool darkTheme_{true};
    int retentionDays_{7};
    ssd::QuietHours quietHours_;
    QString alertBanner_;
    ssd::AlertSettings alertSettings_;
    void applyAlertSettings();
    void saveQuietHours();
};
