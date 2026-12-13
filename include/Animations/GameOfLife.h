#ifndef GAME_OF_LIFE_ANIMATION_H
#define GAME_OF_LIFE_ANIMATION_H

#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <tuple>
#include <vector>

#include "led-matrix.h"

#include "Animation.h"
#include "parameters/param_system.hpp"

namespace animations {

struct GameOfLifeParams : ParameterSet<GameOfLifeParams> {
  // Provide tuple of references for iteration
  auto tuple() { return std::tie(color, colorInactive, speed, fadeDuration); }
  auto tuple() const {
    return std::tie(color, colorInactive, speed, fadeDuration);
  }

  // Add color parameter
  PARAM_COLOR(color, Color(255, 255, 255), "Color")
  PARAM_COLOR(colorInactive, Color(255, 255, 255), "Inactive color")
  PARAM_FLOAT(speed, 1.0, 0.05, 2.0, "Speed")
  PARAM_FLOAT(fadeDuration, 1.0, 0.05, 5.0, "Fade duration")
};

class GameOfLife : public Animation<GameOfLife, struct GameOfLifeParams> {
public:
  GameOfLife(rgb_matrix::RGBMatrix *matrix,
             const std::string &rules = "B3/S23");

  void animate(double time) override;

  std::string name() const override { return "Game of Life"; }

  // Override mode parameter methods
  void applyDefaultParameters() override {
    params_.color.value = Color(255, 255, 255);
    params_.colorInactive.value = Color(255, 255, 255);
    params_.speed.value = 1.0;
    params_.fadeDuration.value = 1.0;
  }

  void applyPresetParameters() override {
    params_.color.value = Color(255, 0, 0);
    params_.colorInactive.value = Color(0, 0, 0);
    params_.speed.value = 1.0;
    params_.fadeDuration.value = 1.0;
  }

private:
  void parseRules(const std::string &rules);
  void initGrids();

  // Add private members for the Game of Life grid state
  std::vector<uint8_t> grid;
  std::vector<uint8_t> nextGrid;
  std::vector<uint64_t> zobrist;
  std::vector<double> updates;
  std::vector<uint64_t> hashs;
  uint16_t birthRulesBits = 0;
  uint16_t survivalRulesBits = 0;
  double lastTime = 0;
  int fps = 21;

  // std::mt19937_64 rng(0x9E3779B97F4A7C15ULL); // fixed seed = reproducible
  std::mt19937_64 rng; // fixed seed = reproducible
  int width = 0;
  int height = 0;
};

} // namespace animations

#endif // GAME_OF_LIFE_ANIMATION_H