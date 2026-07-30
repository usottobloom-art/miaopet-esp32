#pragma once

#include "../VPetLCD.h"

namespace V20 {

class MessageScreen : public VPetLCD::Screen {
 public:
  MessageScreen(const char *line1 = "", const char *line2 = "")
      : line1_(line1), line2_(line2) {}

  void setMessage(const char *line1, const char *line2 = "") {
    line1_ = line1;
    line2_ = line2;
  }

  void draw(VPetLCD *lcd) override {
    lcd->drawUtf8TextOnLCD(line1_, screenX, screenY, pixelColor);
    lcd->drawUtf8TextOnLCD(line2_, screenX, screenY + 8, pixelColor);
  }

 private:
  const char *line1_;
  const char *line2_;
};

}  // namespace V20
