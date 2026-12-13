#include "Animations/GameOfLife.h"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace animations {

GameOfLife::GameOfLife(rgb_matrix::RGBMatrix *matrix, const std::string &rules)
    : Animation(matrix) {
  // Parse rules string (e.g., "B3/S23")
  parseRules(rules);

  width = matrix->width();
  height = matrix->height();

  // Initialize the Game of Life grid
  const size_t cellCount = static_cast<size_t>(width) * height;
  grid.resize(cellCount, 0);
  nextGrid.resize(cellCount, 0);
  zobrist.resize(cellCount);
  updates.resize(cellCount);

  initGrids();

  // Set hashs
  hashs.resize(3, 0);
}

void GameOfLife::initGrids() {
  // Randomly initialize the grid
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const size_t index = static_cast<size_t>(y) * width + x;
      grid[index] = (rand() % 6) == 0; // Randomly alive or dead
      zobrist[index] = rng(); // Initialize Zobrist hash values for each cell
    }
  }
}

void GameOfLife::parseRules(const std::string &rules) {
  birthRulesBits = 0;
  survivalRulesBits = 0;

  std::istringstream iss(rules);
  std::string part;

  while (std::getline(iss, part, '/')) {
    if (part[0] == 'B') {
      for (size_t i = 1; i < part.length(); ++i) {
        if (isdigit(part[i])) {
          birthRulesBits |= (1 << (part[i] - '0'));
        }
      }
    } else if (part[0] == 'S') {
      for (size_t i = 1; i < part.length(); ++i) {
        if (isdigit(part[i])) {
          survivalRulesBits |= (1 << (part[i] - '0'));
        }
      }
    }
  }
}

void GameOfLife::animate(double time) {
  if (lastTime == 0) {
    lastTime = time;
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        updates[static_cast<size_t>(y) * width + x] = time;
      }
    }
    return;
  }

  if (time - lastTime < 1.0 / fps / params_.speed.value) {
    return; // Skip frame to maintain target FPS
  }
  lastTime = time;

  // Move hashs
  for (size_t i = hashs.size() - 1; i > 0; --i) {
    hashs[i] = hashs[i - 1];
  }
  hashs[0] = 0;

  for (int y = 0; y < height; ++y) {
    const int y_up = y == 0 ? height - 1 : y - 1;
    const int y_down = y + 1 == height ? 0 : y + 1;
    const size_t row = static_cast<size_t>(y) * width;
    const size_t row_up = static_cast<size_t>(y_up) * width;
    const size_t row_down = static_cast<size_t>(y_down) * width;

    for (int x = 0; x < width; ++x) {
      const int x_left = x == 0 ? width - 1 : x - 1;
      const int x_right = x + 1 == width ? 0 : x + 1;
      const size_t index = row + x;
      int aliveNeighbors = 0;

      aliveNeighbors +=
          grid[row_up + x_left] + grid[row_up + x] + grid[row_up + x_right];
      aliveNeighbors += grid[row + x_left] + grid[row + x_right];
      aliveNeighbors += grid[row_down + x_left] + grid[row_down + x] +
                        grid[row_down + x_right];

      // Use bitwise operations for rule checking
      nextGrid[index] = grid[index]
                            ? ((survivalRulesBits >> aliveNeighbors) & 1)
                            : ((birthRulesBits >> aliveNeighbors) & 1);
      hashs[0] ^= zobrist[index] * nextGrid[index];
      if (nextGrid[index] != grid[index])
        updates[index] = time;
    }
  }

  // If hash same as before, reset
  for (size_t i = 1; i < hashs.size(); ++i) {
    if (hashs[0] == hashs[i]) {
      std::cout << "LOOP" << std::endl;
      initGrids();
      for (size_t i = 0; i < hashs.size(); ++i) {
        hashs[i] = i;
      }
      return;
    }
  }

  std::swap(grid, nextGrid);

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const size_t index = static_cast<size_t>(y) * width + x;
      if (grid[index] == 0) {
        matrix->SetPixel(x, y, 0, 0, 0);
        continue;
      }

      const double fact = std::max(0.0, (10.0 * params_.fadeDuration.value -
                                         (time - updates[index]))) /
                          (10.0 * params_.fadeDuration.value);
      matrix->SetPixel(
          x, y,
          params_.colorInactive.value.r +
              fact * (params_.color.value.r - params_.colorInactive.value.r),
          params_.colorInactive.value.g +
              fact * (params_.color.value.g - params_.colorInactive.value.g),
          params_.colorInactive.value.b +
              fact * (params_.color.value.b - params_.colorInactive.value.b));
    }
  }

  // canvas = matrix->SwapOnVSync(canvas);
}

} // namespace animations
