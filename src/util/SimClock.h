#pragma once

namespace solar {

/**
 * Single simulation clock driving all orbital and rotational animations.
 * Measures simulated time in Earth days.
 */
class SimClock {
public:
    explicit SimClock(double initialDaysPerSecond = 10.0)
        : m_daysPerSecond(initialDaysPerSecond) {}

    void update(double realDeltaSeconds);

    void pause() { m_paused = true; }
    void resume() { m_paused = false; }
    void togglePause() { m_paused = !m_paused; }

    void reverse() { m_direction = -m_direction; }
    void setReversed(bool reversed) { m_direction = reversed ? -1.0 : 1.0; }

    void speedUp(double factor = 2.0);
    void slowDown(double factor = 2.0);
    void setDaysPerSecond(double daysPerSecond);
    void reset();

    bool isPaused() const { return m_paused; }
    bool isReversed() const { return m_direction < 0.0; }
    double daysPerSecond() const { return m_daysPerSecond; }
    double elapsedDays() const { return m_elapsedDays; }

private:
    double m_elapsedDays = 0.0;
    double m_daysPerSecond = 10.0;
    double m_direction = 1.0;
    bool m_paused = false;
};

} // namespace solar
