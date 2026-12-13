#ifndef MATRIX_ANIMATION_H
#define MATRIX_ANIMATION_H

#include <cmath>
#include <cstdlib>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "Animation.h"
#include "parameters/param_system.hpp"

namespace animations {

struct MatrixParams : ParameterSet<MatrixParams> {
  // Provide tuple of references for iteration
  auto &tuple() { return empty_tuple; }
  auto const &tuple() const { return empty_tuple; }

  // Empty tuple for animations with no parameters
  std::tuple<> empty_tuple;
};

class Matrix : public Animation<Matrix, struct MatrixParams> {
public:
  Matrix(rgb_matrix::RGBMatrix *matrix) : Animation(matrix) {
    offscreen_canvas = matrix->CreateFrameCanvas();
    positions.resize(offscreen_canvas->width());
    speeds.resize(offscreen_canvas->width());
    std::vector<int> spawn_order(offscreen_canvas->width());
    for (int i = 0; i < offscreen_canvas->width(); ++i)
      spawn_order[i] = i;
    for (int i = offscreen_canvas->width() - 1; i > 0; --i)
      std::swap(spawn_order[i], spawn_order[rand() % (i + 1)]);

    const float spawn_range = matrix->height() * 3.0f;
    for (int i = 0; i < offscreen_canvas->width(); ++i) {
      float band_offset =
          (spawn_order[i] + static_cast<float>(rand()) / RAND_MAX) *
          spawn_range / offscreen_canvas->width();
      positions[i] = band_offset - 2 * matrix->height();
      speeds[i] = 0.75f + static_cast<float>(rand() % 101) / 100.0f * 0.50f;
    }
  }

  void animate(double time) override;

  std::string name() const override { return "Matrix"; }

  // Override mode parameter methods - Matrix has no parameters so all modes are
  // the same
  void applyDefaultParameters() override {
    // No parameters to set
  }

  void applyPresetParameters() override {
    // No parameters to set
  }

protected:
  rgb_matrix::FrameCanvas *offscreen_canvas;

private:
  std::vector<float> positions;
  std::vector<float> speeds;
  double last_time = 0.0;
};
} // namespace animations

#endif // MATRIX_ANIMATION_H