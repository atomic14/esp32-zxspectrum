#pragma once

#ifdef LILKA_BUTTONS

#include <functional>
#include "Emulator/keyboard_defs.h"

class LilkaButtons
{
public:
  using KeyEventType = std::function<void(SpecKeys key, bool down)>;
  using KeyPressedEventType = std::function<void(SpecKeys key)>;

  LilkaButtons(KeyEventType keyEvent, KeyPressedEventType keyPressedEvent);
  void start();

private:
  struct ButtonState
  {
    int pin;
    SpecKeys key;
    bool candidatePressed = false;
    bool pressed = false;
    unsigned long candidateChangedAt = 0;
  };

  static void buttonTask(void *parameter);
  void readButtons();

  KeyEventType m_keyEvent;
  KeyPressedEventType m_keyPressedEvent;
  ButtonState m_buttons[8] = {
      {LILKA_BUTTON_UP, JOYK_UP},
      {LILKA_BUTTON_DOWN, JOYK_DOWN},
      {LILKA_BUTTON_LEFT, JOYK_LEFT},
      {LILKA_BUTTON_RIGHT, JOYK_RIGHT},
      {LILKA_BUTTON_A, JOYK_FIRE},
      {LILKA_BUTTON_B, SPECKEY_ENTER},
      {LILKA_BUTTON_C, SPECKEY_VOLUME_DOWN},
      {LILKA_BUTTON_D, SPECKEY_VIRTUAL_KEYBOARD},
  };
};

#endif
