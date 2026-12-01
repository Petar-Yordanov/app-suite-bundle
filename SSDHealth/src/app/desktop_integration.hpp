#pragma once
#include "desktop_policy.hpp"
#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QTimer>

class Controller;
class DesktopIntegration final:public QObject {
    Q_OBJECT
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY preferencesChanged)
    Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY preferencesChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool notificationsAvailable READ notificationsAvailable NOTIFY capabilitiesChanged)
public:
    explicit DesktopIntegration(Controller& controller);
    void attachWindow(QQuickWindow* window);
    bool notificationsEnabled() const{return prefs_.desktopAlerts;}
    bool closeToTray() const{return prefs_.closeToTray;}
    bool trayAvailable() const{return caps_.tray;}
    bool notificationsAvailable() const{return caps_.tray&&caps_.messages;}
    void setNotificationsEnabled(bool value);
    void setCloseToTray(bool value);
    Q_INVOKABLE bool hideToTray();
    Q_INVOKABLE void quit();
signals:
    void preferencesChanged();
    void capabilitiesChanged();
private:
    void syncTray();
    void showWindow(bool alerts=false);
    void savePreferences();
    void notify(const QString& title,const QString& message,bool critical);
    Controller& controller_;
    QPointer<QQuickWindow> window_;
    QMenu menu_;
    QSystemTrayIcon tray_;
    QTimer timer_;
    ssd::DesktopPreferences prefs_;
    ssd::DesktopCapabilities caps_;
    ssd::NotificationThrottle throttle_;
    bool hiddenByTray_{false},quitting_{false};
};
