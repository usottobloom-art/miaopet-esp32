#include "TimeSetScreen.h"

namespace {

bool isLeapYear(uint16_t year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

}  // namespace

void V20::TimeSetScreen::setDateTime(uint16_t year, uint8_t month,
                                     uint8_t day, uint8_t hour,
                                     uint8_t minute) {
  year_ = constrain(year, 2024, 2099);
  month_ = constrain(month, 1, 12);
  day_ = day;
  hour_ = constrain(hour, 0, 23);
  minute_ = constrain(minute, 0, 59);
  normalizeDay();
  selected_ = 0;
}

uint8_t V20::TimeSetScreen::maxDay() const {
  constexpr uint8_t DAYS[] = {
      31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month_ == 2 && isLeapYear(year_)) {
    return 29;
  }
  return DAYS[month_ - 1];
}

void V20::TimeSetScreen::normalizeDay() {
  day_ = constrain(day_, 1, maxDay());
}

void V20::TimeSetScreen::selectPreviousField() {
  selected_ = selected_ == 0 ? 4 : selected_ - 1;
}

void V20::TimeSetScreen::selectNextField() {
  selected_ = (selected_ + 1) % 5;
}

void V20::TimeSetScreen::incrementSelected() {
  switch (selected_) {
    case 0:
      year_ = year_ == 2099 ? 2024 : year_ + 1;
      break;
    case 1:
      month_ = month_ == 12 ? 1 : month_ + 1;
      break;
    case 2:
      day_ = day_ == maxDay() ? 1 : day_ + 1;
      break;
    case 3:
      hour_ = (hour_ + 1) % 24;
      break;
    case 4:
      minute_ = (minute_ + 1) % 60;
      break;
  }
  normalizeDay();
}

void V20::TimeSetScreen::decrementSelected() {
  switch (selected_) {
    case 0:
      year_ = year_ == 2024 ? 2099 : year_ - 1;
      break;
    case 1:
      month_ = month_ == 1 ? 12 : month_ - 1;
      break;
    case 2:
      day_ = day_ == 1 ? maxDay() : day_ - 1;
      break;
    case 3:
      hour_ = hour_ == 0 ? 23 : hour_ - 1;
      break;
    case 4:
      minute_ = minute_ == 0 ? 59 : minute_ - 1;
      break;
  }
  normalizeDay();
}

void V20::TimeSetScreen::drawPair(VPetLCD *lcd, uint8_t value,
                                   int16_t x, int16_t y) {
  lcd->drawSmallDigitOnLCD(value / 10, x, y, pixelColor);
  lcd->drawSmallDigitOnLCD(value % 10, x + 4, y, pixelColor);
}

void V20::TimeSetScreen::drawUnderline(VPetLCD *lcd, int16_t x,
                                       int16_t y, uint8_t width) {
  for (uint8_t i = 0; i < width; ++i) {
    lcd->drawPixelOnLCD(x + i, y, pixelColor);
  }
}

void V20::TimeSetScreen::draw(VPetLCD *lcd) {
  drawPair(lcd, year_ % 100, screenX, screenY);
  drawPair(lcd, month_, screenX + 11, screenY);
  drawPair(lcd, day_, screenX + 22, screenY);
  lcd->drawPixelOnLCD(screenX + 8, screenY + 2, pixelColor);
  lcd->drawPixelOnLCD(screenX + 19, screenY + 2, pixelColor);

  drawPair(lcd, hour_, screenX + 6, screenY + 9);
  drawPair(lcd, minute_, screenX + 19, screenY + 9);
  lcd->drawPixelOnLCD(screenX + 16, screenY + 10, pixelColor);
  lcd->drawPixelOnLCD(screenX + 16, screenY + 12, pixelColor);

  constexpr int16_t TOP_X[] = {0, 11, 22};
  if (selected_ < 3) {
    drawUnderline(lcd, screenX + TOP_X[selected_], screenY + 6, 7);
  } else {
    const int16_t x = selected_ == 3 ? 6 : 19;
    drawUnderline(lcd, screenX + x, screenY + 15, 7);
  }
}
