#pragma once

#include <vector>
#include <string>
#include "Screen.h"
#include "../TFT/Display.h"
#include "../Emulator/spectrum.h"
#include "fonts/GillSans_25_vlw.h"
#include "fonts/GillSans_15_vlw.h"
#include "images/rainbow_image.h"

class ScrollingList;

template <class ItemT>
class PickerScreen : public Screen
{
private:
  std::vector<ItemT> m_items;
  std::string searchPrefix;
  std::string title;
  int lastSearchPrefix = 0;
  int m_selectedItem = 0;
  int m_lastPageDrawn = -1;

  bool starts_with(const std::string& str, const std::string& prefix) {
      return str.size() >= prefix.size() && str.compare(0, prefix.size(), prefix) == 0;
  }
public:
  PickerScreen(
      std::string title,
      Display &tft,
      HDMIDisplay *hdmiDisplay,
      AudioOutput *audioOutput,
      IFiles *files
  ) : title(title), Screen(tft, hdmiDisplay, audioOutput, files)
  {
  }

  void setItems(std::vector<ItemT> items)
  {
    m_items = items;
    m_selectedItem = 0;
    m_lastPageDrawn = -1;
    updateDisplay();
  }


  void didAppear()
  {
    m_lastPageDrawn=-1;
    updateDisplay();
  }

  virtual void onBack() {
    m_navigationStack->pop();
  }
  virtual void onItemSelect(ItemT item, int index) = 0;

  void pressKey(SpecKeys key)
  {
    bool isHandled = false;
    switch (key)
    {
    case JOYK_UP:
    case SPECKEY_7:
      if (m_selectedItem > 0)
      {
        playKeyClick();
        m_selectedItem--;
        updateDisplay();
      }
      isHandled = true;
      break;
    case JOYK_DOWN:
    case SPECKEY_6:
      if (m_selectedItem < m_items.size() - 1)
      {
        playKeyClick();
        m_selectedItem++;
        updateDisplay();
      }
      isHandled = true;
      break;
    case JOYK_LEFT:
    case SPECKEY_5:
    {
      playKeyClick();
      isHandled = true;
      onBack();
      break;
    }
    case JOYK_FIRE:
    case SPECKEY_ENTER:
      playKeyClick();
      onItemSelect(m_items[m_selectedItem], m_selectedItem);
      break;
    }
    if (!isHandled)
    {
      // does the speckey map onto a letter - look in the mapping table
      if (specKeyToLetter.find(key) != specKeyToLetter.end())
      {
        playKeyClick();
        char letter = specKeyToLetter.at(key);
        if (millis() - lastSearchPrefix > 500)
        {
          searchPrefix = "";
        }
        searchPrefix += letter;
        lastSearchPrefix = millis();
        for (int i = 0; i < m_items.size(); i++)
        {
          if (starts_with(m_items[i]->getTitle(), searchPrefix))
          {
            m_selectedItem = i;
            updateDisplay();
            break;
          }
        }
      }
    }
  }

  void updateDisplay()
  {
    m_tft.startWrite();
    int linesPerPage = (m_tft.height() - 10 - 15)/25;
    int page = m_selectedItem / linesPerPage;
    if (page != m_lastPageDrawn)
    {
      m_tft.fillScreen(TFT_BLACK);
      m_lastPageDrawn = page;
    }
    m_tft.loadFont(GillSans_15_vlw);
    m_tft.setTextColor(TFT_WHITE, TFT_BLACK);
    std::string displayTitle = title;
    std::string header = displayTitle + " - 5: Back, 6: Down, 7: Up, ENTER: Pick";
    while (!displayTitle.empty() && m_tft.measureString(header.c_str()).x >= m_tft.width())
    {
      displayTitle.pop_back();
      header = displayTitle + " - 5: Back, 6: Down, 7: Up, ENTER: Pick";
    }
    if (m_tft.measureString(header.c_str()).x >= m_tft.width())
    {
      header = "5:Back 6:Down 7:Up ENTER:Pick";
    }
    m_tft.drawString(header.c_str(), 0, 0);
    m_tft.drawFastHLine(0, 15, m_tft.width() - 1, TFT_WHITE);
    m_tft.loadFont(GillSans_25_vlw);
    for (int i = 0; i < linesPerPage; i++)
    {
      int itemIndex = page * linesPerPage + i;
      if (itemIndex >= m_items.size())
      {
        break;
      }
      m_tft.setTextColor(itemIndex == m_selectedItem ? TFT_GREEN : TFT_WHITE, TFT_BLACK);
      m_tft.drawString(m_items[itemIndex]->getTitle().c_str(), 5, 10 + 15 + i * 25);
    }
    // draw the spectrum flash
    m_tft.setWindow(m_tft.width() - rainbowImageWidth, m_tft.height() - rainbowImageHeight, m_tft.width() - 1, m_tft.height() - 1);
    m_tft.pushPixels((uint16_t *) rainbowImageData, rainbowImageWidth * rainbowImageHeight);
    m_tft.endWrite();
  }
};
