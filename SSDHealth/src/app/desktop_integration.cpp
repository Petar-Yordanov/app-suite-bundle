#include "desktop_integration.hpp"
#include "controller.hpp"
#include <QApplication>
#include <QAction>
#include <QPainter>
#include <QIcon>
#include <QPixmap>
#include <QSettings>

namespace {
QIcon driveIcon(){
    QPixmap pixmap(64,64);pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);painter.setBrush(QColor("#286ecb"));painter.drawRoundedRect(3,10,58,44,10,10);
    painter.setBrush(Qt::white);painter.drawRoundedRect(12,39,40,4,2,2);painter.drawEllipse(43,20,9,9);
    painter.end();return QIcon(pixmap);
}
}
DesktopIntegration::DesktopIntegration(Controller& controller):controller_(controller){
    QSettings settings("SSDHealth","SSDHealth");
    prefs_.desktopAlerts=settings.value("desktopAlerts",false).toBool();
    prefs_.closeToTray=settings.value("closeToTray",false).toBool();
    tray_.setIcon(driveIcon());tray_.setToolTip("SSDHealth — local storage monitor");
    auto* open=menu_.addAction("Open SSDHealth");connect(open,&QAction::triggered,this,[this]{showWindow();});
    auto* alerts=menu_.addAction("View alerts");connect(alerts,&QAction::triggered,this,[this]{showWindow(true);});
    auto* pause=menu_.addAction("Pause monitoring");
    pause->setText(controller_.paused()?"Resume monitoring":"Pause monitoring");
    connect(pause,&QAction::triggered,this,[this]{controller_.setPaused(!controller_.paused());});
    connect(&controller_,&Controller::pausedChanged,this,[this,pause]{
        pause->setText(controller_.paused()?"Resume monitoring":"Pause monitoring");
        tray_.setToolTip(controller_.paused()?"SSDHealth — paused":"SSDHealth — monitoring");
    });
    menu_.addSeparator();auto* exit=menu_.addAction("Quit SSDHealth");connect(exit,&QAction::triggered,this,&DesktopIntegration::quit);
    tray_.setContextMenu(&menu_);
    connect(&tray_,&QSystemTrayIcon::activated,this,[this](auto reason){
        if(reason==QSystemTrayIcon::Trigger||reason==QSystemTrayIcon::DoubleClick)showWindow();
    });
    connect(&tray_,&QSystemTrayIcon::messageClicked,this,[this]{showWindow(true);});
    connect(&controller_,&Controller::newAlertPresentation,this,&DesktopIntegration::notify);
    connect(&timer_,&QTimer::timeout,this,&DesktopIntegration::syncTray);
    timer_.start(2000);syncTray();
}
void DesktopIntegration::attachWindow(QQuickWindow* window){window_=window;syncTray();}
void DesktopIntegration::savePreferences(){
    QSettings settings("SSDHealth","SSDHealth");settings.setValue("desktopAlerts",prefs_.desktopAlerts);
    settings.setValue("closeToTray",prefs_.closeToTray);emit preferencesChanged();syncTray();
}
void DesktopIntegration::setNotificationsEnabled(bool value){if(prefs_.desktopAlerts==value)return;prefs_.desktopAlerts=value;savePreferences();}
void DesktopIntegration::setCloseToTray(bool value){if(prefs_.closeToTray==value)return;prefs_.closeToTray=value;savePreferences();}
void DesktopIntegration::syncTray(){
    const ssd::DesktopCapabilities next{QSystemTrayIcon::isSystemTrayAvailable(),QSystemTrayIcon::supportsMessages()};
    if(next.tray!=caps_.tray||next.messages!=caps_.messages){caps_=next;emit capabilitiesChanged();}
    tray_.setVisible(!quitting_&&ssd::wantsTray(prefs_,caps_));
    // A disappearing tray must not strand an invisible running process.
    if(hiddenByTray_&&!ssd::mayHideWindow(prefs_,caps_)&&!quitting_)showWindow();
}
bool DesktopIntegration::hideToTray(){
    if(quitting_||!window_)return false;
    syncTray();if(!ssd::mayHideWindow(prefs_,caps_))return false;
    hiddenByTray_=true;window_->hide();return true;
}
void DesktopIntegration::showWindow(bool alerts){
    if(!window_||quitting_)return;
    hiddenByTray_=false;window_->showNormal();window_->raise();window_->requestActivate();
    if(alerts)window_->setProperty("currentPage",4);
}
void DesktopIntegration::notify(const QString& title,const QString& message,bool critical){
    syncTray();if(!ssd::mayNotify(prefs_,caps_)||quitting_||!throttle_.allow(std::chrono::steady_clock::now()))return;
    // The desktop may suppress delivery due to OS notification settings.
    tray_.showMessage(title,message,critical?QSystemTrayIcon::Critical:QSystemTrayIcon::Warning,10000);
}
void DesktopIntegration::quit(){quitting_=true;tray_.hide();QCoreApplication::quit();}
