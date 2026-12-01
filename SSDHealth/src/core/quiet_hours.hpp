#pragma once

namespace ssd {
// Local wall-clock minutes [0, 1439]. Quiet hours silence *presentation* of
// newly generated alerts; alert evaluation and durable recording continue.
// Equal boundaries are treated as disabled rather than an all-day mute.
struct QuietHours {
    bool enabled{false};
    int startMinute{22 * 60};
    int endMinute{8 * 60};
};

bool isQuietNow(QuietHours schedule, int localMinute) noexcept;
}
