/////////////////////////////////////////////////////////////////
/*
  Created by Berat Özdemir, January 24 , 2021.
*/
/////////////////////////////////////////////////////////////////

#include "ProgressBarScreen.h"


V20::ProgressBarScreen::ProgressBarScreen(const char _text[], uint16_t _barLength, uint16_t _fillPercentage){

    text=_text;

    barLength=_barLength;
    fillPercentage=_fillPercentage;
};


void V20::ProgressBarScreen::draw(VPetLCD *lcd){


  lcd->drawUtf8TextOnLCD(text, screenX, 0, pixelColor);

  constexpr uint8_t labelHeight = 8;
  lcd->drawPixelOnLCD( screenX, screenY + labelHeight + 1, pixelColor);
  lcd->drawPixelOnLCD( screenX + barLength / 2 + 1, screenY + labelHeight + 1, pixelColor);
  lcd->drawPixelOnLCD( screenX + barLength + 1, screenY + labelHeight + 1, pixelColor);

  for (int i = 1; i <= barLength; i++) {
    lcd->drawPixelOnLCD(i + screenX, screenY + labelHeight + 2, pixelColor);
    lcd->drawPixelOnLCD(i + screenX, screenY + labelHeight + 2 + 5, pixelColor);
  }

  for (int i = 0; i < 4; i++) {
    lcd->drawPixelOnLCD( screenX, screenY + labelHeight + 3 + i, pixelColor);
    lcd->drawPixelOnLCD( screenX + barLength + 1, screenY + labelHeight + 3 + i, pixelColor);
  }

  uint16_t maxFill = barLength / 2;
  uint16_t percentageBars = fillPercentage * maxFill / 100;


  for (int i = 1; i <= percentageBars; i++) {
    lcd->drawPixelOnLCD( screenX + i * 2, screenY + labelHeight + 4, pixelColor);
    lcd->drawPixelOnLCD( screenX + i * 2, screenY + labelHeight + 5, pixelColor);
  }

}
