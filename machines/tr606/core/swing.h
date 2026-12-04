#pragma once

#include <algorithm>
#include <cmath>

namespace tr606 {

// SWING: the 606 has none; this is a clock mod. It bends the clock the CPU counts (TP-3, 24 a
// quarter note) so that in each eighth note the first six clocks (the first 16th at SCALE 1) last
// longer and the next six shorter, as a shuffle bends a drum machine's clock. The
// eighth note keeps its length, so the tempo doesn't move; the firmware still counts its six clocks
// a step and plays as it always does. 50 % is the stock 606 (no swing); 75 % makes the first 16th
// three times the second. The grid is the 16th note: at SCALE 2 (32nds) pairs of steps swing
// together, and at SCALE 3 and 4 (triplets) the triplets bend with it.
//
// On the internal clock the tempo oscillator itself runs slower and faster (so the open hat's
// shut-off, which counts its pulses, bends with it, as it would on a modded unit), and the eighth
// notes are counted from the first step of a run (its first trigger pulse); synced to a host, the
// host's eighth notes are the grid.

constexpr double kSwingMinPercent = 50, kSwingMaxPercent = 75;

// The stretch s of the first 16th: it lasts (1 + s) of a straight 16th, the second (1 - s).
inline double swingAmount(double percent)
{
	return std::clamp((percent - kSwingMinPercent) / (kSwingMaxPercent - kSwingMinPercent) * 0.5, 0.0, 0.5);
}

// A position in quarter notes (the host's) to the swung position the clock follows.
inline double swungQuarters(double quarters, double s)
{
	if (s <= 0)
		return quarters;
	const double e = quarters * 2, n = std::floor(e), f = e - n, mid = (1 + s) / 2;
	const double g = f < mid ? f / (1 + s) : 0.5 + (f - mid) / (1 - s);
	return (n + g) / 2;
}

// The internal clock's swing: counts TP-3's clocks and gives the tempo oscillator's speed.
class SwingClock {
public:
	// RUN went on: count from its first step.
	void start()
	{
		m_count = 0;
		m_origin = 0;
		m_align = true;
	}
	// TAP's STEP RESET: the pattern starts again from step 1 at its next step.
	void realign() { m_align = true; }
	void clockEdge() { ++m_count; } // TP-3 rose
	void stepPulse()                // the CPU fired a step's trigger
	{
		if (m_align) {
			m_origin = m_count;
			m_align = false;
		}
	}
	// The tempo oscillator's speed (1 = as the TEMPO knob sets it) for swing s.
	double speed(double s) const
	{
		if (s <= 0)
			return 1;
		const long k = ((m_count - m_origin) % 12 + 12) % 12;
		return k < 6 ? 1 / (1 + s) : 1 / (1 - s);
	}
	long clocks() const { return m_count; }

private:
	long m_count = 0, m_origin = 0;
	bool m_align = true;
};

} // namespace tr606
