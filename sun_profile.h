// Sun simulation for the aquarium light.
// Pure math without ESPHome dependencies, so it can be tested on a computer
// (see tests/test_sun_profile.cpp).
#pragma once
#include <algorithm>
#include <cmath>

namespace sun {

struct Params {
  float day_length;      // minutes, start of sunrise -> end of sunset
  float sunrise;         // minutes
  float sunset;          // minutes
  float grow_delay;      // minutes grow rises after / sets before white
  float white_peak;      // midday peaks, 0..1
  float grow_peak;
  float blue_peak;
  float dawn_blue;       // blue that softens the sunrise, 0..1
  float evening_blue;    // blue mood light after sunset, 0..1
  float evening_length;  // minutes of blue after the end of sunset
};

struct Levels {
  float white, grow, blue;  // 0..1
};

// Smooth 0 -> 1 transition between a and b, with no sudden start or stop.
inline float ramp(float t, float a, float b) {
  if (b <= a) return t >= a ? 1.0f : 0.0f;
  const float x = std::min(1.0f, std::max(0.0f, (t - a) / (b - a)));
  return x * x * (3.0f - 2.0f * x);
}

// Day length for a day of the year (1..366). Deliberately the inverse of
// nature: longest at the winter solstice (day 355), shortest in late June.
inline float seasonal_length(int day_of_year, float winter, float summer) {
  const float phase = 2.0f * 3.14159265f * (day_of_year - 355) / 365.25f;
  return (winter + summer) / 2.0f + (winter - summer) / 2.0f * std::cos(phase);
}

// Group levels, t = minutes since the start of the day (0..1440).
inline Levels profile(float t, const Params &p) {
  const float end = p.day_length;
  // If the ramps do not fit into the day, shorten both proportionally.
  const float ramps = p.sunrise + p.sunset;
  const float scale = ramps > end ? end / ramps : 1.0f;
  const float up = p.sunrise * scale;
  const float down = p.sunset * scale;

  const float white = ramp(t, 0, up) * (1.0f - ramp(t, end - down, end));

  // Grow: the same shape, but later in the morning and earlier in the evening.
  const float delay = std::min(p.grow_delay, std::max(0.0f, (end - up - down) / 2.0f));
  const float grow = ramp(t, delay, delay + up) * (1.0f - ramp(t, end - delay - down, end - delay));

  // Dawn: blue comes up faster than white, then fades once the day is bright.
  const float dawn = ramp(t, 0, up / 3.0f) * (1.0f - ramp(t, up, up * 1.5f)) * p.dawn_blue;

  // Evening: blue comes up during sunset, stays on, then fades out at the end.
  const float blue_end = std::min(1440.0f, end + p.evening_length);
  const float fade = std::min(30.0f, (blue_end - end) / 2.0f);
  const float evening = p.evening_length <= 0.0f ? 0.0f
      : ramp(t, end - down, end) * (1.0f - ramp(t, blue_end - fade, blue_end)) * p.evening_blue;

  return {white * p.white_peak, grow * p.grow_peak,
          std::max(white * p.blue_peak, std::max(dawn, evening))};
}

}  // namespace sun
