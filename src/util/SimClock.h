#pragma once

namespace solar {

/**
 * Single simulation clock driving all orbital, spin, cloud, and asteroid animations.
 * Measures simulated time in Earth days.
 */
class SimClock {
public:
    /**
     * Constructs the clock with an initial playback rate in Earth days per real second.
     */
    explicit SimClock(double initialDaysPerSecond = 10.0)
        : m_daysPerSecond(initialDaysPerSecond) {}

    /**
     * Advances simulated time by realDeltaSeconds * daysPerSecond * direction when unpaused.
     */
    void update(double realDeltaSeconds);

    /** Pauses simulation time progression without resetting elapsedDays(). */
    void pause() { m_paused = true; }
    /** Resumes simulation time progression. */
    void resume() { m_paused = false; }
    /** Toggles between paused and running states. */
    void togglePause() { m_paused = !m_paused; }

    /** Flips time direction between forward (+1) and reverse (-1). */
    void reverse() { m_direction = -m_direction; }
    /** Explicitly sets forward (false) or reverse (true) time direction. */
    void setReversed(bool reversed) { m_direction = reversed ? -1.0 : 1.0; }

    /** Multiplies playback speed by factor, clamped at 10,000 days/sec. */
    void speedUp(double factor = 2.0);
    /** Divides playback speed by factor, clamped at 0.05 days/sec. */
    void slowDown(double factor = 2.0);
    /** Sets playback rate in Earth days/sec, clamped to [0.05, 10000.0]. */
    void setDaysPerSecond(double daysPerSecond);
    /** Resets elapsed days to 0, restores forward direction, and unpauses. */
    void reset();

    /** Returns true if simulation time is currently paused. */
    bool isPaused() const { return m_paused; }
    /** Returns true if simulation time is running backward. */
    bool isReversed() const { return m_direction < 0.0; }
    /** Returns the current playback speed magnitude in Earth days per second. */
    double daysPerSecond() const { return m_daysPerSecond; }
    /** Returns total accumulated simulation time in Earth days. */
    double elapsedDays() const { return m_elapsedDays; }

private:
    double m_elapsedDays = 0.0;
    double m_daysPerSecond = 10.0;
    double m_direction = 1.0;
    bool m_paused = false;
};

} // namespace solar
