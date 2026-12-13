#include "Animations/Matrix.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

#include "graphics.h"

namespace animations {

void Matrix::animate(double time) {
  double delta_time = time - last_time;
  if (last_time == 0.0)
    delta_time = 1.0 / 60.0;
  delta_time = std::clamp(delta_time, 0.0, 0.25);
  last_time = time;

  // int center_x = offscreen_canvas->width() / 2;
  // int center_y = offscreen_canvas->height() / 2;

  offscreen_canvas->Clear();

  uint8_t g = 255;

  int trail_length = 60;

  for (int i = 0; i < offscreen_canvas->width(); ++i) {
    if (positions[i] > offscreen_canvas->height() + trail_length + 5 &&
        (rand() % 250 < 1.0f * delta_time * 250.0f)) {
      positions[i] =
          -static_cast<float>(rand() % (offscreen_canvas->height() * 2) + 1);
    } else {
      positions[i] += speeds[i] * delta_time * 60.0f;
    }
  }

  // Display the columns
  for (int x = 0; x < offscreen_canvas->width(); ++x) {
    float position = positions[x];
    int lower = static_cast<int>(std::floor(position));
    int upper = static_cast<int>(std::ceil(position));
    float fraction = position - lower;

    for (int y = lower - trail_length; y <= lower; ++y) {
      if (y < 0)
        continue;

      int brightness =
          255 - static_cast<int>((position - y) * (255.0f / trail_length));
      brightness = std::clamp(brightness, 0, 255);
      int whiteness =
          std::clamp(static_cast<int>(255 - (position - y) * 20), 0, 255);

      int red_green = static_cast<int>(whiteness * brightness / 255.0f);
      int green = static_cast<int>(g * brightness / 255.0f);
      offscreen_canvas->SetPixel(x, y, red_green, green, red_green);
    }

    if (lower != upper && upper >= 0) {
      int brightness =
          255 - static_cast<int>((upper - position) * (255.0f / trail_length));
      brightness = std::clamp(brightness, 0, 255);
      int whiteness =
          std::clamp(static_cast<int>(255 - (upper - position) * 20), 0, 255);
      int red_green =
          static_cast<int>(whiteness * brightness / 255.0f * fraction);
      int green = static_cast<int>(g * brightness / 255.0f * fraction);
      offscreen_canvas->SetPixel(x, upper, red_green, green, red_green);
    }
  }

  offscreen_canvas = matrix->SwapOnVSync(offscreen_canvas);
}

} // namespace animations