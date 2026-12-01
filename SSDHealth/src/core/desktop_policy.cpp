#include "desktop_policy.hpp"
#include <algorithm>

namespace ssd {
bool mayHideWindow(DesktopPreferences p, DesktopCapabilities c) noexcept {return p.closeToTray&&c.tray;}
bool wantsTray(DesktopPreferences p, DesktopCapabilities c) noexcept {return c.tray&&(p.closeToTray||(p.desktopAlerts&&c.messages));}
bool mayNotify(DesktopPreferences p, DesktopCapabilities c) noexcept {return p.desktopAlerts&&c.tray&&c.messages;}
std::optional<AlertPresentation> presentAlerts(const std::vector<Alert>& alerts, QuietHours quiet,int minute){
    if(alerts.empty()||isQuietNow(quiet,minute))return {};
    auto it=std::find_if(alerts.rbegin(),alerts.rend(),[](const auto& a){return a.severity=="critical";});
    const auto& primary=it!=alerts.rend()?*it:alerts.back();
    AlertPresentation result{primary.title,primary.device+": "+primary.detail,primary.severity=="critical"};
    if(alerts.size()>1)result.message+=" ("+std::to_string(alerts.size()-1)+" more in Alerts)";
    return result;
}
bool NotificationThrottle::allow(std::chrono::steady_clock::time_point now) noexcept {
    if(last_&&now-*last_<std::chrono::seconds(60))return false;
    last_=now;return true;
}
}
