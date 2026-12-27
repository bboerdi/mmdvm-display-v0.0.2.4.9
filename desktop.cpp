#define USE_DESKTOP 1

#include "mmdvm-display/mmdvm-display.ino"

#include <csignal>
#include <exception>


static std::string desktopParentDirectory(std::string path) {
  path = desktopNormalizePath(path);
  while (path.size() > 1 && path.back() == '/') path.pop_back();
  const size_t slash = path.find_last_of('/');
  if (slash == std::string::npos) return std::string();
  if (slash == 0) return "/";
  return path.substr(0, slash);
}

static std::string desktopCurrentDirectory() {
  char buffer[4096] = {0};
#if defined(_WIN32)
  if (::_getcwd(buffer, sizeof(buffer) - 1)) return desktopNormalizePath(buffer);
#else
  if (::getcwd(buffer, sizeof(buffer) - 1)) return desktopNormalizePath(buffer);
#endif
  return ".";
}

static bool desktopPathIsAbsolute(const std::string& path) {
  return (!path.empty() && path[0] == '/') || (path.size() >= 2 && path[1] == ':');
}

static std::string desktopExecutableDirectory(const char* argv0) {
  std::string path = desktopNormalizePath(argv0 ? argv0 : "");
  if (path.empty()) return desktopCurrentDirectory();
  if (!desktopPathIsAbsolute(path)) path = desktopCurrentDirectory() + "/" + path;
  const size_t slash = path.find_last_of('/');
  if (slash == std::string::npos) return desktopCurrentDirectory();
  if (slash == 0) return std::string("/");
  return path.substr(0, slash);
}

static bool desktopSdRootHasWebUi(const std::string& root) {
  if (root.empty()) return false;
  return desktopPathExists(root + "/webui/index.html") &&
         desktopPathExists(root + "/webui/styles.css") &&
         desktopPathExists(root + "/webui/app.js");
}

static std::string desktopResolveSdRoot(const char* argv0) {
  const char* configured = std::getenv("MMDVM_SDCARD_DIR");
  if (configured && configured[0]) return desktopNormalizePath(configured);

  std::vector<std::string> candidates;
  candidates.push_back("sdcard");
  candidates.push_back(desktopCurrentDirectory() + "/sdcard");

  std::string dir = desktopExecutableDirectory(argv0);
  for (int level = 0; !dir.empty() && level < 7; ++level) {
    candidates.push_back(dir + "/sdcard");
    const std::string parent = desktopParentDirectory(dir);
    if (parent.empty() || parent == dir) break;
    dir = parent;
  }

  for (const std::string& candidate : candidates) {
    if (desktopSdRootHasWebUi(candidate)) return candidate;
  }
  return "sdcard";
}

static void desktopConfigureSdRoot(const char* argv0) {
  const std::string root = desktopResolveSdRoot(argv0);
  SD.setRoot(root.c_str());
  SD_MMC.setRoot(root.c_str());
  desktopTrace("[DESKTOP] SD root: %s\n", root.c_str());
  if (!desktopSdRootHasWebUi(root)) {
    desktopTrace("[DESKTOP][WARN] WebUI files not found at %s/webui. Set MMDVM_SDCARD_DIR or copy the sdcard folder beside the executable/project.\n", root.c_str());
  }
}

static void desktopSignalHandler(int sig) {
  desktopTrace("[DESKTOP][FATAL] signal %d caught. Emergency exit without SDL shutdown.\n", sig);
#if defined(_WIN32)
  ::ExitProcess((UINT)(128 + sig));
#else
  std::_Exit(128 + sig);
#endif
}

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;

  desktopInitLog();
  desktopConfigureSdRoot((argc > 0 && argv) ? argv[0] : nullptr);
  desktopTrace("[DESKTOP] process started.\n");
#if defined(_WIN32)
  desktopTrace("[DESKTOP] platform: Windows/MinGW.\n");
#else
  desktopTrace("[DESKTOP] platform: Linux/Unix.\n");
#endif

  std::signal(SIGSEGV, desktopSignalHandler);
  std::signal(SIGABRT, desktopSignalHandler);
  std::signal(SIGFPE,  desktopSignalHandler);
  std::signal(SIGILL,  desktopSignalHandler);
#if !defined(_WIN32)
  std::signal(SIGTERM, desktopSignalHandler);
  std::signal(SIGINT,  desktopSignalHandler);
#endif

  try {
    desktopTrace("[DESKTOP] calling setup().\n");
    setup();
    desktopTrace("[DESKTOP] setup() complete; entering desktop main loop. Close the SDL window to exit.\n");
    unsigned long lastHeartbeat = millis();
    unsigned long lastSafeLog = millis();
    unsigned long lastLoopTrace = 0;
    unsigned int safeDrawCount = 0;
    bool usedSafeDesktopLoop = false;
    desktopTrace("[DESKTOP] main: timers initialized.\n");
#if defined(_WIN32)
    if (!desktopSdlEventPollingEnabled()) {
      desktopTrace("[DESKTOP] main: SDL event polling disabled on Windows; native Win32 mouse pump is active. Close the window or press Ctrl+C to exit.\n");
    } else {
      desktopTrace("[DESKTOP] main: SDL mouse/touch event polling enabled.\n");
    }
#endif
    desktopTrace("[DESKTOP] main: entering while loop.\n");

#if defined(_WIN32) && DISPLAY_BACKEND_IS_DESKTOP
    const char* holdEnv = std::getenv("MMDVM_DESKTOP_HOLD_LOOP");
    const bool holdLoop = holdEnv && std::strcmp(holdEnv, "1") == 0;
    if (holdLoop) {
      desktopTrace("[DESKTOP] main: Windows hold loop active by MMDVM_DESKTOP_HOLD_LOOP=1.\n");
      desktopTrace("[DESKTOP] main: press Ctrl+C in this terminal to exit.\n");
      unsigned long tick = 0;
      for (;;) {
        if (!desktopWin32PumpMessagesNoSDL()) {
          desktopTrace("[DESKTOP] main: native window close requested. Exiting hold loop.\n");
          break;
        }
        ++tick;
        if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] heartbeat: running.\n");
        if (desktopVerboseTraceEnabled() && (tick % 5UL) == 0UL) desktopTrace("[DESKTOP] main: desktop display hold mode is idle.\n");
        for (int i = 0; i < 10; ++i) {
          if (!desktopWin32PumpMessagesNoSDL()) break;
          desktopSleepMs(100);
        }
      }
      desktopTrace("[DESKTOP] main: hold loop ended; exiting normally.\n");
      shutdownDesktopTrafficTask();
      desktopShutdown();
      return 0;
    }
    desktopTrace("[DESKTOP] main: desktop UI loop enabled; mouse and touchscreen map to the 800x480 UI. Fullscreen is the default.\n");
    desktopTrace("[DESKTOP] main: network polling is enabled by default; set MMDVM_DESKTOP_NETWORK=0 for UI-only mode.\n");
#endif

    while (desktopRunning()) {
#if DISPLAY_BACKEND_IS_DESKTOP
      desktopPollEventsOnly();
      if (desktopConsumeWindowRedrawRequest()) {
        requestRedraw();
        if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP][VIDEO] window changed; full UI redraw requested.\n");
      }
#endif
#if DISPLAY_BACKEND_IS_DESKTOP
      if (setupRequired || apModeActive) {
        usedSafeDesktopLoop = true;
        desktopPollEventsOnly();

        if (uiDirty || footerDirty || headerClockDirty || scrollingTextDirty) {
          if (desktopVerboseTraceEnabled() && safeDrawCount < 3) desktopTrace("[DESKTOP] main: safe redraw requested.\n");
          ++safeDrawCount;
          if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] main: redraw enter.\n");
          drawDesktopBootReadyPage();
          if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] main: redraw leave.\n");
          uiDirty = false;
          footerDirty = false;
          headerClockDirty = false;
          scrollingTextDirty = false;
        }
        if (millis() - lastSafeLog >= 5000UL) {
          lastSafeLog = millis();
          if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] main: safe setup/AP loop active.\n");
        }
        handleWebClientSafely();
        if (millis() - lastHeartbeat >= 1000UL) {
          lastHeartbeat = millis();
          if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] heartbeat: running.\n");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        continue;
      }
#endif
      if (usedSafeDesktopLoop || millis() - lastLoopTrace >= 1000UL) {
        usedSafeDesktopLoop = false;
        lastLoopTrace = millis();
        if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] main: calling Arduino loop().\n");
      }
      static bool firstFirmwareLoopReturned = false;
      loop();
      if (!firstFirmwareLoopReturned) {
        firstFirmwareLoopReturned = true;
        desktopTrace("[DESKTOP] main: first loop() returned.\n");
      }
      if (millis() - lastHeartbeat >= 1000UL) {
        lastHeartbeat = millis();
        if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] heartbeat: running.\n");
      }
      desktopSleepMs(10);
    }
    desktopTrace("[DESKTOP] window closed; exiting normally.\n");
    shutdownDesktopTrafficTask();
    desktopShutdown();
    return 0;
  } catch (const std::exception& e) {
    desktopTrace("[DESKTOP][FATAL] exception: %s\n", e.what());
  } catch (...) {
    desktopTrace("[DESKTOP][FATAL] unknown exception.\n");
  }
  shutdownDesktopTrafficTask();
  desktopShutdown();
  return 1;
}
