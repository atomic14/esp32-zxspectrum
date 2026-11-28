#include "LilkaButtons.h"

#ifdef LILKA_BUTTONS

#include <Arduino.h>

LilkaButtons::LilkaButtons(KeyEventType keyEvent, KeyPressedEventType keyPressedEvent)
    : m_keyEvent(keyEvent), m_keyPressedEvent(keyPressedEvent)
{
}

void LilkaButtons::start()
{
  for (auto &button : m_buttons)
  {
    pinMode(button.pin, INPUT_PULLUP);
  }
  pinMode(LILKA_BUTTON_START, INPUT_PULLUP);
  if (xTaskCreate(buttonTask, "lilkaButtons", 4096, this, 1, nullptr) != pdPASS)
  {
    Serial.println("Failed to start Lilka button task");
  }
}

void LilkaButtons::buttonTask(void *parameter)
{
  static_cast<LilkaButtons *>(parameter)->readButtons();
}

void LilkaButtons::readButtons()
{
  bool startPressed = false;
  bool startCandidatePressed = false;
  unsigned long startCandidateChangedAt = millis();

  while (true)
  {
    const unsigned long now = millis();
    for (auto &button : m_buttons)
    {
      const bool rawPressed = digitalRead(button.pin) == LOW;
      if (rawPressed != button.candidatePressed)
      {
        button.candidatePressed = rawPressed;
        button.candidateChangedAt = now;
      }
      else if (button.pressed != button.candidatePressed &&
               now - button.candidateChangedAt >= 20)
      {
        button.pressed = button.candidatePressed;
        m_keyEvent(button.key, button.pressed);
        if (button.pressed)
        {
          m_keyPressedEvent(button.key);
        }
      }
    }

    const bool rawStartPressed = digitalRead(LILKA_BUTTON_START) == LOW;
    if (rawStartPressed != startCandidatePressed)
    {
      startCandidatePressed = rawStartPressed;
      startCandidateChangedAt = now;
    }
    else if (startPressed != startCandidatePressed &&
             now - startCandidateChangedAt >= 20)
    {
      startPressed = startCandidatePressed;
      m_keyEvent(SPECKEY_2, startPressed);
      if (startPressed)
      {
        m_keyPressedEvent(SPECKEY_2);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

#endif
