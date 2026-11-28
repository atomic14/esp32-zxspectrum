#pragma once

#include "../../Emulator/keyboard_defs.h"
#include "../../TFT/Display.h"
#include "../fonts/GillSans_15_vlw.h"

struct VirtualKeyboardKey
{
  SpecKeys key;
  const char *label;
};

static const VirtualKeyboardKey virtualKeyboardKeys[] = {
    {SPECKEY_1, "1"}, {SPECKEY_2, "2"}, {SPECKEY_3, "3"}, {SPECKEY_4, "4"}, {SPECKEY_5, "5"},
    {SPECKEY_6, "6"}, {SPECKEY_7, "7"}, {SPECKEY_8, "8"}, {SPECKEY_9, "9"}, {SPECKEY_0, "0"},
    {SPECKEY_Q, "Q"}, {SPECKEY_W, "W"}, {SPECKEY_E, "E"}, {SPECKEY_R, "R"}, {SPECKEY_T, "T"},
    {SPECKEY_Y, "Y"}, {SPECKEY_U, "U"}, {SPECKEY_I, "I"}, {SPECKEY_O, "O"}, {SPECKEY_P, "P"},
    {SPECKEY_A, "A"}, {SPECKEY_S, "S"}, {SPECKEY_D, "D"}, {SPECKEY_F, "F"}, {SPECKEY_G, "G"},
    {SPECKEY_H, "H"}, {SPECKEY_J, "J"}, {SPECKEY_K, "K"}, {SPECKEY_L, "L"}, {SPECKEY_ENTER, "ENT"},
    {SPECKEY_SHIFT, "SH"}, {SPECKEY_Z, "Z"}, {SPECKEY_X, "X"}, {SPECKEY_C, "C"}, {SPECKEY_V, "V"},
    {SPECKEY_B, "B"}, {SPECKEY_N, "N"}, {SPECKEY_M, "M"}, {SPECKEY_SYMB, "SYM"}, {SPECKEY_SPACE, "SPC"},
};

static constexpr uint8_t VIRTUAL_KEYBOARD_KEY_COUNT =
    sizeof(virtualKeyboardKeys) / sizeof(virtualKeyboardKeys[0]);

inline void drawVirtualKeyboard(Display &display, uint8_t selectedKey)
{
  const int columns = 10;
  const int rows = 4;
  const int headerHeight = 18;
  const int keyHeight = 22;
  const int keyboardHeight = headerHeight + rows * keyHeight;
  const int keyboardY = display.height() - keyboardHeight;
  const int keyWidth = display.width() / columns;

  display.fillRect(0, keyboardY, display.width(), keyboardHeight, TFT_BLACK);
  display.drawFastHLine(0, keyboardY, display.width(), TFT_WHITE);
  display.loadFont(GillSans_15_vlw);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.drawCenterString("D: Close  A: Press  B: Enter", keyboardY);

  for (int index = 0; index < columns * rows; index++)
  {
    const int column = index % columns;
    const int row = index / columns;
    const int x = column * keyWidth;
    const int y = keyboardY + headerHeight + row * keyHeight;
    const bool selected = index == selectedKey;
    const uint16_t background = selected ? TFT_GREEN : Display::color565(40, 40, 40);
    const uint16_t foreground = selected ? TFT_BLACK : TFT_WHITE;

    display.fillRect(x, y, keyWidth, keyHeight, background);
    display.drawRect(x, y, keyWidth, keyHeight, TFT_WHITE);
    display.setTextColor(foreground, background);
    const char *label = virtualKeyboardKeys[index].label;
    const Point labelSize = display.measureString(label);
    display.drawString(label, x + (keyWidth - labelSize.x) / 2, y + (keyHeight - labelSize.y) / 2);
  }
}
