#pragma once
#include "quiet_hours.hpp"
#include "types.hpp"
#include <optional>

namespace ssd {
struct DesktopPreferences { bool desktopAlerts{false}; bool closeToTray{false}; };
struct DesktopCapabilities { bool tray{false}; bool messages{false}; };
bool mayHideWindow(DesktopPreferences prefs, DesktopCapabilities caps) noexcept;
bool wantsTray(DesktopPreferences prefs, DesktopCapabilities caps) noexcept;
bool mayNotify(DesktopPreferences prefs, DesktopCapabilities caps) noexcept;

struct AlertPresentation { std::string title, message; bool critical{false}; };
// New alerts only, never historical records. Prefer a critical item when a
// sample contains multiple alerts; all underlying alerts remain in history.
std::optional<AlertPresentation> presentAlerts(const std::vector<Alert>& newlyRaised,
                                               QuietHours quiet, int localMinute);
class NotificationThrottle {
public:
    bool allow(std::chrono::steady_clock::time_point now) noexcept;
private:
    std::optional<std::chrono::steady_clock::time_point> last_;
};
}
