// Pulse lengths of the WS2812 signal and the frame time that follows from them.
#pragma once
#include <stdint.h>

namespace blinky {

constexpr uint32_t TICK_HZ       = 40000000;   // one tick = 25 ns
constexpr int      TICKS_PER_US  = TICK_HZ / 1000000;
constexpr int      RESET_US      = 300;        // low pause that ends a frame

struct SignalTiming {   // in ticks
  int t0h, t0l;         // high and low part of a 0 bit
  int t1h, t1l;         // high and low part of a 1 bit
};

constexpr SignalTiming FAST_TIMING    = {12, 24, 24, 24};   // 300/600 ns, 600/600 ns: limits of the WS2812B-V5
constexpr SignalTiming CLASSIC_TIMING = {16, 34, 32, 18};   // 400/850 ns, 800/450 ns: old datasheet

// Time to send one frame when onesPercent of its bits are 1.
constexpr int transferUs(int ledCount, const SignalTiming& t, int onesPercent) {
  return (int64_t)ledCount * 24 *
         ((100 - onesPercent) * (t.t0h + t.t0l) + onesPercent * (t.t1h + t.t1l)) /
         (100 * TICKS_PER_US) + RESET_US;
}

// Time between two frames. Assumes 10 % one bits, which is typical for dimmed text.
// Brighter frames may take longer to send; Ws2812Rmt::show() then waits.
constexpr int frameMs(int ledCount, const SignalTiming& t, int maxFps) {
  int transfer = transferUs(ledCount, t, 10) / 1000 + 2;
  int wanted = 1000 / maxFps;
  return transfer > wanted ? transfer : wanted;
}

}  // namespace blinky
