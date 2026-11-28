#pragma

#include "PickerScreen.h"
#include "../Files/Files.h"
#include "EmulatorScreen.h"
#include "ErrorScreen.h"

class GameFilePickerScreen : public PickerScreen<FileInfoPtr>
{
  private:
      bool m_includeDirectories;
      bool m_allowTapeFiles;

  public:
      GameFilePickerScreen(
          Display &tft,
          HDMIDisplay *hdmiDisplay,
          AudioOutput *audioOutput,
          IFiles *files,
          bool includeDirectories = false,
          std::string title = "SD Card",
          bool allowTapeFiles = false)
      : PickerScreen(title, tft, hdmiDisplay, audioOutput, files),
        m_includeDirectories(includeDirectories),
        m_allowTapeFiles(allowTapeFiles) {}

      void onItemSelect(FileInfoPtr item, int index) {
        if (m_includeDirectories && item->isDirectory()) {
          const std::string childPath = item->getPath();
          struct stat folderStatus;
          errno = 0;
          const int statResult = ::stat(childPath.c_str(), &folderStatus);
          const int statError = statResult == 0 ? 0 : errno;
          const bool isDirectory = statResult == 0 && S_ISDIR(folderStatus.st_mode);

          errno = 0;
          DIR *rawDirectory = ::opendir(childPath.c_str());
          const bool rawOpenSucceeded = rawDirectory != nullptr;
          const int openError = rawOpenSucceeded ? 0 : errno;
          int rawEntryCount = 0;
          int readError = 0;
          if (rawDirectory)
          {
            errno = 0;
            struct dirent *rawEntry = nullptr;
            while ((rawEntry = ::readdir(rawDirectory)) != nullptr)
            {
              ++rawEntryCount;
            }
            readError = errno;
            closedir(rawDirectory);
          }

          drawBusy();
          FileInfoVector entries = m_files->getFileStartingWithPrefix(childPath.c_str(), nullptr, {}, true);
          Serial.printf("SD browser: path=%s stat=%d open_errno=%d raw=%d listed=%u\n",
                        childPath.c_str(), statResult, openError, rawEntryCount,
                        static_cast<unsigned>(entries.size()));
          if (entries.empty()) {
            const std::string statMessage = statResult != 0
                ? "stat failed: " + std::to_string(statError)
                : (isDirectory ? "stat: directory" : "stat: not a directory");
            const std::string openMessage = rawOpenSucceeded
                ? "opendir: ok"
                : "opendir failed: " + std::to_string(openError);
            ErrorScreen *errorScreen = new ErrorScreen(
                {"Folder diagnostic", statMessage, openMessage,
                 "Raw entries: " + std::to_string(rawEntryCount),
                 "Listed: " + std::to_string(entries.size())},
                m_tft,
                m_hdmiDisplay,
                m_audioOutput,
                m_files);
            m_navigationStack->push(errorScreen);
            return;
          }

          GameFilePickerScreen *folderScreen = new GameFilePickerScreen(
              m_tft, m_hdmiDisplay, m_audioOutput, m_files, true, item->getTitle());
          folderScreen->setItems(entries);
          m_navigationStack->push(folderScreen);
          return;
        }

        const std::string extension = item->getExtension();
        const bool supportedExtension = m_allowTapeFiles
            ? extension == ".tap" || extension == ".tzx"
            : extension == ".z80";
        if (!supportedExtension) {
          ErrorScreen *errorScreen = new ErrorScreen(
              {"Unsupported file", m_allowTapeFiles ? "Select TAP or TZX" : "Select Z80"},
              m_tft,
              m_hdmiDisplay,
              m_audioOutput,
              m_files);
          m_navigationStack->push(errorScreen);
          return;
        }

        Serial.printf("Selected %s\n", item->getPath().c_str());
        // locate the emaulator screen if it's on the stack already
        EmulatorScreen *emulatorScreen = nullptr;
        for (int i = 0; i < m_navigationStack->stack.size(); i++) {
          emulatorScreen = dynamic_cast<EmulatorScreen *>(m_navigationStack->stack.at(i));
          if (emulatorScreen != nullptr) {
            break;
          }
        }
        // if we found the emulator screen and if we're loading a tape file then we've been triggered due to the user starting the
        // load routine from the emulator screen. We just need to tell the emulator screen to load the tape file and pop back to it
        if (m_allowTapeFiles && emulatorScreen != nullptr) {
          Serial.println("Loading tape file into existing emulator screen");
          // pop to the emaulator screen - get a local copy of the stack as it will be set to null when we pop
          NavigationStack *navStack = m_navigationStack;
          while(navStack->stack.back() != emulatorScreen) {
            navStack->pop();
          }
          emulatorScreen->loadTape(item->getPath());
          return;
        }
        Serial.println("Starting new emulator screen");
        drawBusy();
        emulatorScreen = new EmulatorScreen(m_tft, m_hdmiDisplay, m_audioOutput, m_files);
        // TODO - we should pick the machine to run on - 48k or 128k
        // there's no way to know from the file name or the file contents
        emulatorScreen->run(item->getPath(), models_enum::SPECMDL_48K);
        m_navigationStack->push(emulatorScreen);
      }
      void onBack() {
        m_navigationStack->pop();
      }
};

