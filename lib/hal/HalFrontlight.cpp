#include "HalFrontlight.h"

#include <Arduino.h>
#include <BoardConfig.h>
#include <Logging.h>
#include <driver/gpio.h>

HalFrontlight HalFrontlight::instance;

namespace {
// Drives the light's pins to their off level; `hold` latches them there or lets go of an earlier latch.
void driveOff(const bool hold) {
  const auto& light = BoardConfig::ACTIVE.frontlight;
  for (const int8_t pin : {light.gpio, light.gpioWarm}) {
    if (pin < 0) continue;
    const auto pad = static_cast<gpio_num_t>(pin);
    // A held pad ignores the writes, so when sleeping again from an unfinished wake the hold goes first. When letting
    // go, the level is set up behind the hold first, so the light does not flash.
    if (hold) gpio_hold_dis(pad);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, light.activeHigh ? LOW : HIGH);
    if (hold) {
      gpio_hold_en(pad);
    } else {
      gpio_hold_dis(pad);
    }
  }
}
}  // namespace

void HalFrontlight::begin(const uint8_t brightness, const uint8_t warmth, const bool on) {
  if (!manager.present()) {
    return;
  }
  driveOff(false);  // the hold of holdOffForDeepSleep() outlives the wake, and a held pin ignores the PWM
  manager.begin();
  lastBrightness = brightness > 100 ? 100 : brightness;
  manager.setColorTemperature(warmth > 100 ? 100 : warmth);
  lit = on;
  manager.setBrightness(lit ? lastBrightness : 0);
  LOG_INF("LIGHT", "Frontlight up: %u%% warm=%u%% %s", lastBrightness, manager.colorTemperature(), lit ? "on" : "off");
}

void HalFrontlight::setBrightness(const uint8_t percent) {
  lastBrightness = percent > 100 ? 100 : percent;
  if (lit) {
    manager.setBrightness(lastBrightness);
  }
}

void HalFrontlight::setWarmth(const uint8_t warmPercent) {
  manager.setColorTemperature(warmPercent > 100 ? 100 : warmPercent);
}

void HalFrontlight::setOn(const bool on) {
  if (on == lit) {
    return;
  }
  lit = on;
  manager.setBrightness(lit ? lastBrightness : 0);
}

void HalFrontlight::holdOffForDeepSleep() {
  if (!manager.present()) {
    return;
  }
  // pinMode() in driveOff() takes the pins back from the PWM (Arduino's peripheral manager detaches it).
  driveOff(true);
}
