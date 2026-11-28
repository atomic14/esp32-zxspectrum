#pragma once

#include "../Files/Files.h"
#include "NavigationStack.h"
#include "PickerScreen.h"

template <class FilePickerScreen_T>
class AlphabetPicker : public PickerScreen<FileLetterCountPtr>
{
  private:
    std::string m_path;
    std::vector<std::string> m_extensions;
    bool m_allowTapeFiles;
  public:
    AlphabetPicker(std::string title, IFiles *files, Display &tft, HDMIDisplay *hdmiDisplay, AudioOutput *audioOutput, std::string path, std::vector<std::string> extensions, bool allowTapeFiles = false)
      : PickerScreen(title, tft, hdmiDisplay, audioOutput, files), m_path(path), m_extensions(extensions), m_allowTapeFiles(allowTapeFiles)
    {
    }
    void onItemSelect(FileLetterCountPtr item, int index) override
    {
        FilePickerScreen_T *filePickerScreen = new FilePickerScreen_T(
            m_tft, m_hdmiDisplay, m_audioOutput, m_files, false, "SD Card", m_allowTapeFiles);
        drawBusy();
        filePickerScreen->setItems(m_files->getFileStartingWithPrefix(m_path.c_str(), item->getLetter().c_str(), m_extensions));
        m_navigationStack->push(filePickerScreen);
    }
};