#pragma once

#include "PickerScreen.h"
#include "../Files/Files.h"
#include "ErrorScreen.h"
#include "EmulatorScreen.h"
#include "GameFilePickerScreen.h"
#include "AboutScreen.h"
#include "TestScreen.h"

class MenuItem
{
public:
  MenuItem(const std::string &title, std::function<void()> onSelect) : title(title), onSelect(onSelect) {}
  std::string getTitle() const { return title; }
  // callback for when the item is selected
  std::function<void()> onSelect;

private:
  std::string title;
};

using MenuItemPtr = std::shared_ptr<MenuItem>;
using MenuItemVector = std::vector<MenuItemPtr>;


class MainMenuScreen : public PickerScreen<MenuItemPtr>
{
private:
  IFiles *m_sdFiles;

public:
  MainMenuScreen(Display &tft, HDMIDisplay *hdmiDisplay, AudioOutput *audioOutput, IFiles *files, IFiles *sdFiles)
  : PickerScreen("Main Menu", tft, hdmiDisplay, audioOutput, files), m_sdFiles(sdFiles)
  {
    // Main menu
    MenuItemVector menuItems = {
        std::make_shared<MenuItem>("48K ZX Spectrum", [&]()
                                   { this->run48K(); }),
        std::make_shared<MenuItem>("128K ZX Spectrum", [&]()
                                   { this->run128K(); }),
        std::make_shared<MenuItem>("SD Card", [&]()
                                   { this->showSDCardFiles(); }),
        std::make_shared<MenuItem>("About", [&]()
                                   { this->showAbout(); }),
#ifdef ENABLE_MSC
        std::make_shared<MenuItem>("Mount SD Card", [&]()
                                  { this->mountSDCard(); }),
#endif
    };
    setItems(menuItems);
  }

  void onItemSelect(MenuItemPtr item, int index)
  {
    item->onSelect();
  }

  void run48K()
  {
    EmulatorScreen *emulatorScreen = new EmulatorScreen(m_tft, m_hdmiDisplay, m_audioOutput, m_files);
    emulatorScreen->run("", models_enum::SPECMDL_48K);
    // touchKeyboard->setToggleMode(true);
    m_navigationStack->push(emulatorScreen);
  }
  void run128K()
  {
    EmulatorScreen *emulatorScreen = new EmulatorScreen(m_tft, m_hdmiDisplay, m_audioOutput, m_files);
    emulatorScreen->run("", models_enum::SPECMDL_128K);
    // touchKeyboard->setToggleMode(true);
    m_navigationStack->push(emulatorScreen);
  }

  void showSDCardFiles()
  {
    bool sdAvailable = m_sdFiles && m_sdFiles->isAvailable();
    if (!sdAvailable)
    {
      ErrorScreen *errorScreen = new ErrorScreen(
          {"SD Card unavailable", "Check card and try again"},
          m_tft,
          m_hdmiDisplay,
          m_audioOutput,
          m_files);
      m_navigationStack->push(errorScreen);
      return;
    }

    drawBusy();
    FileInfoVector entries = m_sdFiles->getFileStartingWithPrefix("/", nullptr, {}, true);
    Serial.printf("SD browser: root entries=%u\n",
                  static_cast<unsigned>(entries.size()));
    if (entries.empty())
    {
      ErrorScreen *errorScreen = new ErrorScreen(
          {"No files found", "in SD Card root"},
          m_tft,
          m_hdmiDisplay,
          m_audioOutput,
          m_files);
      m_navigationStack->push(errorScreen);
      return;
    }

    GameFilePickerScreen *filePicker = new GameFilePickerScreen(
        m_tft, m_hdmiDisplay, m_audioOutput, m_sdFiles, true, "SD Card");
    filePicker->setItems(entries);
    m_navigationStack->push(filePicker);
  }

  void mountSDCard()
  {
    startMSC();
  }

  void showAbout()
  {
    AboutScreen *aboutScreen = new AboutScreen(m_tft, m_hdmiDisplay, m_audioOutput, m_files);
    m_navigationStack->push(aboutScreen);
  }
};
