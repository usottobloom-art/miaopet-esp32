#pragma once

#include "../VPetLCD.h"

namespace V20 {

class TimeSetScreen : public VPetLCD::Screen {
 public:
  void setDateTime(uint16_t year, uint8_t month, uint8_t day,
                   uint8_t hour, uint8_t minute);
  void selectPreviousField();
  void selectNextField();
  void incrementSelected();
  void decrementSelected();
  void draw(VPetLCD *lcd) override;

  uint16_t year() const { return year_; }
  uint8_t month() const { return month_; }
  uint8_t day() const { return day_; }
  uint8_t hour() const { return hour_; }
  uint8_t minute() const { return minute_; }

 private:
  uint16_t year_ = 2026;
  uint8_t month_ = 1;
  uint8_t day_ = 1;
  uint8_t hour_ = 12;
  uint8_t minute_ = 0;
  uint8_t selected_ = 0;

  uint8_t maxDay() const;
  void normalizeDay();
  void drawPair(VPetLCD *lcd, uint8_t value, int16_t x,
                int16_t y);
  void drawUnderline(VPetLCD *lcd, int16_t x, int16_t y,
                     uint8_t width);
};

}  // namespace V20
