#include "util/SimClock.h"
#include <algorithm>

namespace solar {

void SimClock::update(double realDeltaSeconds) {
    // Ignore paused state and negative/zero frame deltas to keep time monotonic per direction.
    if (m_paused || realDeltaSeconds <= 0.0) {
        return;
    }
    m_elapsedDays += realDeltaSeconds * m_daysPerSecond * m_direction;
}

void SimClock::speedUp(double factor) {
    if (factor > 0.0) {
        m_daysPerSecond = std::min(m_daysPerSecond * factor, 10000.0);
    }
}

void SimClock::slowDown(double factor) {
    if (factor > 0.0) {
        m_daysPerSecond = std::max(m_daysPerSecond / factor, 0.05);
    }
}

void SimClock::setDaysPerSecond(double daysPerSecond) {
    m_daysPerSecond = std::clamp(daysPerSecond, 0.05, 10000.0);
}

void SimClock::reset() {
    m_elapsedDays = 0.0;
    m_direction = 1.0;
    m_paused = false;
}

} // namespace solar
