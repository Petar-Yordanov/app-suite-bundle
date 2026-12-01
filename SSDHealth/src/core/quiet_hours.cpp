#include "quiet_hours.hpp"
namespace ssd {
bool isQuietNow(QuietHours schedule, int localMinute) noexcept {
    if (!schedule.enabled || localMinute < 0 || localMinute >= 1440 ||
        schedule.startMinute < 0 || schedule.startMinute >= 1440 ||
        schedule.endMinute < 0 || schedule.endMinute >= 1440 ||
        schedule.startMinute == schedule.endMinute) return false;
    if (schedule.startMinute < schedule.endMinute)
        return localMinute >= schedule.startMinute && localMinute < schedule.endMinute;
    return localMinute >= schedule.startMinute || localMinute < schedule.endMinute;
}
}
