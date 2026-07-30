#pragma once

#include "../VPetLCD.h"

namespace V20 {

class ValueScreen : public VPetLCD::Screen {
 public:
  explicit ValueScreen(const char *label, uint16_t value = 0)
      : label_(label), value_(value) {}

  void setValue(uint16_t value) { value_ = value; }

  void draw(VPetLCD *lcd) override {
    lcd->drawUtf8TextOnLCD(label_, screenX, screenY, pixelColor);
    lcd->drawIntegerOnLCD(value_, screenX + 12, screenY + 9,
                          pixelColor);
  }

 private:
  const char *label_;
  uint16_t value_;
};

}  // namespace V20
