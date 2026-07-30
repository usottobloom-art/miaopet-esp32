/////////////////////////////////////////////////////////////////
/*
  Created by Berat Özdemir, January 24 , 2021.
*/
/////////////////////////////////////////////////////////////////

#include "SelectionScreen.h"


V20::SelectionScreen::SelectionScreen(boolean _showIcons){
     nOptions=0;
       currentSelection=0;


       showIcons=_showIcons;
       showText=true;

};
void V20::SelectionScreen::addOption(const char text[]){
    if(nOptions < MAX_OPTIONS){
        selectionText[nOptions] = text;
        selectionIconIndex[nOptions] = DEFAULT_SYMBOL_INDEX;
        nOptions++;
    }else{

    }

}
void V20::SelectionScreen::addOption(const char text[],uint8_t symbolIndex){
    if(nOptions < MAX_OPTIONS){
        selectionText[nOptions] = text;
        selectionIconIndex[nOptions] = symbolIndex;
        nOptions++;
    }
}

void V20::SelectionScreen::setIcon(uint8_t optionIndex, uint8_t symbolIndex){
    selectionIconIndex[optionIndex] = symbolIndex;

}

void V20::SelectionScreen::draw(VPetLCD *lcd){

    if(nOptions ==0){
        return;
    }

    int arrowY=0;

    //indices of the text and icons
    uint8_t text1 =currentSelection;
    uint8_t icon1 =currentSelection;

    uint8_t text2=currentSelection+1;
    uint8_t icon2 =currentSelection+1;

  if(currentSelection % 2 == 1){
    arrowY=SPRITES_SYMBOL_RESOLUTION;
    //if the selection is odd, the arrow should be on the lower option
    text1--;
    icon1--;
    text2--;
    icon2--;
  }

  lcd->drawSymbol( SYMBOL_ARROW, screenX+1, screenY + arrowY, false, pixelColor);


  uint8_t offsetX =0;
  if(showIcons){
      offsetX = SPRITES_SYMBOL_RESOLUTION+1;
    lcd->drawSymbol( selectionIconIndex[icon1] , screenX + SPRITES_SYMBOL_RESOLUTION + 2, screenY, false, pixelColor);

    if(icon2 < nOptions)
        lcd->drawSymbol( selectionIconIndex[icon2] , screenX + SPRITES_SYMBOL_RESOLUTION + 2, screenY + SPRITES_SYMBOL_RESOLUTION , false, pixelColor);
  }

  if(showText){
    lcd->drawUtf8TextOnLCD(selectionText[text1], screenX + SPRITES_SYMBOL_RESOLUTION + 2+offsetX, screenY, pixelColor);

    if(text2 < nOptions)
        lcd->drawUtf8TextOnLCD(selectionText[text2], screenX + SPRITES_SYMBOL_RESOLUTION + 2+offsetX, screenY+SPRITES_SYMBOL_RESOLUTION, pixelColor);
  }
}

void V20::SelectionScreen::nextSelection(){
  if(nOptions == 0){
    return;
  }
  currentSelection++;
  currentSelection %= nOptions;
}

void V20::SelectionScreen::previousSelection(){
  if(nOptions == 0){
    return;
  }
  if(currentSelection == 0){
    currentSelection = nOptions - 1;
  }else{
    currentSelection--;
  }
}

uint8_t V20::SelectionScreen::getSelection(){
return currentSelection;
}
