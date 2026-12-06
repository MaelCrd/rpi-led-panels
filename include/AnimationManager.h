#ifndef ANIMATIONMANAGER_H
#define ANIMATIONMANAGER_H

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "led-matrix.h"

// Forward declaration
namespace animations {
class BaseAnimation;
}

class AnimationManager {
public:
  AnimationManager(rgb_matrix::RGBMatrix *matrix);
  ~AnimationManager();

  void initAnimations();
  void run(std::atomic<int> *interrupt_received);

  void setCurrentAnimation(int v) {
    std::lock_guard<std::mutex> lock(mtx_current_animation);
    current_animation_index =
        std::clamp(v, 0, static_cast<int>(animations.size()) - 1);
  }
  int getCurrentAnimation() {
    std::lock_guard<std::mutex> lock(mtx_current_animation);
    return current_animation_index;
  }

  void setBrightness(int v) {
    std::lock_guard<std::mutex> lock(mtx_brightness);
    target_brightness = std::clamp(v, 0, 100);
  }
  int getBrightness() {
    std::lock_guard<std::mutex> lock(mtx_brightness);
    return target_brightness;
  }

  void setState(bool v) {
    std::lock_guard<std::mutex> lock(mtx_state);
    target_state = v;
  }
  bool getState() {
    std::lock_guard<std::mutex> lock(mtx_state);
    return target_state;
  }

  void controlAction(int action) {
    std::string command = "";
    switch (action) {
    case 0:
      command = "shutdown now";
      break;
    case 1:
      command = "reboot now";
      break;
    case 2:
      command = "systemctl stop rpi-led-panels.service";
      break;
    }
    std::cout << "Running action '" << command << "'" << std::endl;
    int ret = std::system(command.c_str()); // runs through the shell
    if (ret != 0) {                         /* command failed */
    }
  }

  nlohmann::json getAllAnimations();

  // Mode management methods
  bool setAnimationMode(int animationId, int mode);
  int getAnimationModeInt(int animationId);

  // Parameter management methods
  bool setAnimationParameters(int animationId,
                              const nlohmann::json &parameters);

  // Image animation specific methods
  bool setImageData(int animationId, const std::vector<uint8_t> &data,
                    int width, int height);
  bool setImageDataBase64(int animationId, const std::string &base64_data,
                          int width, int height);

protected:
  rgb_matrix::RGBMatrix *matrix;

private:
  // Helper methods for smooth transitions
  void updateBrightnessTransition(double deltaTime);
  bool isInTransition() const;

  int current_animation_index;
  std::mutex mtx_current_animation;
  int brightness = 0;
  int target_brightness = 100; // Target brightness for smooth transitions
  float current_brightness =
      100.0f; // Current brightness (for smooth interpolation)
  mutable std::mutex mtx_brightness;
  bool state = true;        // ON/OFF state of the animation manager
  bool target_state = true; // Target state for smooth transitions
  mutable std::mutex mtx_state;
  std::vector<std::unique_ptr<animations::BaseAnimation>> animations;
  std::vector<std::string> animationNames;
  bool animations_initialized = false;

  // Transition parameters
  float fade_speed = 100.0f; // Brightness units per second for fade transitions
};

#endif // ANIMATIONMANAGER_H