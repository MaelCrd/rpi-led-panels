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
  grid.resize(height, std::vector<bool>(width, false));
  nextGrid.resize(height, std::vector<bool>(width, false));
  zobrist.resize(height, std::vector<uint64_t>(width));
  updates.resize(height, std::vector<double>(width));

  initGrids();

  // Set hashs
  hashs.resize(3, 0);
}

void GameOfLife::initGrids() {
  // Randomly initialize the grid
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      grid[y][x] = (rand() % 6) == 0; // Randomly alive or dead
      zobrist[y][x] = rng(); // Initialize Zobrist hash values for each cell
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
        updates[y][x] = time;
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
    for (int x = 0; x < width; ++x) {
      int aliveNeighbors = 0;

      const int x_left = (x - 1 + width) % width;
      const int x_right = (x + 1) % width;
      const int y_up = (y - 1 + height) % height;
      const int y_down = (y + 1) % height;

      aliveNeighbors +=
          grid[y_up][x_left] + grid[y_up][x] + grid[y_up][x_right];
      aliveNeighbors += grid[y][x_left] + grid[y][x_right];
      aliveNeighbors +=
          grid[y_down][x_left] + grid[y_down][x] + grid[y_down][x_right];

      // Use bitwise operations for rule checking
      nextGrid[y][x] = grid[y][x] ? ((survivalRulesBits >> aliveNeighbors) & 1)
                                  : ((birthRulesBits >> aliveNeighbors) & 1);
      hashs[0] ^= zobrist[y][x] * (nextGrid[y][x] ? 1 : 0);
      if (nextGrid[y][x] != grid[y][x])
        updates[y][x] = time;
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
      double fact = std::max(0.0, (10.0 - (time - updates[y][x]))) / 10.0;
      matrix->SetPixel(x, y,
                       grid[y][x] ? params_.colorInactive.value.r +
                                        fact * (params_.color.value.r -
                                                params_.colorInactive.value.r)
                                  : 0,
                       grid[y][x] ? params_.colorInactive.value.g +
                                        fact * (params_.color.value.g -
                                                params_.colorInactive.value.g)
                                  : 0,
                       grid[y][x] ? params_.colorInactive.value.b +
                                        fact * (params_.color.value.b -
                                                params_.colorInactive.value.b)
                                  : 0);
    }
  }

  // canvas = matrix->SwapOnVSync(canvas);
}

} // namespace animations
