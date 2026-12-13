#include "Animations/Splash.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sys/types.h>
#include <unistd.h>
#include <utility>

#include "Utils.h"

namespace animations {
namespace {

constexpr float kDropletOffset = 22.5f;
constexpr float kVisibilityMargin = 1.0f;
constexpr float kSpawnDistance = 50.0f;

float distanceToScreen(float x, float y, int width, int height) {
  const float screenX = std::clamp(x, 0.0f, static_cast<float>(width - 1));
  const float screenY = std::clamp(y, 0.0f, static_cast<float>(height - 1));
  return std::hypot(x - screenX, y - screenY);
}

float farthestScreenCornerDistance(float x, float y, int width, int height) {
  const float farthestX =
      std::max(std::abs(x), std::abs(x - static_cast<float>(width - 1)));
  const float farthestY =
      std::max(std::abs(y), std::abs(y - static_cast<float>(height - 1)));
  return std::hypot(farthestX, farthestY);
}

} // namespace

void Splash::animate(double time) {
  auto delta_time = time - last_time;
  last_time = time;
  if (delta_time > 0.5) {
    return;
  }

  // At random times, spawn a new droplet
  if (droplets.size() < 4 || ((rand() % 10000) / 8000.0f < 0.5f * delta_time &&
                              droplets.size() < 6)) { // % chance each frame
    Drop droplet;
    droplet.x = rand() % matrix->width() + 0.5f;
    droplet.y = rand() % matrix->height() + 0.5f;
    bool shift = false;
    if (droplet.x < matrix->width() * 0.25f) {
      droplet.x += matrix->width() + kSpawnDistance;
      shift = true;
    } else if (droplet.x > matrix->width() * 0.75f) {
      droplet.x -= matrix->width() + kSpawnDistance;
      shift = true;
    }
    if (!shift) {
      if (droplet.y > matrix->height() / 2.0f) {
        droplet.y += matrix->height() + kSpawnDistance;
      } else {
        droplet.y -= matrix->height() + kSpawnDistance;
      }
    }
    const float screenX = droplet.x - 2.0f;
    const float distanceToScreenEdge =
        distanceToScreen(screenX, droplet.y, width, height);
    droplet.radius = std::max(0.5f, distanceToScreenEdge - kDropletOffset -
                                        kVisibilityMargin);
    droplet.timeOffset = rand() % 100;
    // utils::hsvToRgb(rand() % 256, 1.0f, 1.0f, droplet.color[0],
    //                 droplet.color[1], droplet.color[2]);
    droplet.color[0] = 0;
    droplet.color[1] = 255;
    droplet.color[2] = 0;
    droplets.push_back(droplet);
  }
  // Update droplets
  for (auto it = droplets.begin(); it != droplets.end();) {
    Drop &droplet = *it;
    droplet.radius += 0.9872568f * 30.0f * delta_time; // Expand radius
    const float screenX = droplet.x - 2.0f;
    const float lastVisibleRadius =
        farthestScreenCornerDistance(screenX, droplet.y, width, height) +
        kDropletOffset + kVisibilityMargin;
    if (droplet.radius > lastVisibleRadius) {
      it = droplets.erase(it); // Remove droplet if too big
    } else {
      ++it;
    }
  }

  // Clear canvas
  // offscreen_canvas->Clear();

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width + 4; ++x) {
      const size_t index = static_cast<size_t>(y) * (width + 4) + x;
      // const size_t index = (static_cast<size_t>(y) * width + x) * 3;
      for (uint8_t c = 0; c < 3; ++c) {
        grid[index + c] -= fmax(0, grid[index + c] * (0.25f * delta_time));
      }
    }
  }

  // Draw droplets
  for (const auto &droplet : droplets) {
    // int radius = static_cast<int>(droplet.radius);
    //
    // int brightness =
    // //     std::clamp(255 - static_cast<int>(droplet.radius * 1.3), 0, 255);

    // // Draw the circle outline (only 1 pixel wide)
    // for (int y = -radius; y <= radius; ++y) {
    //   for (int x = -radius; x <= radius; ++x) {
    //     // If inside the circle outline
    //     if (x * x + y * y <= radius * radius) {
    //       offscreen_canvas->SetPixel(droplet.x + x, droplet.y + y,
    //                                  droplet.color[0], droplet.color[1],
    //                                  droplet.color[2]);
    //     }
    //   }
    // }

    // // Draw the circle outline (only 1 pixel wide)
    // for (int dy = -radius; dy <= radius; ++dy) {
    //   float dx = sqrt(radius * radius - dy * dy);
    //   int left = ceil(-dx), right = floor(dx);
    //   offscreen_canvas->SetPixel(droplet.x + left, droplet.y + dy,
    //                              droplet.color[0], droplet.color[1],
    //                              droplet.color[2]);
    //   offscreen_canvas->SetPixel(droplet.x + right, droplet.y + dy,
    //                              droplet.color[0], droplet.color[1],
    //                              droplet.color[2]);
    // }

    for (int r = 0; r <= floor(droplet.radius * sqrt(0.5)); r++) {
      int d = floor(sqrt(droplet.radius * droplet.radius - r * r));
      // draw tile (center.x - d, center.y + r)
      // draw tile (center.x + d, center.y + r)
      // draw tile (center.x - d, center.y - r)
      // draw tile (center.x + d, center.y - r)
      // draw tile (center.x + r, center.y - d)
      // draw tile (center.x + r, center.y + d)
      // draw tile (center.x - r, center.y - d)
      // draw tile (center.x - r, center.y + d)

      auto p0 = std::pair(droplet.x + d, droplet.y + r);
      auto p1 = std::pair(droplet.x - d, droplet.y + r);
      auto p2 = std::pair(droplet.x + d, droplet.y - r);
      auto p3 = std::pair(droplet.x - d, droplet.y - r);
      auto p4 = std::pair(droplet.x + r, droplet.y + d);
      auto p5 = std::pair(droplet.x + r, droplet.y - d);
      auto p6 = std::pair(droplet.x - r, droplet.y + d);
      auto p7 = std::pair(droplet.x - r, droplet.y - d);

      for (const auto &p : {p0, p1, p2, p3, p4, p5, p6, p7}) {
        // if (p.first >= 0 && p.first < matrix->width() && p.second >= 0 &&
        //     p.second < matrix->height()) {
        //   offscreen_canvas->SetPixel(p.first, p.second, droplet.color[0],
        //                              droplet.color[1], droplet.color[2]);
        // }

        // random angle
        // auto angle = static_cast<float>(rand()) / RAND_MAX * 2 * M_PI;
        // auto angle = sin(10.0f * atan2(p.second, p.first));
        // auto angle = sin(
        //     time + atan2(p.second - droplet.y, p.first - droplet.x) * 10.0f);
        auto angle = -(time + droplet.timeOffset) +
                     atan2(p.second - droplet.y, p.first - droplet.x) * 2.0f;
        float factor = droplet.radius * 0.02f;
        factor = kDropletOffset;
        int dx = static_cast<int>(cos(angle) * factor);
        int dy = static_cast<int>(sin(angle) * factor);

        const int16_t x = p.first + dx, y = p.second + dy;
        if (x < 0 || x >= (width + 4) || y < 0 || y >= height)
          continue;
        const size_t index = static_cast<size_t>(y) * (width + 4) + x;
        // const size_t index = (static_cast<size_t>(y) * width + x) * 3;
        grid[index] = droplet.color[0];
        grid[index + 1] = droplet.color[1];
        grid[index + 2] = droplet.color[2];
        // offscreen_canvas->SetPixel(x, y, droplet.color[0], droplet.color[1],
        //                            droplet.color[2]);
      }
    }
  }

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < (width + 4); ++x) {
      const size_t index = static_cast<size_t>(y) * (width + 4) + x;
      // const size_t index = (static_cast<size_t>(y) * width + x) * 3;
      // if (x + 1 >= width || x + 2 >= width) {
      //   continue;
      // }
      if (x < 2 || x >= (width + 4) - 2) {
        // do not display
      } else {
        const size_t redIndex =
            static_cast<size_t>(y) * (width + 4) + std::max(2, x - 1);
        const size_t blueIndex =
            static_cast<size_t>(y) * (width + 4) + std::min(width + 1, x + 1);
        offscreen_canvas->SetPixel(x - 2, y, grid[redIndex + 1],
                                   grid[index + 1], grid[blueIndex + 1]);
      }
    }
  }

  offscreen_canvas = matrix->SwapOnVSync(offscreen_canvas);
  usleep(5 * 1000);
}

} // namespace animations