// Run: c++ -std=c++17 -Wall -Wextra tests/test_sun_profile.cpp -o /tmp/sun_test && /tmp/sun_test
#include "../sun_profile.h"
#include <cstdio>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)
static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

int main() {
  const sun::Params p{600, 60, 60, 30, 1.0f, 0.8f, 0.3f, 0.2f, 0.4f, 120};

  // Dark at both ends of the day
  CHECK(near(sun::profile(0, p).white, 0) && near(sun::profile(0, p).blue, 0));
  CHECK(near(sun::profile(720, p).blue, 0) && near(sun::profile(1439, p).blue, 0));
  // Midday peaks
  const auto noon = sun::profile(300, p);
  CHECK(near(noon.white, 1.0f) && near(noon.grow, 0.8f) && near(noon.blue, 0.3f));
  // White rises before grow and sets after it
  CHECK(sun::profile(25, p).white > 0 && near(sun::profile(25, p).grow, 0));
  CHECK(sun::profile(575, p).white > 0 && near(sun::profile(575, p).grow, 0));
  // Only blue after sunset
  const auto evening = sun::profile(640, p);
  CHECK(near(evening.white, 0) && near(evening.grow, 0) && near(evening.blue, 0.4f));

  // Seasons: longest in late December, shortest in late June, equal = fixed
  CHECK(near(sun::seasonal_length(355, 600, 420), 600));
  CHECK(std::fabs(sun::seasonal_length(173, 600, 420) - 420) < 0.1f);
  CHECK(near(sun::seasonal_length(80, 500, 500), 500));
  CHECK(std::fabs(sun::seasonal_length(365, 600, 420) - sun::seasonal_length(1, 600, 420)) < 1);

  // In range and without jumps for all kinds of settings, second by second
  for (float len : {60.f, 240.f, 600.f, 1080.f})
    for (float r : {5.f, 60.f, 180.f})
      for (float delay : {0.f, 30.f, 120.f})
        for (float ev : {0.f, 60.f, 480.f}) {
          const sun::Params q{len, r, r, delay, 1, 1, 0.3f, 0.2f, ev > 0 ? 0.4f : 0.f, ev};
          auto a = sun::profile(0, q);
          for (int s = 1; s < 86400; s++) {
            const auto b = sun::profile(s / 60.0f, q);
            CHECK(b.white >= 0 && b.white <= 1 && b.grow >= 0 && b.grow <= 1 && b.blue >= 0 && b.blue <= 1);
            CHECK(std::fabs(b.white - a.white) < 0.02f && std::fabs(b.grow - a.grow) < 0.02f && std::fabs(b.blue - a.blue) < 0.02f);
            a = b;
          }
        }
  std::printf(failures ? "%d check(s) failed\n" : "All checks passed\n", failures);
  return failures ? 1 : 0;
}
