#pragma once

#ifndef USE_DESKTOP
#error "desktop.h is only for USE_DESKTOP builds"
#endif

#ifndef _WIN32
  #include <unistd.h>
#endif

#if defined(_WIN32) && defined(__MINGW32__)
extern "C" {
  typedef void (*__desktop_quick_exit_handler_t)(void);
  int at_quick_exit(__desktop_quick_exit_handler_t);
  void quick_exit(int);
  struct timespec;
  int timespec_get(struct timespec*, int);
}
#endif

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED 1
#endif
#if defined(_WIN32)
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <wininet.h>
#endif
#include <SDL2/SDL.h>
#include <zlib.h>
#if defined(_WIN32)
  #include <SDL2/SDL_syswm.h>
#endif
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <mutex>
#include <sstream>
#include <utility>
#include <cerrno>
#include <cctype>
#include <climits>
#include <sys/stat.h>
#if !defined(_WIN32)
  #include <dirent.h>
  #include <fcntl.h>
  #include <sys/socket.h>
  #include <sys/ioctl.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <arpa/inet.h>
  #include <netdb.h>
#endif
#if defined(_WIN32)
  #include <direct.h>
#endif
#include <string>
#include <thread>
#include <vector>

#define DESKTOP_SCREEN_W 800
#define DESKTOP_SCREEN_H 480

inline bool desktopTraceEnabled() {
  const char* v = std::getenv("MMDVM_DESKTOP_TRACE");
  return !v || std::strcmp(v, "0") != 0;
}

inline bool desktopVerboseTraceEnabled() {
  const char* v = std::getenv("MMDVM_DESKTOP_VERBOSE");
  return v && std::strcmp(v, "1") == 0;
}

inline bool desktopHttpTraceEnabled() {
  const char* v = std::getenv("MMDVM_DESKTOP_HTTP_TRACE");
  return v && std::strcmp(v, "1") == 0;
}

inline FILE*& desktopLogFile() {
  static FILE* f = nullptr;
  return f;
}

inline void desktopInitLog() {
  FILE*& f = desktopLogFile();
  if (!f) {
    f = std::fopen("desktop.log", "ab");
    if (f) {
      std::fprintf(f, "\n--- MMDVM desktop run ---\n");
      std::fflush(f);
    }
  }
}

inline void desktopLogRaw(const char* data, size_t len) {
  if (!data || len == 0) return;
  desktopInitLog();
  if (desktopLogFile()) {
    std::fwrite(data, 1, len, desktopLogFile());
    std::fflush(desktopLogFile());
  }
}

inline void desktopTrace(const char* fmt, ...) {
  if (!desktopTraceEnabled() || !fmt) return;
  char buf[2048];
  va_list ap;
  va_start(ap, fmt);
  int n = std::vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  if (n <= 0) return;
  size_t len = (n < (int)sizeof(buf)) ? (size_t)n : std::strlen(buf);
  std::fwrite(buf, 1, len, stdout);
  std::fflush(stdout);
  desktopLogRaw(buf, len);
}

#ifndef HIGH
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#endif

#ifndef HEX
#define HEX 16
#define DEC 10
#endif

#ifndef FILE_READ
#define FILE_READ "rb"
#define FILE_WRITE "wb"
#define FILE_APPEND "ab"
#endif

#ifndef HTTP_GET
#define HTTP_GET 0
#define HTTP_POST 1
#endif
#ifndef HTTP_CODE_OK
#define HTTP_CODE_OK 200
#endif
#ifndef HTTP_CODE_NO_CONTENT
#define HTTP_CODE_NO_CONTENT 204
#endif

#ifndef WL_CONNECTED
#define WL_CONNECTED 3
#define WL_DISCONNECTED 6
typedef int wl_status_t;
#endif

#ifndef WIFI_STA
#define WIFI_STA 1
#define WIFI_AP 2
#define WIFI_AP_STA 3
#endif

#ifndef UPDATE_SIZE_UNKNOWN
#define UPDATE_SIZE_UNKNOWN 0xffffffffu
#endif

#define UPDATE_ERROR_OK 0
#define UPDATE_ERROR_WRITE 1
#define UPDATE_ERROR_ERASE 2
#define UPDATE_ERROR_READ 3
#define UPDATE_ERROR_SPACE 4
#define UPDATE_ERROR_SIZE 5
#define UPDATE_ERROR_STREAM 6
#define UPDATE_ERROR_MD5 7
#define UPDATE_ERROR_MAGIC_BYTE 8
#define UPDATE_ERROR_ACTIVATE 9
#define UPDATE_ERROR_NO_PARTITION 10
#define UPDATE_ERROR_BAD_ARGUMENT 11
#define UPDATE_ERROR_ABORT 12

#ifndef PNG_SUCCESS
#define PNG_SUCCESS 0
#define PNG_RGB565_BIG_ENDIAN 1
#endif

#define FSPI 0
#define HSPI 1
#define VSPI 2

#define pdTRUE true
#define portMAX_DELAY 0xffffffffu
#define pdMS_TO_TICKS(ms) (ms)
struct DesktopRecursiveMutex {
  std::recursive_timed_mutex value;
};
typedef DesktopRecursiveMutex* SemaphoreHandle_t;
inline SemaphoreHandle_t xSemaphoreCreateRecursiveMutex() {
  return new (std::nothrow) DesktopRecursiveMutex();
}
typedef void* TaskHandle_t;
typedef int BaseType_t;
#ifndef pdPASS
#define pdPASS 1
#endif
inline void vTaskDelete(TaskHandle_t) {}
inline BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char*, uint32_t, void*, uint32_t, TaskHandle_t* handle, int) { if (handle) *handle = nullptr; return 0; }
inline bool xSemaphoreTakeRecursive(SemaphoreHandle_t handle, uint32_t timeoutMs) {
  if (!handle) return false;
  if (timeoutMs == portMAX_DELAY) {
    handle->value.lock();
    return true;
  }
  if (timeoutMs == 0) return handle->value.try_lock();
  return handle->value.try_lock_for(std::chrono::milliseconds(timeoutMs));
}
inline void xSemaphoreGiveRecursive(SemaphoreHandle_t handle) {
  if (handle) handle->value.unlock();
}

template <typename A, typename B> static inline auto min(A a, B b) -> typename std::common_type<A, B>::type { using R = typename std::common_type<A, B>::type; return ((R)a < (R)b) ? (R)a : (R)b; }
template <typename A, typename B> static inline auto max(A a, B b) -> typename std::common_type<A, B>::type { using R = typename std::common_type<A, B>::type; return ((R)a > (R)b) ? (R)a : (R)b; }
template <typename T, typename A, typename B> static inline auto constrain(T x, A a, B b) -> typename std::common_type<T, A, B>::type { using R = typename std::common_type<T, A, B>::type; R rx=(R)x, ra=(R)a, rb=(R)b; return rx < ra ? ra : (rx > rb ? rb : rx); }
#ifndef PI
#define PI 3.14159265358979323846
#endif
static inline bool isDigit(char c) { return std::isdigit((unsigned char)c) != 0; }
static inline bool isAlpha(char c) { return std::isalpha((unsigned char)c) != 0; }
static inline bool isSpace(char c) { return std::isspace((unsigned char)c) != 0; }
static inline long map(long x, long in_min, long in_max, long out_min, long out_max) {
  if (in_max == in_min) return out_min;
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

class String {
  std::string s_;
public:
  String() = default;
  String(const char* s) : s_(s ? s : "") {}
  String(const char* s, size_t len) : s_(s ? std::string(s, len) : std::string()) {}
  String(char* s) : s_(s ? s : "") {}
  String(const std::string& s) : s_(s) {}
  String(char c) : s_(1, c) {}
  String(unsigned char v, int base = DEC) { *this = fromUnsigned(v, base); }
  String(int v, int base = DEC) { *this = fromSigned(v, base); }
  String(unsigned int v, int base = DEC) { *this = fromUnsigned(v, base); }
  String(long v, int base = DEC) { *this = fromSigned(v, base); }
  String(unsigned long v, int base = DEC) { *this = fromUnsigned(v, base); }
  String(long long v, int base = DEC) { *this = fromSigned(v, base); }
  String(unsigned long long v, int base = DEC) { *this = fromUnsigned(v, base); }
  String(float v, int decimals = 2) { char buf[64]; if (decimals < 0) decimals = 2; if (decimals > 9) decimals = 9; std::snprintf(buf, sizeof(buf), "%.*f", decimals, (double)v); s_ = buf; }
  String(double v, int decimals = 2) { char buf[64]; if (decimals < 0) decimals = 2; if (decimals > 9) decimals = 9; std::snprintf(buf, sizeof(buf), "%.*f", decimals, v); s_ = buf; }

  static String fromUnsigned(unsigned long long value, int base) {
    if (base == HEX) {
      char buf[32]; std::snprintf(buf, sizeof(buf), "%llX", value); return String(buf);
    }
    return String(std::to_string(value));
  }
  static String fromSigned(long long value, int base) {
    if (base == HEX) return fromUnsigned(static_cast<unsigned long long>(value), base);
    return String(std::to_string(value));
  }

  const char* c_str() const { return s_.c_str(); }
  operator const char*() const { return s_.c_str(); }
  operator std::string() const { return s_; }
  size_t length() const { return s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  void reserve(size_t n) { s_.reserve(n); }
  char charAt(size_t i) const { return i < s_.size() ? s_[i] : '\0'; }
  void setCharAt(size_t i, char c) { if (i < s_.size()) s_[i] = c; }
  char operator[](size_t i) const { return charAt(i); }
  char operator[](int i) const { return i < 0 ? '\0' : charAt((size_t)i); }
  char operator[](long i) const { return i < 0 ? '\0' : charAt((size_t)i); }

  String substring(int start) const { return substring(start, (int)s_.size()); }
  String substring(int start, int end) const {
    if (start < 0) start = 0;
    if (end < start) end = start;
    if ((size_t)start > s_.size()) return String("");
    if ((size_t)end > s_.size()) end = (int)s_.size();
    return String(s_.substr(start, end - start));
  }
  int indexOf(char c, int fromIndex = 0) const {
    if (fromIndex < 0) fromIndex = 0;
    auto p = s_.find(c, (size_t)fromIndex);
    return p == std::string::npos ? -1 : (int)p;
  }
  int indexOf(const char* needle, int fromIndex = 0) const {
    if (!needle) return -1;
    if (fromIndex < 0) fromIndex = 0;
    auto p = s_.find(needle, (size_t)fromIndex);
    return p == std::string::npos ? -1 : (int)p;
  }
  int indexOf(const String& needle, int fromIndex = 0) const { return indexOf(needle.c_str(), fromIndex); }
  int lastIndexOf(char c) const { auto p=s_.rfind(c); return p==std::string::npos?-1:(int)p; }
  int lastIndexOf(char c, int fromIndex) const { size_t pos = fromIndex < 0 ? std::string::npos : (size_t)fromIndex; auto p=s_.rfind(c, pos); return p==std::string::npos?-1:(int)p; }
  int lastIndexOf(const char* needle) const { auto p=s_.rfind(needle?needle:""); return p==std::string::npos?-1:(int)p; }
  int lastIndexOf(const char* needle, int fromIndex) const { size_t pos = fromIndex < 0 ? std::string::npos : (size_t)fromIndex; auto p=s_.rfind(needle?needle:"", pos); return p==std::string::npos?-1:(int)p; }
  bool startsWith(const char* prefix) const { if (!prefix) return false; size_t n=std::strlen(prefix); return s_.size()>=n && s_.compare(0,n,prefix)==0; }
  bool startsWith(const String& prefix) const { return startsWith(prefix.c_str()); }
  bool endsWith(const char* suffix) const { if (!suffix) return false; size_t n=std::strlen(suffix); return s_.size()>=n && s_.compare(s_.size()-n,n,suffix)==0; }
  bool endsWith(const String& suffix) const { return endsWith(suffix.c_str()); }
  void replace(const String& from, const String& to) {
    if (!from.length()) return;
    size_t pos = 0;
    while ((pos = s_.find(from.s_, pos)) != std::string::npos) { s_.replace(pos, from.length(), to.s_); pos += to.length(); }
  }
  void replace(const char* from, const char* to) { replace(String(from), String(to)); }
  void replace(const char* from, const String& to) { replace(String(from), to); }
  void replace(const String& from, const char* to) { replace(from, String(to)); }
  void remove(int index) { if (index >= 0 && (size_t)index < s_.size()) s_.erase(index); }
  void remove(int index, int count) { if (index >= 0 && count > 0 && (size_t)index < s_.size()) s_.erase(index, count); }
  void trim() {
    size_t first = s_.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) { s_.clear(); return; }
    size_t last = s_.find_last_not_of(" \t\r\n");
    s_ = s_.substr(first, last - first + 1);
  }
  void toLowerCase() { std::transform(s_.begin(), s_.end(), s_.begin(), [](unsigned char c){ return (char)std::tolower(c); }); }
  void toUpperCase() { std::transform(s_.begin(), s_.end(), s_.begin(), [](unsigned char c){ return (char)std::toupper(c); }); }
  int compareTo(const String& other) const { return s_.compare(other.s_); }
  bool equalsIgnoreCase(const String& other) const {
    if (s_.size() != other.s_.size()) return false;
    for (size_t i=0;i<s_.size();++i) if (std::tolower((unsigned char)s_[i]) != std::tolower((unsigned char)other.s_[i])) return false;
    return true;
  }
  long toInt() const { try { return std::stol(s_); } catch (...) { return 0; } }
  float toFloat() const { try { return std::stof(s_); } catch (...) { return 0.0f; } }
  void toCharArray(char* buffer, unsigned int len) const { if (!buffer || !len) return; std::snprintf(buffer, len, "%s", c_str()); }

  String& operator=(const char* s) { s_ = s ? s : ""; return *this; }
  String& operator=(const std::string& s) { s_ = s; return *this; }
  String& operator+=(const String& rhs) { s_ += rhs.s_; return *this; }
  String& operator+=(const char* rhs) { s_ += rhs ? rhs : ""; return *this; }
  String& operator+=(char rhs) { s_ += rhs; return *this; }
  template <typename T> String& operator+=(T rhs) { s_ += String(rhs).s_; return *this; }

  friend String operator+(const String& a, const String& b) { return String(a.s_ + b.s_); }
  friend String operator+(const char* a, const String& b) { return String(a) + b; }
  friend String operator+(const String& a, const char* b) { return a + String(b); }
  friend String operator+(const String& a, char b) { return a + String(b); }
  friend String operator+(char a, const String& b) { return String(a) + b; }
  friend bool operator==(const String& a, const String& b) { return a.s_ == b.s_; }
  friend bool operator!=(const String& a, const String& b) { return !(a == b); }
  friend bool operator==(const String& a, const char* b) { return a.s_ == (b ? b : ""); }
  friend bool operator==(const char* a, const String& b) { return b == a; }
  friend bool operator!=(const String& a, const char* b) { return !(a == b); }
  friend bool operator!=(const char* a, const String& b) { return !(b == a); }
};

#include "desktop_json.h"

inline String JsonVariantConst::operator|(const String& fallback) const { return fallback; }

#if defined(_WIN32)
static inline struct tm* desktop_localtime_r(const time_t* timer, struct tm* result) {
  if (!timer || !result) return nullptr;
  struct tm* tmp = std::localtime(timer);
  if (!tmp) return nullptr;
  *result = *tmp;
  return result;
}
static inline struct tm* desktop_gmtime_r(const time_t* timer, struct tm* result) {
  if (!timer || !result) return nullptr;
  struct tm* tmp = std::gmtime(timer);
  if (!tmp) return nullptr;
  *result = *tmp;
  return result;
}
#define localtime_r desktop_localtime_r
#define gmtime_r desktop_gmtime_r

static inline size_t strlcpy(char* dst, const char* src, size_t dstsize) {
  const char* s = src ? src : "";
  size_t len = std::strlen(s);
  if (dst && dstsize) {
    size_t n = (len >= dstsize) ? (dstsize - 1) : len;
    std::memcpy(dst, s, n);
    dst[n] = '\0';
  }
  return len;
}
#endif

class Print {
public:
  virtual ~Print() = default;
  virtual size_t write(uint8_t b) { (void)b; return 1; }
  virtual size_t write(const uint8_t* buffer, size_t size) { size_t n=0; for (size_t i=0;i<size;i++) n += write(buffer[i]); return n; }
  size_t write(const char* s) { return s ? write(reinterpret_cast<const uint8_t*>(s), std::strlen(s)) : 0; }
  size_t print(const String& s) { return write(s.c_str()); }
  size_t print(const char* s) { return write(s); }
  size_t print(char c) { return write((uint8_t)c); }
  template <typename T> size_t print(T value) { String s(value); return print(s); }
  size_t println() { return write("\n"); }
  template <typename T> size_t println(T value) { size_t n=print(value); n += println(); return n; }
  int printf(const char* fmt, ...) {
    char buf[1024]; va_list ap; va_start(ap, fmt); int n=std::vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap); if (n > 0) write(buf); return n;
  }
};

class Stream : public Print {
public:
  virtual int available() { return 0; }
  virtual int read() { return -1; }
  virtual size_t readBytes(uint8_t* buffer, size_t length) {
    size_t n=0; while (n<length && available()>0) { int c=read(); if (c<0) break; buffer[n++]=(uint8_t)c; } return n;
  }
};

class SerialClass : public Print {
public:
  void begin(unsigned long) { desktopInitLog(); }
  size_t write(uint8_t b) override {
    char c = (char)b;
    std::fputc(c, stdout);
    std::fflush(stdout);
    desktopLogRaw(&c, 1);
    return 1;
  }
  size_t write(const uint8_t* buffer, size_t size) override {
    if (size) {
      std::fwrite(buffer, 1, size, stdout);
      std::fflush(stdout);
      desktopLogRaw(reinterpret_cast<const char*>(buffer), size);
    }
    return size;
  }
};
inline SerialClass Serial;

#if defined(_WIN32)
inline unsigned long millis() {
  return (unsigned long)::GetTickCount();
}
#else
inline auto __desktopStartTime = std::chrono::steady_clock::now();
inline unsigned long millis() {
  auto diff = std::chrono::steady_clock::now() - __desktopStartTime;
  return (unsigned long)std::chrono::duration_cast<std::chrono::milliseconds>(diff).count();
}
#endif
inline void desktopPollEventsOnly();
inline void desktopSleepMs(unsigned long ms) {
#if defined(_WIN32)
  ::Sleep((DWORD)ms);
#else
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
#endif
}
inline void delay(unsigned long ms) {
#if defined(_WIN32)
  desktopSleepMs(ms);
#else
  unsigned long start = millis();
  while (millis() - start < ms) { desktopPollEventsOnly(); desktopSleepMs(1); }
#endif
}
inline long random(long maxValue) { return maxValue <= 0 ? 0 : std::rand() % maxValue; }
inline long random(long minValue, long maxValue) { return minValue + random(maxValue - minValue); }
inline void randomSeed(unsigned long seed) { std::srand(seed); }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline void analogWrite(int, int) {}
inline int digitalRead(int) { return HIGH; }
inline void ledcAttach(int, int, int) {}
inline void ledcSetup(int, int, int) {}
inline void ledcAttachPin(int, int) {}
inline void ledcWrite(int, int) {}
inline bool getLocalTime(struct tm* info, uint32_t = 0) { if (!info) return false; std::time_t t = std::time(nullptr); struct tm* lt = std::localtime(&t); if (!lt) return false; *info = *lt; return true; }
inline void configTzTime(const char*, const char*, const char*, const char*) {}

class IPAddress {
  String value_;
public:
  IPAddress(const char* v = "127.0.0.1") : value_(v) {}
  String toString() const { return value_; }
};

class WiFiClass {
  int status_ = WL_CONNECTED;
public:
  void persistent(bool) {}
  void mode(int) {}
  void disconnect(bool = false, bool = false) { status_ = WL_DISCONNECTED; }
  void setAutoReconnect(bool) {}
  void begin(const char*, const char*) { status_ = WL_CONNECTED; }
  int status() const { return status_; }
  long RSSI() const { return -42; }
  IPAddress localIP() const { return IPAddress("127.0.0.1"); }
  IPAddress softAPIP() const { return IPAddress("127.0.0.1"); }
  bool softAP(const char*, const char*) { return true; }
  void softAPdisconnect(bool = true) {}
  int scanNetworks(bool = false, bool = false) { return 1; }
  String SSID(int index) const { return index == 0 ? String("DESKTOP") : String(""); }
};
inline WiFiClass WiFi;

class WiFiClient : public Stream {
#if defined(_WIN32)
  using Socket = SOCKET;
  static constexpr Socket kInvalidSocket = INVALID_SOCKET;
#else
  using Socket = int;
  static constexpr Socket kInvalidSocket = -1;
#endif
  Socket sock_ = kInvalidSocket;
  unsigned long timeoutMs_ = 1000UL;

  static bool ensureSocketRuntime() {
#if defined(_WIN32)
    static bool initialized = false;
    static bool ok = false;
    if (!initialized) {
      WSADATA wsa;
      ok = (WSAStartup(MAKEWORD(2, 2), &wsa) == 0);
      initialized = true;
    }
    return ok;
#else
    return true;
#endif
  }

  static void closeSocket(Socket s) {
    if (s == kInvalidSocket) return;
#if defined(_WIN32)
    ::closesocket(s);
#else
    ::close(s);
#endif
  }

  static bool setNonBlocking(Socket s, bool enabled) {
#if defined(_WIN32)
    u_long mode = enabled ? 1UL : 0UL;
    return ::ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    int flags = ::fcntl(s, F_GETFL, 0);
    if (flags < 0) return false;
    if (enabled) flags |= O_NONBLOCK;
    else flags &= ~O_NONBLOCK;
    return ::fcntl(s, F_SETFL, flags) == 0;
#endif
  }

  static bool connectInProgress() {
#if defined(_WIN32)
    int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS || e == WSAEINVAL;
#else
    return errno == EINPROGRESS || errno == EWOULDBLOCK;
#endif
  }

  static bool wouldBlock() {
#if defined(_WIN32)
    int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
  }

  static bool waitForConnect(Socket s, unsigned long timeoutMs) {
    fd_set wfds;
    fd_set efds;
    FD_ZERO(&wfds);
    FD_ZERO(&efds);
    FD_SET(s, &wfds);
    FD_SET(s, &efds);
    struct timeval tv;
    tv.tv_sec = (long)(timeoutMs / 1000UL);
    tv.tv_usec = (long)((timeoutMs % 1000UL) * 1000UL);
#if defined(_WIN32)
    int rc = ::select(0, nullptr, &wfds, &efds, &tv);
#else
    int rc = ::select(s + 1, nullptr, &wfds, &efds, &tv);
#endif
    if (rc <= 0 || FD_ISSET(s, &efds)) return false;
    int err = 0;
#if defined(_WIN32)
    int len = sizeof(err);
    if (::getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &len) != 0) return false;
#else
    socklen_t len = sizeof(err);
    if (::getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len) != 0) return false;
#endif
    return err == 0;
  }

  void applyTimeouts() {
    if (sock_ == kInvalidSocket) return;
#if defined(_WIN32)
    DWORD t = (DWORD)timeoutMs_;
    ::setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&t), sizeof(t));
    ::setsockopt(sock_, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&t), sizeof(t));
#else
    struct timeval tv;
    tv.tv_sec = (time_t)(timeoutMs_ / 1000UL);
    tv.tv_usec = (suseconds_t)((timeoutMs_ % 1000UL) * 1000UL);
    ::setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(sock_, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
  }

  bool socketLooksAlive() {
    if (sock_ == kInvalidSocket) return false;
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(sock_, &rfds);
    struct timeval tv{0, 0};
#if defined(_WIN32)
    int rc = ::select(0, &rfds, nullptr, nullptr, &tv);
#else
    int rc = ::select(sock_ + 1, &rfds, nullptr, nullptr, &tv);
#endif
    if (rc < 0) { stop(); return false; }
    if (rc == 0 || !FD_ISSET(sock_, &rfds)) return true;
    char c = 0;
#if defined(_WIN32)
    int n = ::recv(sock_, &c, 1, MSG_PEEK);
#else
    ssize_t n = ::recv(sock_, &c, 1, MSG_PEEK);
#endif
    if (n == 0) { stop(); return false; }
    if (n < 0 && !wouldBlock()) { stop(); return false; }
    return true;
  }

public:
  WiFiClient() = default;
  ~WiFiClient() override { stop(); }
  WiFiClient(const WiFiClient&) = delete;
  WiFiClient& operator=(const WiFiClient&) = delete;

  bool connect(const char* host, uint16_t port, int32_t timeoutMs = 0) {
    stop();
    if (!host || !*host || port == 0 || !ensureSocketRuntime()) return false;
    unsigned long connectTimeout = timeoutMs > 0 ? (unsigned long)timeoutMs : timeoutMs_;

    char portText[16];
    std::snprintf(portText, sizeof(portText), "%u", (unsigned)port);
    struct addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    struct addrinfo* result = nullptr;
    if (::getaddrinfo(host, portText, &hints, &result) != 0 || !result) return false;

    bool ok = false;
    for (struct addrinfo* ai = result; ai; ai = ai->ai_next) {
      Socket s = ::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
      if (s == kInvalidSocket) continue;
      setNonBlocking(s, true);
#if defined(_WIN32)
      int rc = ::connect(s, ai->ai_addr, (int)ai->ai_addrlen);
#else
      int rc = ::connect(s, ai->ai_addr, ai->ai_addrlen);
#endif
      if (rc == 0 || (connectInProgress() && waitForConnect(s, connectTimeout))) {
        setNonBlocking(s, false);
        sock_ = s;
        applyTimeouts();
        ok = true;
        break;
      }
      closeSocket(s);
    }
    ::freeaddrinfo(result);
    return ok;
  }

  bool connected() { return socketLooksAlive(); }

  int available() override {
    if (!socketLooksAlive()) return 0;
#if defined(_WIN32)
    u_long count = 0;
    if (::ioctlsocket(sock_, FIONREAD, &count) != 0) { stop(); return 0; }
    return count > (u_long)INT_MAX ? INT_MAX : (int)count;
#else
    int count = 0;
    if (::ioctl(sock_, FIONREAD, &count) != 0) { stop(); return 0; }
    return count;
#endif
  }

  int read() override {
    if (sock_ == kInvalidSocket) return -1;
    unsigned char c = 0;
#if defined(_WIN32)
    int n = ::recv(sock_, reinterpret_cast<char*>(&c), 1, 0);
#else
    ssize_t n = ::recv(sock_, &c, 1, 0);
#endif
    if (n == 1) return (int)c;
    if (n == 0) stop();
    else if (!wouldBlock()) stop();
    return -1;
  }

  size_t write(uint8_t b) override { return write(&b, 1); }

  size_t write(const uint8_t* buffer, size_t size) override {
    if (!buffer || size == 0 || !socketLooksAlive()) return 0;
    size_t sent = 0;
    while (sent < size) {
      size_t chunk = std::min<size_t>(size - sent, 32768U);
#if defined(_WIN32)
      int n = ::send(sock_, reinterpret_cast<const char*>(buffer + sent), (int)chunk, 0);
#else
      ssize_t n = ::send(sock_, buffer + sent, chunk, 0);
#endif
      if (n <= 0) {
        stop();
        break;
      }
      sent += (size_t)n;
    }
    return sent;
  }

  void stop() {
    if (sock_ != kInvalidSocket) closeSocket(sock_);
    sock_ = kInvalidSocket;
  }

  void setNoDelay(bool enabled) {
    if (sock_ == kInvalidSocket) return;
    int v = enabled ? 1 : 0;
#if defined(_WIN32)
    ::setsockopt(sock_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&v), sizeof(v));
#else
    ::setsockopt(sock_, IPPROTO_TCP, TCP_NODELAY, &v, sizeof(v));
#endif
  }

  void setTimeout(unsigned long timeoutMs) {
    timeoutMs_ = timeoutMs ? timeoutMs : 1UL;
    applyTimeouts();
  }
};
class WiFiClientSecure : public WiFiClient { public: void setInsecure() {} };

class MemoryStream : public Stream {
  std::string data_;
  size_t pos_ = 0;
public:
  void setData(const std::string& s) { data_ = s; pos_ = 0; }
  int available() override { return (int)(data_.size() - pos_); }
  int read() override { return pos_ < data_.size() ? (unsigned char)data_[pos_++] : -1; }
  size_t readBytes(uint8_t* buffer, size_t length) override {
    size_t n = std::min(length, data_.size() - pos_);
    if (n) { std::memcpy(buffer, data_.data() + pos_, n); pos_ += n; }
    return n;
  }
};

static inline std::string desktopNormalizePath(std::string p) {
  for (char& c : p) if (c == '\\') c = '/';
  return p;
}

static inline bool desktopPathExists(const std::string& path) {
  struct stat st;
  return ::stat(path.c_str(), &st) == 0;
}

static inline bool desktopPathIsDirectory(const std::string& path) {
  struct stat st;
  if (::stat(path.c_str(), &st) != 0) return false;
#if defined(_WIN32)
  return (st.st_mode & _S_IFDIR) != 0;
#else
  return S_ISDIR(st.st_mode);
#endif
}

static inline std::string desktopBaseName(const std::string& rawPath) {
  std::string p = desktopNormalizePath(rawPath);
  while (p.size() > 1 && p.back() == '/') p.pop_back();
  size_t pos = p.find_last_of('/');
  if (pos == std::string::npos) return p;
  return p.substr(pos + 1);
}

static inline std::vector<std::string> desktopListDirectory(const std::string& rawPath) {
  std::vector<std::string> out;
  std::string path = desktopNormalizePath(rawPath);
  while (path.size() > 1 && path.back() == '/') path.pop_back();
#if defined(_WIN32)
  std::string pattern = path + "/*";
  WIN32_FIND_DATAA fd;
  HANDLE h = FindFirstFileA(pattern.c_str(), &fd);
  if (h != INVALID_HANDLE_VALUE) {
    do {
      const char* name = fd.cFileName;
      if (!name || std::strcmp(name, ".") == 0 || std::strcmp(name, "..") == 0) continue;
      out.push_back(path + "/" + name);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
  }
#else
  DIR* d = ::opendir(path.c_str());
  if (d) {
    while (dirent* ent = ::readdir(d)) {
      const char* name = ent->d_name;
      if (!name || std::strcmp(name, ".") == 0 || std::strcmp(name, "..") == 0) continue;
      out.push_back(path + "/" + name);
    }
    ::closedir(d);
  }
#endif
  std::sort(out.begin(), out.end());
  return out;
}

static inline bool desktopRemovePath(const std::string& rawPath) {
  std::string path = desktopNormalizePath(rawPath);
  if (desktopPathIsDirectory(path)) {
#if defined(_WIN32)
    return ::_rmdir(path.c_str()) == 0 || !desktopPathExists(path);
#else
    return ::rmdir(path.c_str()) == 0 || !desktopPathExists(path);
#endif
  }
  return std::remove(path.c_str()) == 0 || !desktopPathExists(path);
}

static inline bool desktopMkdirOne(const std::string& path) {
  if (path.empty() || desktopPathExists(path)) return true;
#if defined(_WIN32)
  return ::_mkdir(path.c_str()) == 0 || errno == EEXIST;
#else
  return ::mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
#endif
}

static inline bool desktopCreateDirs(const std::string& rawPath) {
  std::string path = desktopNormalizePath(rawPath);
  if (path.empty()) return true;
  std::string current;
  size_t i = 0;
  if (path.size() >= 2 && path[1] == ':') { current = path.substr(0, 2); i = 2; }
  for (; i < path.size(); ++i) {
    char c = path[i];
    current.push_back(c);
    if (c == '/') desktopMkdirOne(current);
  }
  return desktopMkdirOne(current);
}

static inline bool desktopCreateParentDirs(const std::string& rawPath) {
  std::string path = desktopNormalizePath(rawPath);
  size_t pos = path.find_last_of('/');
  if (pos == std::string::npos) return true;
  return desktopCreateDirs(path.substr(0, pos));
}

static inline std::string desktopReadWholeFile(const std::string& path, bool* ok = nullptr) {
  if (ok) *ok = false;
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return std::string();
  std::fseek(f, 0, SEEK_END);
  long n = std::ftell(f);
  if (n < 0) n = 0;
  std::fseek(f, 0, SEEK_SET);
  std::string out;
  out.resize((size_t)n);
  if (n > 0) {
    size_t got = std::fread(&out[0], 1, (size_t)n, f);
    out.resize(got);
  }
  std::fclose(f);
  if (ok) *ok = true;
  return out;
}


static inline std::string desktopShellQuote(const std::string& in) {
#if defined(_WIN32)
  std::string out = "\"";
  for (char c : in) {
    if (c == '"') out += "\\\"";
    else out += c;
  }
  out += "\"";
  return out;
#else
  std::string out = "'";
  for (char c : in) {
    if (c == '\'') out += "'\\''";
    else out += c;
  }
  out += "'";
  return out;
#endif
}

static inline std::string desktopHttpStatusMarker() { return "\n__MMDVM_HTTP_CODE__:"; }

#if !defined(_WIN32)
static inline bool desktopHttpGetWithCurlCommand(const std::string& url,
                                                 const std::string& headers,
                                                 const std::string& userAgent,
                                                 int timeoutMs,
                                                 std::string& bodyOut,
                                                 int& codeOut,
                                                 std::string& errorOut, const std::string* form) {
  bodyOut.clear();
  codeOut = 0;
  errorOut.clear();
  int timeoutSec = timeoutMs > 0 ? ((timeoutMs + 999) / 1000) : 15;
  if (timeoutSec < 1) timeoutSec = 1;
  std::string cmd = form ? "curl -q -g --proto '=http,https' --data-raw " + desktopShellQuote(*form) : "curl -L";
  cmd += " -k -sS --connect-timeout 5 --max-time " + std::to_string(timeoutSec) +
                    " -A " + desktopShellQuote(userAgent.empty() ? "MMDVM-Display-Desktop" : userAgent);
  if (!headers.empty()) {
    size_t pos = 0;
    while (pos <= headers.size()) {
      size_t nl = headers.find('\n', pos);
      std::string line = headers.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
      while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
      if (!line.empty()) cmd += " -H " + desktopShellQuote(line);
      if (nl == std::string::npos) break;
      pos = nl + 1;
    }
  }
  cmd += " -w " + desktopShellQuote(desktopHttpStatusMarker() + "%{http_code}\\n") + " " + desktopShellQuote(url);
  FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) { errorOut = "popen(curl) failed"; return false; }
  char buf[4096];
  while (true) {
    size_t n = std::fread(buf, 1, sizeof(buf), pipe);
    if (n) bodyOut.append(buf, n);
    if (n < sizeof(buf)) {
      if (std::feof(pipe)) break;
      if (std::ferror(pipe)) { errorOut = "curl pipe read failed"; break; }
    }
  }
  int rc = pclose(pipe);
  (void)rc;
  std::string marker = desktopHttpStatusMarker();
  size_t p = bodyOut.rfind(marker);
  if (p != std::string::npos) {
    std::string codeText = bodyOut.substr(p + marker.size());
    codeOut = std::atoi(codeText.c_str());
    bodyOut.erase(p);
    while (!bodyOut.empty() && (bodyOut.back() == '\r' || bodyOut.back() == '\n')) bodyOut.pop_back();
  }
  return codeOut >= 100 && codeOut < 600;
}
#endif

#if defined(_WIN32)
static inline bool desktopHttpGetWithWinInet(const std::string& url,
                                             const std::string& headers,
                                             const std::string& userAgent,
                                             int connectTimeoutMs,
                                             int readTimeoutMs,
                                             std::string& bodyOut,
                                             int& codeOut,
                                             std::string& errorOut, const std::string* form) {
  bodyOut.clear();
  codeOut = 0;
  errorOut.clear();

  HINTERNET hInternet = InternetOpenA(userAgent.empty() ? "MMDVM-Display-Desktop" : userAgent.c_str(),
                                      INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
  if (!hInternet) { errorOut = "InternetOpen failed"; return false; }

  DWORD connectTimeout = connectTimeoutMs > 0 ? (DWORD)connectTimeoutMs : 5000;
  DWORD readTimeout = readTimeoutMs > 0 ? (DWORD)readTimeoutMs : 15000;
  InternetSetOptionA(hInternet, INTERNET_OPTION_CONNECT_TIMEOUT, &connectTimeout, sizeof(connectTimeout));
  InternetSetOptionA(hInternet, INTERNET_OPTION_RECEIVE_TIMEOUT, &readTimeout, sizeof(readTimeout));
  InternetSetOptionA(hInternet, INTERNET_OPTION_SEND_TIMEOUT, &readTimeout, sizeof(readTimeout));

  DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_UI | INTERNET_FLAG_PRAGMA_NOCACHE;
  std::string lower = url;
  std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c){ return (char)std::tolower(c); });
  if (lower.rfind("https://", 0) == 0) {
    flags |= INTERNET_FLAG_SECURE | INTERNET_FLAG_IGNORE_CERT_CN_INVALID | INTERNET_FLAG_IGNORE_CERT_DATE_INVALID;
  }

  HINTERNET connection = nullptr;
  HINTERNET hUrl = nullptr;
  if (form) {
    URL_COMPONENTSA parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = 1;
    if (InternetCrackUrlA(url.c_str(), 0, 0, &parts)) {
      std::string host(parts.lpszHostName, parts.dwHostNameLength);
      std::string path(parts.lpszUrlPath, parts.dwUrlPathLength);
      if (parts.dwExtraInfoLength) path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
      connection = InternetConnectA(hInternet, host.c_str(), parts.nPort, nullptr, nullptr, INTERNET_SERVICE_HTTP, 0, 0);
      if (connection) hUrl = HttpOpenRequestA(connection, "POST", path.c_str(), nullptr, nullptr,
          nullptr, flags | INTERNET_FLAG_NO_AUTO_REDIRECT | INTERNET_FLAG_NO_COOKIES, 0);
      if (hUrl && !HttpSendRequestA(hUrl, headers.c_str(), (DWORD)headers.size(),
                                  (void*)form->data(), (DWORD)form->size())) {
        InternetCloseHandle(hUrl);
        hUrl = nullptr;
      }
    }
  } else hUrl = InternetOpenUrlA(hInternet, url.c_str(), headers.empty() ? nullptr : headers.c_str(),
                                    headers.empty() ? 0 : (DWORD)headers.size(), flags, 0);
  if (!hUrl) {
    DWORD e = GetLastError();
    char tmp[128];
    std::snprintf(tmp, sizeof(tmp), "InternetOpenUrl failed (%lu)", (unsigned long)e);
    errorOut = tmp;
    if (connection) InternetCloseHandle(connection);
  InternetCloseHandle(hInternet);
    return false;
  }

  DWORD status = 0;
  DWORD statusLen = sizeof(status);
  if (HttpQueryInfoA(hUrl, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status, &statusLen, nullptr)) {
    codeOut = (int)status;
  }

  char buf[4096];
  DWORD got = 0;
  while (InternetReadFile(hUrl, buf, sizeof(buf), &got) && got > 0) {
    bodyOut.append(buf, got);
  }
  if (codeOut == 0 && !bodyOut.empty()) codeOut = 200;

  InternetCloseHandle(hUrl);
  if (connection) InternetCloseHandle(connection);
  InternetCloseHandle(hInternet);
  return codeOut >= 100 && codeOut < 600;
}
#endif

class HTTPClient {
  String url_;
  String body_;
  int code_ = 0;
  int connectTimeoutMs_ = 5000;
  int readTimeoutMs_ = 15000;
  String userAgent_ = "MMDVM-Display-Desktop";
  std::string headers_;
  MemoryStream stream_;
public:
  void setConnectTimeout(int ms) { connectTimeoutMs_ = ms; }
  void setTimeout(int ms) { readTimeoutMs_ = ms; }
  void useHTTP10(bool) {}
  void setReuse(bool) {}
  void setUserAgent(const String& ua) { if (ua.length()) userAgent_ = ua; }
  void addHeader(const String& key, const String& value) {
    if (!key.length()) return;
    headers_ += (std::string)key;
    headers_ += ": ";
    headers_ += (std::string)value;
    headers_ += "\r\n";
  }
  bool begin(WiFiClient&, const String& url) { url_ = url; return url_.length() > 0; }
  bool begin(WiFiClientSecure&, const String& url) { url_ = url; return url_.length() > 0; }
  int GET() { return request(nullptr); }
  int POST(const String& data) {
    std::string form = (std::string)data;
    return request(&form);
  }
  int request(const std::string* form) {
    body_ = "";
    code_ = 0;
    std::string u = (std::string)url_;
    if (form && u.rfind("http://", 0) && u.rfind("https://", 0)) return -1;
    if (u.rfind("file://", 0) == 0) {
      bool ok = false;
      body_ = desktopReadWholeFile(u.substr(7), &ok);
      code_ = ok ? 200 : 404;
      stream_.setData((std::string)body_);
      return code_;
    }

    std::string body;
    std::string err;
    bool got = false;
#if defined(_WIN32)
    got = desktopHttpGetWithWinInet(u, headers_, (std::string)userAgent_, connectTimeoutMs_, readTimeoutMs_, body, code_, err, form);
#else
    got = desktopHttpGetWithCurlCommand(u, headers_, (std::string)userAgent_, readTimeoutMs_, body, code_, err, form);
#endif
    if (!got) {
      if (code_ == 0) code_ = -2;
      desktopTrace("[DESKTOP][HTTP] failed: %s -> code %d %s\n", u.c_str(), code_, err.c_str());
    } else if (desktopHttpTraceEnabled() || desktopVerboseTraceEnabled()) {
      desktopTrace("[DESKTOP][HTTP] %s -> HTTP %d, %u bytes\n", u.c_str(), code_, (unsigned)body.size());
    }
    body_ = String(body);
    stream_.setData(body);
    return code_;
  }
  String getString() { return body_; }
  Stream* getStreamPtr() { stream_.setData((std::string)body_); return &stream_; }
  int getSize() const { return (int)body_.length(); }
  bool connected() { return stream_.available() > 0; }
  void end() {}
};

namespace fs {
class File : public Stream {
  FILE* f_ = nullptr;
  std::string path_;
  std::string name_;
  bool writeMode_ = false;
  bool dir_ = false;
  bool valid_ = false;
  std::vector<std::string> dirEntries_;
  size_t dirIndex_ = 0;

public:
  File() = default;
  File(const std::string& path, const char* mode) { open(path, mode); }
  ~File() { close(); }
  File(const File&) = delete;
  File& operator=(const File&) = delete;
  File(File&& other) noexcept { *this = std::move(other); }
  File& operator=(File&& other) noexcept {
    if (this != &other) {
      close();
      f_ = other.f_;
      path_ = std::move(other.path_);
      name_ = std::move(other.name_);
      writeMode_ = other.writeMode_;
      dir_ = other.dir_;
      valid_ = other.valid_;
      dirEntries_ = std::move(other.dirEntries_);
      dirIndex_ = other.dirIndex_;
      other.f_ = nullptr;
      other.writeMode_ = false;
      other.dir_ = false;
      other.valid_ = false;
      other.dirIndex_ = 0;
    }
    return *this;
  }

  bool open(const std::string& rawPath, const char* mode) {
    close();
    path_ = desktopNormalizePath(rawPath);
    name_ = desktopBaseName(path_);
    std::string m = mode ? mode : FILE_READ;
    writeMode_ = (m.find('w') != std::string::npos) || (m.find('a') != std::string::npos) || (m.find('+') != std::string::npos);
    if (!writeMode_ && desktopPathIsDirectory(path_)) {
      dir_ = true;
      valid_ = true;
      dirEntries_ = desktopListDirectory(path_);
      dirIndex_ = 0;
      return true;
    }
    if (writeMode_) desktopCreateParentDirs(path_);
    f_ = std::fopen(path_.c_str(), m.c_str());
    valid_ = (f_ != nullptr);
    dir_ = false;
    return valid_;
  }

  explicit operator bool() const { return valid_; }
  bool isDirectory() const { return valid_ && dir_; }
  const char* name() const { return name_.c_str(); }

  File openNextFile() {
    if (!isDirectory() || dirIndex_ >= dirEntries_.size()) return File();
    return File(dirEntries_[dirIndex_++], FILE_READ);
  }

  size_t write(uint8_t b) override { return f_ ? std::fwrite(&b, 1, 1, f_) : 0; }
  size_t write(const uint8_t* buffer, size_t size) override { return (f_ && buffer && size) ? std::fwrite(buffer, 1, size, f_) : 0; }

  int available() override {
    if (!f_) return 0;
    long cur = std::ftell(f_);
    if (cur < 0) return 0;
    std::fseek(f_, 0, SEEK_END);
    long end = std::ftell(f_);
    std::fseek(f_, cur, SEEK_SET);
    return (end >= cur) ? (int)(end - cur) : 0;
  }

  int read() override { if (!f_) return -1; int c = std::fgetc(f_); return c == EOF ? -1 : c; }
  size_t read(uint8_t* buffer, size_t len) { return (f_ && buffer && len) ? std::fread(buffer, 1, len, f_) : 0; }
  size_t readBytes(uint8_t* buffer, size_t len) override { return read(buffer, len); }
  size_t readBytes(char* buffer, size_t len) { return read(reinterpret_cast<uint8_t*>(buffer), len); }

  String readString() {
    std::string out;
    uint8_t buf[512];
    while (available() > 0) {
      size_t n = read(buf, sizeof(buf));
      if (!n) break;
      out.append(reinterpret_cast<const char*>(buf), n);
    }
    return String(out);
  }

  String readStringUntil(char delimiter) {
    std::string out;
    int c;
    while ((c = read()) >= 0) {
      if ((char)c == delimiter) break;
      out.push_back((char)c);
    }
    return String(out);
  }

  bool seek(uint32_t pos) { return f_ && std::fseek(f_, (long)pos, SEEK_SET) == 0; }
  uint32_t position() { if (!f_) return 0; long p = std::ftell(f_); return p < 0 ? 0u : (uint32_t)p; }
  size_t size() {
    if (dir_) return 0;
    if (!f_) return 0;
    long cur = std::ftell(f_);
    std::fseek(f_, 0, SEEK_END);
    long end = std::ftell(f_);
    std::fseek(f_, cur < 0 ? 0 : cur, SEEK_SET);
    return end < 0 ? 0u : (size_t)end;
  }

  void close() {
    if (f_) { std::fclose(f_); f_ = nullptr; }
    dirEntries_.clear();
    dirIndex_ = 0;
    dir_ = false;
    valid_ = false;
  }
};

class FS {
  std::string root_;
  std::string mapPath(const char* path) const {
    std::string p = desktopNormalizePath(path ? path : "");
    while (!p.empty() && p[0] == '/') p.erase(p.begin());
    if (p.empty()) return root_;
    return root_ + "/" + p;
  }
public:
  FS(const char* root = "sdcard") : root_(desktopNormalizePath(root ? root : "sdcard")) {}
  void setRoot(const char* root) { root_ = desktopNormalizePath(root && root[0] ? root : "sdcard"); }
  const std::string& rootPath() const { return root_; }
  std::string hostPath(const char* path) const { return mapPath(path); }
  bool begin(const char* = nullptr, bool = false, bool = false) { return desktopCreateDirs(root_); }
  bool begin(int, class SPIClass&, int) { return desktopCreateDirs(root_); }
  bool setPins(int, int, int) { return true; }
  File open(const char* path, const char* mode = FILE_READ) { return File(mapPath(path), mode); }
  bool exists(const char* path) { return desktopPathExists(mapPath(path)); }
  bool remove(const char* path) { return desktopRemovePath(mapPath(path)); }
  bool mkdir(const char* path) { return desktopCreateDirs(mapPath(path)); }
  bool rmdir(const char* path) { return desktopRemovePath(mapPath(path)); }
  bool rename(const char* from, const char* to) {
    std::string src = mapPath(from);
    std::string dst = mapPath(to);
    desktopCreateParentDirs(dst);
    return std::rename(src.c_str(), dst.c_str()) == 0;
  }
};
}


inline fs::FS SD("sdcard");
inline fs::FS SD_MMC("sdcard");

class SPIClass {
public:
  explicit SPIClass(int = 0) {}
  void begin(int = -1, int = -1, int = -1, int = -1) {}
};

struct HTTPUpload {
  int status = 0;
  String filename;
  uint8_t* buf = nullptr;
  size_t currentSize = 0;
};
#define UPLOAD_FILE_START 0
#define UPLOAD_FILE_WRITE 1
#define UPLOAD_FILE_END 2
#define UPLOAD_FILE_ABORTED 3

class WebServer {
#if defined(_WIN32)
  using DesktopSocket = SOCKET;
  static constexpr DesktopSocket kInvalidSocket = INVALID_SOCKET;
#else
  using DesktopSocket = int;
  static constexpr DesktopSocket kInvalidSocket = -1;
#endif

  struct Route {
    String uri;
    int method = HTTP_GET;
    std::function<void()> handler;
    std::function<void()> uploadHandler;
  };

  int requestedPort_ = 80;
  int activePort_ = 0;
  DesktopSocket listenSock_ = kInvalidSocket;
  DesktopSocket currentClient_ = kInvalidSocket;
  std::vector<Route> routes_;
  std::vector<std::pair<String, String>> args_;
  std::vector<std::pair<String, String>> responseHeaders_;
  HTTPUpload upload_;
  bool responseSent_ = false;
  size_t forcedContentLength_ = 0;

  static std::string toStd(const String& s) { return std::string(s.c_str()); }
  static std::string lower(std::string s) { std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return (char)std::tolower(c); }); return s; }
  static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return std::string();
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
  }
  static int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  }
  static std::string urlDecode(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
      char c = in[i];
      if (c == '+') out.push_back(' ');
      else if (c == '%' && i + 2 < in.size()) {
        int a = hexVal(in[i + 1]);
        int b = hexVal(in[i + 2]);
        if (a >= 0 && b >= 0) { out.push_back((char)((a << 4) | b)); i += 2; }
        else out.push_back(c);
      } else out.push_back(c);
    }
    return out;
  }
  static const char* reasonPhrase(int code) {
    switch (code) {
      case 200: return "OK";
      case 204: return "No Content";
      case 302: return "Found";
      case 400: return "Bad Request";
      case 403: return "Forbidden";
      case 404: return "Not Found";
      case 409: return "Conflict";
      case 413: return "Payload Too Large";
      case 500: return "Internal Server Error";
      default: return "OK";
    }
  }

  void addArg(const std::string& key, const std::string& value) {
    if (key.empty()) return;
    args_.push_back({String(key), String(value)});
  }

  void parseFormEncoded(const std::string& encoded) {
    size_t pos = 0;
    while (pos <= encoded.size()) {
      size_t amp = encoded.find('&', pos);
      std::string pair = encoded.substr(pos, (amp == std::string::npos ? encoded.size() : amp) - pos);
      size_t eq = pair.find('=');
      std::string k = urlDecode(eq == std::string::npos ? pair : pair.substr(0, eq));
      std::string v = eq == std::string::npos ? std::string() : urlDecode(pair.substr(eq + 1));
      addArg(k, v);
      if (amp == std::string::npos) break;
      pos = amp + 1;
    }
  }

  static std::string headerValue(const std::vector<std::pair<std::string, std::string>>& headers, const std::string& name) {
    std::string wanted = lower(name);
    for (const auto& h : headers) if (lower(h.first) == wanted) return h.second;
    return std::string();
  }

  static std::string contentDispositionParam(const std::string& cd, const std::string& key) {
    std::string needle = key + "=\"";
    size_t p = cd.find(needle);
    if (p == std::string::npos) return std::string();
    p += needle.size();
    size_t e = cd.find('"', p);
    if (e == std::string::npos) return std::string();
    return cd.substr(p, e - p);
  }

  void processUploadPart(const Route& route, const std::string& filename, const std::string& data) {
    if (!route.uploadHandler) return;
    upload_ = HTTPUpload();
    upload_.filename = String(filename);
    upload_.status = UPLOAD_FILE_START;
    upload_.buf = nullptr;
    upload_.currentSize = 0;
    route.uploadHandler();

    const size_t chunkSize = 4096;
    size_t pos = 0;
    while (pos < data.size()) {
      size_t n = std::min(chunkSize, data.size() - pos);
      upload_.status = UPLOAD_FILE_WRITE;
      upload_.buf = reinterpret_cast<uint8_t*>(const_cast<char*>(data.data() + pos));
      upload_.currentSize = n;
      route.uploadHandler();
      pos += n;
    }

    upload_.status = UPLOAD_FILE_END;
    upload_.buf = nullptr;
    upload_.currentSize = 0;
    route.uploadHandler();
  }

  void parseMultipart(const std::string& contentType, const std::string& body, const Route& route) {
    size_t bpos = contentType.find("boundary=");
    if (bpos == std::string::npos) return;
    std::string boundary = contentType.substr(bpos + 9);
    boundary = trim(boundary);
    if (boundary.size() >= 2 && boundary.front() == '"' && boundary.back() == '"') boundary = boundary.substr(1, boundary.size() - 2);
    std::string marker = "--" + boundary;
    size_t pos = 0;
    for (;;) {
      size_t start = body.find(marker, pos);
      if (start == std::string::npos) break;
      start += marker.size();
      if (start + 2 <= body.size() && body.compare(start, 2, "--") == 0) break;
      if (start + 2 <= body.size() && body.compare(start, 2, "\r\n") == 0) start += 2;
      size_t hdrEnd = body.find("\r\n\r\n", start);
      if (hdrEnd == std::string::npos) break;
      size_t dataStart = hdrEnd + 4;
      size_t next = body.find("\r\n" + marker, dataStart);
      if (next == std::string::npos) break;
      std::string headersText = body.substr(start, hdrEnd - start);
      std::string data = body.substr(dataStart, next - dataStart);

      std::vector<std::pair<std::string, std::string>> partHeaders;
      std::istringstream hs(headersText);
      std::string line;
      while (std::getline(hs, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t colon = line.find(':');
        if (colon != std::string::npos) partHeaders.push_back({trim(line.substr(0, colon)), trim(line.substr(colon + 1))});
      }
      std::string cd = headerValue(partHeaders, "Content-Disposition");
      std::string name = contentDispositionParam(cd, "name");
      std::string filename = contentDispositionParam(cd, "filename");
      if (!filename.empty()) processUploadPart(route, urlDecode(filename), data);
      else if (!name.empty()) addArg(urlDecode(name), data);
      pos = next + 2;
    }
  }

  bool socketSendAll(const char* data, size_t len) {
    if (currentClient_ == kInvalidSocket) return false;
    size_t sent = 0;
    while (sent < len) {
#if defined(_WIN32)
      int n = ::send(currentClient_, data + sent, (int)std::min<size_t>(len - sent, 32768), 0);
#else
      ssize_t n = ::send(currentClient_, data + sent, std::min<size_t>(len - sent, 32768), 0);
#endif
      if (n <= 0) return false;
      sent += (size_t)n;
    }
    return true;
  }

  void closeSocket(DesktopSocket s) {
    if (s == kInvalidSocket) return;
#if defined(_WIN32)
    ::closesocket(s);
#else
    ::close(s);
#endif
  }

  void writeResponseHead(int code, const String& type, size_t length) {
    std::string head = "HTTP/1.1 " + std::to_string(code) + " " + reasonPhrase(code) + "\r\n";
    if (type.length()) head += "Content-Type: " + toStd(type) + "\r\n";
    head += "Content-Length: " + std::to_string(length) + "\r\n";
    bool hasConnection = false;
    for (const auto& h : responseHeaders_) {
      if (String(h.first).equalsIgnoreCase("Connection")) hasConnection = true;
      head += toStd(h.first) + ": " + toStd(h.second) + "\r\n";
    }
    if (!hasConnection) head += "Connection: close\r\n";
    head += "\r\n";
    socketSendAll(head.data(), head.size());
  }

  bool readHttpRequest(DesktopSocket client, std::string& raw) {
    raw.clear();
    char buf[4096];
    size_t headerEnd = std::string::npos;
    long contentLength = -1;
    const char* maxEnv = std::getenv("MMDVM_DESKTOP_HTTP_MAX_BODY");
    size_t maxBody = maxEnv ? (size_t)std::strtoull(maxEnv, nullptr, 10) : (128u * 1024u * 1024u);
    for (;;) {
#if defined(_WIN32)
      int n = ::recv(client, buf, sizeof(buf), 0);
#else
      ssize_t n = ::recv(client, buf, sizeof(buf), 0);
#endif
      if (n <= 0) break;
      raw.append(buf, (size_t)n);
      if (headerEnd == std::string::npos) {
        headerEnd = raw.find("\r\n\r\n");
        if (headerEnd != std::string::npos) {
          std::string head = raw.substr(0, headerEnd + 4);
          std::istringstream is(head);
          std::string line;
          while (std::getline(is, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            size_t colon = line.find(':');
            if (colon == std::string::npos) continue;
            std::string k = lower(trim(line.substr(0, colon)));
            std::string v = trim(line.substr(colon + 1));
            if (k == "content-length") contentLength = std::strtol(v.c_str(), nullptr, 10);
          }
        }
      }
      if (headerEnd != std::string::npos) {
        size_t haveBody = raw.size() - (headerEnd + 4);
        if (contentLength <= 0 || haveBody >= (size_t)contentLength) break;
        if (haveBody > maxBody) return false;
      }
      if (raw.size() > maxBody + 32768u) return false;
    }
    return raw.find("\r\n\r\n") != std::string::npos;
  }

  void processRequest(const std::string& raw) {
    args_.clear();
    responseHeaders_.clear();
    responseSent_ = false;
    forcedContentLength_ = 0;

    size_t headerEnd = raw.find("\r\n\r\n");
    if (headerEnd == std::string::npos) { send(400, "text/plain", "Bad request"); return; }
    std::string headerText = raw.substr(0, headerEnd);
    std::string body = raw.substr(headerEnd + 4);

    std::istringstream is(headerText);
    std::string requestLine;
    std::getline(is, requestLine);
    if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();
    std::istringstream rs(requestLine);
    std::string methodText, target, version;
    rs >> methodText >> target >> version;
    if (methodText.empty() || target.empty()) { send(400, "text/plain", "Bad request"); return; }
    int method = (methodText == "GET") ? HTTP_GET : ((methodText == "POST") ? HTTP_POST : -1);

    std::vector<std::pair<std::string, std::string>> headers;
    std::string line;
    while (std::getline(is, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      size_t colon = line.find(':');
      if (colon == std::string::npos) continue;
      headers.push_back({trim(line.substr(0, colon)), trim(line.substr(colon + 1))});
    }

    std::string path = target;
    std::string query;
    size_t q = target.find('?');
    if (q != std::string::npos) { path = target.substr(0, q); query = target.substr(q + 1); }
    path = urlDecode(path);
    parseFormEncoded(query);

    Route* route = nullptr;
    for (auto& r : routes_) {
      if (r.method == method && toStd(r.uri) == path) { route = &r; break; }
    }
    if (!route) { send(404, "text/plain", "Not found: " + String(path)); return; }

    std::string contentType = headerValue(headers, "Content-Type");
    std::string contentTypeLower = lower(contentType);
    if (method == HTTP_POST) {
      if (contentTypeLower.find("application/x-www-form-urlencoded") != std::string::npos) parseFormEncoded(body);
      else if (contentTypeLower.find("multipart/form-data") != std::string::npos) parseMultipart(contentType, body, *route);
      else if (!body.empty()) addArg("plain", body);
    }

    if (route->handler) route->handler();
    if (!responseSent_) send(204, "text/plain", "");
  }

  void makeNonBlocking(DesktopSocket s) {
#if defined(_WIN32)
    u_long mode = 1;
    ::ioctlsocket(s, FIONBIO, &mode);
#else
    int flags = ::fcntl(s, F_GETFL, 0);
    if (flags >= 0) ::fcntl(s, F_SETFL, flags | O_NONBLOCK);
#endif
  }

  void setClientTimeouts(DesktopSocket s) {
#if defined(_WIN32)
    DWORD timeout = 3000;
    ::setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
    ::setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
#else
    struct timeval tv;
    tv.tv_sec = 3;
    tv.tv_usec = 0;
    ::setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
  }

public:
  explicit WebServer(int port) : requestedPort_(port) {}

  template <typename Handler> void on(const String& uri, int method, Handler handler) {
    Route r;
    r.uri = uri;
    r.method = method;
    r.handler = std::function<void()>(handler);
    routes_.push_back(std::move(r));
  }

  template <typename Handler, typename UploadHandler> void on(const String& uri, int method, Handler handler, UploadHandler uploadHandler) {
    Route r;
    r.uri = uri;
    r.method = method;
    r.handler = std::function<void()>(handler);
    r.uploadHandler = std::function<void()>(uploadHandler);
    routes_.push_back(std::move(r));
  }

  void begin() {
#if defined(_WIN32)
    static bool wsaStarted = false;
    if (!wsaStarted) {
      WSADATA wsa;
      if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        Serial.println("[DESKTOP][WebServer] WSAStartup failed; web UI disabled.");
        return;
      }
      wsaStarted = true;
    }
#endif
    if (listenSock_ != kInvalidSocket) return;
    const char* portEnv = std::getenv("MMDVM_DESKTOP_WEB_PORT");
    int port = portEnv ? std::atoi(portEnv) : ((requestedPort_ == 80) ? 8080 : requestedPort_);
    if (port <= 0 || port > 65535) port = 8080;

    listenSock_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock_ == kInvalidSocket) {
      Serial.println("[DESKTOP][WebServer] socket() failed; web UI disabled.");
      return;
    }

    int yes = 1;
    ::setsockopt(listenSock_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    const char* bindEnv = std::getenv("MMDVM_DESKTOP_WEB_BIND");
    if (bindEnv && (std::strcmp(bindEnv, "*") == 0 || std::strcmp(bindEnv, "0.0.0.0") == 0)) addr.sin_addr.s_addr = htonl(INADDR_ANY);
    else if (bindEnv && bindEnv[0]) addr.sin_addr.s_addr = inet_addr(bindEnv);
    else addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (::bind(listenSock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || ::listen(listenSock_, 8) != 0) {
      Serial.printf("[DESKTOP][WebServer] could not listen on port %d; web UI disabled. Set MMDVM_DESKTOP_WEB_PORT to another port.\n", port);
      closeSocket(listenSock_);
      listenSock_ = kInvalidSocket;
      return;
    }
    makeNonBlocking(listenSock_);
    activePort_ = port;
    Serial.printf("[DESKTOP][WebServer] Web UI listening at http://127.0.0.1:%d/\n", activePort_);
  }

  void handleClient() {
    if (listenSock_ == kInvalidSocket) return;
    for (int i = 0; i < 4; ++i) {
      sockaddr_in clientAddr;
#if defined(_WIN32)
      int addrLen = sizeof(clientAddr);
#else
      socklen_t addrLen = sizeof(clientAddr);
#endif
      DesktopSocket c = ::accept(listenSock_, reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
      if (c == kInvalidSocket) break;
      setClientTimeouts(c);
      currentClient_ = c;
      std::string raw;
      if (readHttpRequest(c, raw)) processRequest(raw);
      else send(400, "text/plain", "Bad request");
      closeSocket(c);
      currentClient_ = kInvalidSocket;
    }
  }

  bool hasArg(const String& name) const {
    for (const auto& a : args_) if (a.first == name) return true;
    return false;
  }

  String arg(const String& name) const {
    for (const auto& a : args_) if (a.first == name) return a.second;
    return "";
  }

  HTTPUpload& upload() { return upload_; }

  String localUrl() const {
    int port = activePort_ ? activePort_ : ((requestedPort_ == 80) ? 8080 : requestedPort_);
    return String("http://127.0.0.1:") + String(port) + "/";
  }

  void sendHeader(const String& name, const String& value) { responseHeaders_.push_back({name, value}); }
  void setContentLength(size_t len) { forcedContentLength_ = len; (void)forcedContentLength_; }

  void send(int code, const String& type, const String& body) {
    if (currentClient_ == kInvalidSocket) {
      Serial.printf("[DESKTOP][WebServer] send %d %s (%u bytes) without active client\n", code, type.c_str(), (unsigned)body.length());
      return;
    }
    std::string b = toStd(body);
    writeResponseHead(code, type, b.size());
    if (!b.empty()) socketSendAll(b.data(), b.size());
    responseSent_ = true;
  }

  void sendContent(const String& chunk) {
    if (currentClient_ != kInvalidSocket && chunk.length()) {
      std::string b = toStd(chunk);
      socketSendAll(b.data(), b.size());
    }
  }

  void streamFile(fs::File& f, const String& type) {
    if (currentClient_ == kInvalidSocket) return;
    size_t total = f.size();
    writeResponseHead(200, type, total);
    uint8_t buf[4096];
    while (f.available() > 0) {
      size_t n = f.read(buf, sizeof(buf));
      if (!n) break;
      socketSendAll(reinterpret_cast<const char*>(buf), n);
    }
    responseSent_ = true;
  }
};

#ifndef WStype_ERROR
#define WStype_ERROR 0
#define WStype_DISCONNECTED 1
#define WStype_CONNECTED 2
#define WStype_TEXT 3
#define WStype_BIN 4
#define WStype_FRAGMENT_TEXT_START 5
#define WStype_FRAGMENT_BIN_START 6
#define WStype_FRAGMENT 7
#define WStype_FRAGMENT_FIN 8
#define WStype_PING 9
#define WStype_PONG 10
#endif

class WebSocketsServer {
#if defined(_WIN32)
  using Socket = SOCKET;
  static constexpr Socket kInvalidSocket = INVALID_SOCKET;
#else
  using Socket = int;
  static constexpr Socket kInvalidSocket = -1;
#endif

  uint16_t port_ = 0;
  Socket listenSock_ = kInvalidSocket;
  Socket clientSock_ = kInvalidSocket;
  std::vector<uint8_t> rx_;
  std::function<void(uint8_t, int, uint8_t*, size_t)> event_;
  bool connected_ = false;

  static uint32_t rol32(uint32_t v, unsigned n) { return (v << n) | (v >> (32U - n)); }

  static std::vector<uint8_t> sha1(const std::string& text) {
    uint64_t bitLen = (uint64_t)text.size() * 8ULL;
    std::vector<uint8_t> msg(text.begin(), text.end());
    msg.push_back(0x80);
    while ((msg.size() % 64U) != 56U) msg.push_back(0);
    for (int i = 7; i >= 0; --i) msg.push_back((uint8_t)((bitLen >> (i * 8)) & 0xffU));

    uint32_t h0 = 0x67452301U;
    uint32_t h1 = 0xEFCDAB89U;
    uint32_t h2 = 0x98BADCFEU;
    uint32_t h3 = 0x10325476U;
    uint32_t h4 = 0xC3D2E1F0U;
    for (size_t off = 0; off < msg.size(); off += 64U) {
      uint32_t w[80] = {0};
      for (int i = 0; i < 16; ++i) {
        const size_t j = off + (size_t)i * 4U;
        w[i] = ((uint32_t)msg[j] << 24) | ((uint32_t)msg[j + 1] << 16) |
               ((uint32_t)msg[j + 2] << 8) | (uint32_t)msg[j + 3];
      }
      for (int i = 16; i < 80; ++i) w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

      uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
      for (int i = 0; i < 80; ++i) {
        uint32_t f = 0, k = 0;
        if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999U; }
        else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1U; }
        else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCU; }
        else { f = b ^ c ^ d; k = 0xCA62C1D6U; }
        uint32_t temp = rol32(a, 5) + f + e + k + w[i];
        e = d; d = c; c = rol32(b, 30); b = a; a = temp;
      }
      h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }

    std::vector<uint8_t> out(20);
    const uint32_t hs[5] = {h0, h1, h2, h3, h4};
    for (int i = 0; i < 5; ++i) {
      out[(size_t)i * 4U + 0] = (uint8_t)(hs[i] >> 24);
      out[(size_t)i * 4U + 1] = (uint8_t)(hs[i] >> 16);
      out[(size_t)i * 4U + 2] = (uint8_t)(hs[i] >> 8);
      out[(size_t)i * 4U + 3] = (uint8_t)hs[i];
    }
    return out;
  }

  static std::string base64(const std::vector<uint8_t>& data) {
    static const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((data.size() + 2U) / 3U) * 4U);
    for (size_t i = 0; i < data.size(); i += 3U) {
      uint32_t v = (uint32_t)data[i] << 16;
      if (i + 1U < data.size()) v |= (uint32_t)data[i + 1U] << 8;
      if (i + 2U < data.size()) v |= (uint32_t)data[i + 2U];
      out.push_back(table[(v >> 18) & 63U]);
      out.push_back(table[(v >> 12) & 63U]);
      out.push_back(i + 1U < data.size() ? table[(v >> 6) & 63U] : '=');
      out.push_back(i + 2U < data.size() ? table[v & 63U] : '=');
    }
    return out;
  }

  static std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    size_t a = s.find_first_not_of(ws);
    if (a == std::string::npos) return std::string();
    size_t b = s.find_last_not_of(ws);
    return s.substr(a, b - a + 1U);
  }

  static std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
  }

  static void closeSocket(Socket s) {
    if (s == kInvalidSocket) return;
#if defined(_WIN32)
    ::closesocket(s);
#else
    ::close(s);
#endif
  }

  static void makeNonBlocking(Socket s) {
#if defined(_WIN32)
    u_long mode = 1;
    ::ioctlsocket(s, FIONBIO, &mode);
#else
    int flags = ::fcntl(s, F_GETFL, 0);
    if (flags >= 0) ::fcntl(s, F_SETFL, flags | O_NONBLOCK);
#endif
  }

  static bool wouldBlock() {
#if defined(_WIN32)
    int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
  }

  static void setHandshakeTimeout(Socket s) {
#if defined(_WIN32)
    DWORD timeout = 1500;
    ::setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
    ::setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
#else
    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 500000;
    ::setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
  }

  static bool sendAll(Socket s, const uint8_t* data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
#if defined(_WIN32)
      int n = ::send(s, reinterpret_cast<const char*>(data + sent), (int)std::min<size_t>(len - sent, 32768U), 0);
#else
      ssize_t n = ::send(s, data + sent, std::min<size_t>(len - sent, 32768U), 0);
#endif
      if (n <= 0) {
        if (wouldBlock()) {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
          continue;
        }
        return false;
      }
      sent += (size_t)n;
    }
    return true;
  }

  bool sendFrame(uint8_t opcode, const uint8_t* payload, size_t len) {
    if (!connected_ || clientSock_ == kInvalidSocket) return false;
    std::vector<uint8_t> frame;
    frame.reserve(len + 10U);
    frame.push_back((uint8_t)(0x80U | (opcode & 0x0fU)));
    if (len <= 125U) {
      frame.push_back((uint8_t)len);
    } else if (len <= 65535U) {
      frame.push_back(126U);
      frame.push_back((uint8_t)(len >> 8));
      frame.push_back((uint8_t)len);
    } else {
      frame.push_back(127U);
      uint64_t n = (uint64_t)len;
      for (int i = 7; i >= 0; --i) frame.push_back((uint8_t)(n >> (i * 8)));
    }
    if (len && payload) frame.insert(frame.end(), payload, payload + len);
    if (sendAll(clientSock_, frame.data(), frame.size())) return true;
    disconnectClient(true);
    return false;
  }

  void disconnectClient(bool notify) {
    if (clientSock_ != kInvalidSocket) closeSocket(clientSock_);
    clientSock_ = kInvalidSocket;
    rx_.clear();
    bool wasConnected = connected_;
    connected_ = false;
    if (notify && wasConnected && event_) event_(0, WStype_DISCONNECTED, nullptr, 0);
  }

  bool doHandshake(Socket s) {
    setHandshakeTimeout(s);
    std::string req;
    char buf[2048];
    while (req.find("\r\n\r\n") == std::string::npos && req.size() < 8192U) {
#if defined(_WIN32)
      int n = ::recv(s, buf, sizeof(buf), 0);
#else
      ssize_t n = ::recv(s, buf, sizeof(buf), 0);
#endif
      if (n <= 0) return false;
      req.append(buf, (size_t)n);
    }
    if (req.find("\r\n\r\n") == std::string::npos) return false;

    std::string key;
    std::istringstream is(req);
    std::string line;
    while (std::getline(is, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      size_t colon = line.find(':');
      if (colon == std::string::npos) continue;
      std::string name = lower(trim(line.substr(0, colon)));
      if (name == "sec-websocket-key") { key = trim(line.substr(colon + 1)); break; }
    }
    if (key.empty()) return false;

    const std::string magic = key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    const std::string accept = base64(sha1(magic));
    const std::string response =
      "HTTP/1.1 101 Switching Protocols\r\n"
      "Upgrade: websocket\r\n"
      "Connection: Upgrade\r\n"
      "Sec-WebSocket-Accept: " + accept + "\r\n\r\n";
    if (!sendAll(s, reinterpret_cast<const uint8_t*>(response.data()), response.size())) return false;
    makeNonBlocking(s);
    return true;
  }

  void acceptOne() {
    if (listenSock_ == kInvalidSocket || clientSock_ != kInvalidSocket) return;
    sockaddr_in addr;
#if defined(_WIN32)
    int addrLen = sizeof(addr);
#else
    socklen_t addrLen = sizeof(addr);
#endif
    Socket s = ::accept(listenSock_, reinterpret_cast<sockaddr*>(&addr), &addrLen);
    if (s == kInvalidSocket) return;
    if (!doHandshake(s)) { closeSocket(s); return; }
    clientSock_ = s;
    connected_ = true;
    rx_.clear();
    desktopTrace("[DESKTOP][ScreenMirror] WebSocket client connected.\n");
    if (event_) event_(0, WStype_CONNECTED, nullptr, 0);
  }

  void readAvailable() {
    if (clientSock_ == kInvalidSocket) return;
    uint8_t buf[32768];
    for (int pass = 0; pass < 8; ++pass) {
#if defined(_WIN32)
      int n = ::recv(clientSock_, reinterpret_cast<char*>(buf), sizeof(buf), 0);
#else
      ssize_t n = ::recv(clientSock_, buf, sizeof(buf), 0);
#endif
      if (n == 0) { disconnectClient(true); return; }
      if (n < 0) {
        if (wouldBlock()) break;
        disconnectClient(true);
        return;
      }
      rx_.insert(rx_.end(), buf, buf + n);
      if (rx_.size() > 32U * 1024U * 1024U) { disconnectClient(true); return; }
      if ((size_t)n < sizeof(buf)) break;
    }
  }

  void parseFrames() {
    size_t pos = 0;
    while (connected_ && rx_.size() - pos >= 2U) {
      const uint8_t b0 = rx_[pos];
      const uint8_t b1 = rx_[pos + 1U];
      const uint8_t opcode = b0 & 0x0fU;
      const bool masked = (b1 & 0x80U) != 0;
      uint64_t len = b1 & 0x7fU;
      size_t hdr = 2U;
      if (len == 126U) {
        if (rx_.size() - pos < hdr + 2U) break;
        len = ((uint64_t)rx_[pos + hdr] << 8) | rx_[pos + hdr + 1U];
        hdr += 2U;
      } else if (len == 127U) {
        if (rx_.size() - pos < hdr + 8U) break;
        len = 0;
        for (int i = 0; i < 8; ++i) len = (len << 8) | rx_[pos + hdr + (size_t)i];
        hdr += 8U;
      }
      if (len > 16U * 1024U * 1024U) { disconnectClient(true); return; }
      uint8_t mask[4] = {0,0,0,0};
      if (masked) {
        if (rx_.size() - pos < hdr + 4U) break;
        for (int i = 0; i < 4; ++i) mask[i] = rx_[pos + hdr + (size_t)i];
        hdr += 4U;
      }
      if ((uint64_t)(rx_.size() - pos) < (uint64_t)hdr + len) break;

      std::vector<uint8_t> payload((size_t)len);
      for (size_t i = 0; i < (size_t)len; ++i) {
        uint8_t v = rx_[pos + hdr + i];
        payload[i] = masked ? (uint8_t)(v ^ mask[i & 3U]) : v;
      }
      pos += hdr + (size_t)len;

      if (opcode == 0x1U) {
        if (event_) event_(0, WStype_TEXT, payload.empty() ? nullptr : payload.data(), payload.size());
      } else if (opcode == 0x2U) {
        if (event_) event_(0, WStype_BIN, payload.empty() ? nullptr : payload.data(), payload.size());
      } else if (opcode == 0x8U) {
        disconnectClient(true);
        break;
      } else if (opcode == 0x9U) {
        sendFrame(0xAU, payload.empty() ? nullptr : payload.data(), payload.size());
        if (event_) event_(0, WStype_PING, payload.empty() ? nullptr : payload.data(), payload.size());
      } else if (opcode == 0xAU) {
        if (event_) event_(0, WStype_PONG, payload.empty() ? nullptr : payload.data(), payload.size());
      }
    }
    if (pos && pos <= rx_.size()) rx_.erase(rx_.begin(), rx_.begin() + (std::ptrdiff_t)pos);
  }

public:
  explicit WebSocketsServer(uint16_t port) : port_(port) {}
  ~WebSocketsServer() { close(); }

  template <typename Handler>
  void onEvent(Handler handler) { event_ = std::function<void(uint8_t, int, uint8_t*, size_t)>(handler); }

  void begin() {
#if defined(_WIN32)
    static bool wsaStarted = false;
    if (!wsaStarted) {
      WSADATA wsa;
      if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        desktopTrace("[DESKTOP][ScreenMirror] WSAStartup failed.\n");
        return;
      }
      wsaStarted = true;
    }
#endif
    if (listenSock_ != kInvalidSocket) return;
    listenSock_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock_ == kInvalidSocket) return;
    int yes = 1;
    ::setsockopt(listenSock_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    const char* bindEnv = std::getenv("MMDVM_DESKTOP_MIRROR_BIND");
    if (bindEnv && bindEnv[0] && std::strcmp(bindEnv, "*") != 0 && std::strcmp(bindEnv, "0.0.0.0") != 0)
      addr.sin_addr.s_addr = inet_addr(bindEnv);
    else
      addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(listenSock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || ::listen(listenSock_, 2) != 0) {
      desktopTrace("[DESKTOP][ScreenMirror] Could not listen on port %u.\n", (unsigned)port_);
      closeSocket(listenSock_);
      listenSock_ = kInvalidSocket;
      return;
    }
    makeNonBlocking(listenSock_);
    desktopTrace("[DESKTOP][ScreenMirror] WebSocket listening on port %u.\n", (unsigned)port_);
  }

  void loop() {
    acceptOne();
    readAvailable();
    parseFrames();
  }

  bool broadcastTXT(const String& msg) {
    const char* p = msg.c_str();
    return sendFrame(0x1U, reinterpret_cast<const uint8_t*>(p), msg.length());
  }

  bool isRunning() const { return listenSock_ != kInvalidSocket; }

  void close() {
    disconnectClient(false);
    if (listenSock_ != kInvalidSocket) closeSocket(listenSock_);
    listenSock_ = kInvalidSocket;
  }
};

class UpdateClass {
  int err_ = UPDATE_ERROR_OK;
public:
  bool begin(size_t) { err_ = UPDATE_ERROR_OK; return true; }
  size_t write(uint8_t*, size_t size) { return size; }
  bool end(bool = false) { return true; }
  void abort() { err_ = UPDATE_ERROR_ABORT; }
  int getError() const { return err_; }
};
inline UpdateClass Update;

class ESPClass {
public:
  void restart() { std::exit(0); }
  uint64_t getEfuseMac() const { return 0xD35C0DEu; }
  uint32_t getFreeHeap() const { return 128u * 1024u * 1024u; }
};
inline ESPClass ESP;
inline int rtc_get_reset_reason(int) { return 0; }

struct PNGFILE { void* fHandle = nullptr; int32_t iSize = 0; int32_t iPos = 0; };
struct PNGDRAW { int y = 0; int iWidth = 0; uint8_t* pPixels = nullptr; };

#ifndef PNG_PIXEL_GRAYSCALE
#define PNG_PIXEL_GRAYSCALE 0
#endif
#ifndef PNG_PIXEL_TRUECOLOR
#define PNG_PIXEL_TRUECOLOR 2
#endif
#ifndef PNG_PIXEL_INDEXED
#define PNG_PIXEL_INDEXED 3
#endif
#ifndef PNG_PIXEL_GRAYSCALE_ALPHA
#define PNG_PIXEL_GRAYSCALE_ALPHA 4
#endif
#ifndef PNG_PIXEL_TRUECOLOR_ALPHA
#define PNG_PIXEL_TRUECOLOR_ALPHA 6
#endif

class PNG {
  using OpenCB = void* (*)(const char*, int32_t*);
  using CloseCB = void (*)(void*);
  using ReadCB = int32_t (*)(PNGFILE*, uint8_t*, int32_t);
  using SeekCB = int32_t (*)(PNGFILE*, int32_t);
  using DrawCB = int (*)(PNGDRAW*);

  struct Rgba { uint8_t r = 0, g = 0, b = 0, a = 255; };

  PNGFILE file_;
  OpenCB openCb_ = nullptr;
  CloseCB closeCb_ = nullptr;
  ReadCB readCb_ = nullptr;
  SeekCB seekCb_ = nullptr;
  DrawCB drawCb_ = nullptr;

  int32_t width_ = 0;
  int32_t height_ = 0;
  uint8_t bitDepth_ = 0;
  uint8_t colorType_ = 0;
  uint8_t compression_ = 0;
  uint8_t filter_ = 0;
  uint8_t interlace_ = 0;
  bool opened_ = false;
  bool hasAlpha_ = false;
  int pixelType_ = PNG_PIXEL_TRUECOLOR;

  std::vector<uint8_t> idat_;
  std::vector<Rgba> palette_;
  std::vector<uint8_t> trns_;
  std::vector<uint8_t> rowRgba_;

  static uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
  }

  bool readExact(uint8_t* dst, size_t len) {
    if (!readCb_ || !dst) return false;
    size_t done = 0;
    while (done < len) {
      int32_t got = readCb_(&file_, dst + done, (int32_t)(len - done));
      if (got <= 0) return false;
      done += (size_t)got;
      file_.iPos += got;
    }
    return true;
  }

  bool readU32(uint32_t& v) {
    uint8_t b[4];
    if (!readExact(b, sizeof(b))) return false;
    v = be32(b);
    return true;
  }

  bool skipBytes(size_t len) {
    if (len == 0) return true;
    if (seekCb_) {
      int32_t next = file_.iPos + (int32_t)len;
      int32_t rc = seekCb_(&file_, next);
      if (rc == next) {
        file_.iPos = next;
        return true;
      }
    }
    uint8_t tmp[256];
    while (len > 0) {
      size_t n = len < sizeof(tmp) ? len : sizeof(tmp);
      if (!readExact(tmp, n)) return false;
      len -= n;
    }
    return true;
  }

  int channelsForColorType() const {
    switch (colorType_) {
      case PNG_PIXEL_GRAYSCALE: return 1;
      case PNG_PIXEL_TRUECOLOR: return 3;
      case PNG_PIXEL_INDEXED: return 1;
      case PNG_PIXEL_GRAYSCALE_ALPHA: return 2;
      case PNG_PIXEL_TRUECOLOR_ALPHA: return 4;
      default: return 0;
    }
  }

  int bitsPerPixel() const {
    int ch = channelsForColorType();
    if (ch <= 0) return 0;
    return ch * (int)bitDepth_;
  }

  size_t rowBytes() const {
    int bpp = bitsPerPixel();
    if (width_ <= 0 || bpp <= 0) return 0;
    return ((size_t)width_ * (size_t)bpp + 7U) / 8U;
  }

  size_t filterBppBytes() const {
    int bpp = bitsPerPixel();
    if (bpp <= 0) return 1;
    size_t bytes = ((size_t)bpp + 7U) / 8U;
    return bytes ? bytes : 1;
  }

  static uint8_t paeth(uint8_t a, uint8_t b, uint8_t c) {
    int p = (int)a + (int)b - (int)c;
    int pa = std::abs(p - (int)a);
    int pb = std::abs(p - (int)b);
    int pc = std::abs(p - (int)c);
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
  }

  bool unfilterRow(uint8_t filterType, const uint8_t* src, uint8_t* cur, const uint8_t* prev, size_t n, size_t bpp) {
    if (!src || !cur) return false;
    for (size_t i = 0; i < n; ++i) {
      uint8_t left = (i >= bpp) ? cur[i - bpp] : 0;
      uint8_t up = prev ? prev[i] : 0;
      uint8_t upLeft = (prev && i >= bpp) ? prev[i - bpp] : 0;
      uint8_t x = src[i];
      switch (filterType) {
        case 0: cur[i] = x; break;
        case 1: cur[i] = (uint8_t)(x + left); break;
        case 2: cur[i] = (uint8_t)(x + up); break;
        case 3: cur[i] = (uint8_t)(x + (uint8_t)(((int)left + (int)up) >> 1)); break;
        case 4: cur[i] = (uint8_t)(x + paeth(left, up, upLeft)); break;
        default: return false;
      }
    }
    return true;
  }

  uint32_t readPackedSample(const uint8_t* row, int x) const {
    if (bitDepth_ == 8) return row[x];
    if (bitDepth_ == 16) return row[(size_t)x * 2];
    if (bitDepth_ == 4) return (uint8_t)((row[(size_t)x >> 1] >> ((x & 1) ? 0 : 4)) & 0x0f);
    if (bitDepth_ == 2) return (uint8_t)((row[(size_t)x >> 2] >> (6 - ((x & 3) * 2))) & 0x03);
    if (bitDepth_ == 1) return (uint8_t)((row[(size_t)x >> 3] >> (7 - (x & 7))) & 0x01);
    return 0;
  }

  static uint8_t scaleSample(uint32_t v, uint8_t bits) {
    if (bits == 8 || bits == 16) return (uint8_t)v;
    if (bits == 4) return (uint8_t)((v << 4) | v);
    if (bits == 2) return (uint8_t)(v * 85U);
    if (bits == 1) return v ? 255 : 0;
    return 0;
  }

  bool expandRowToRgba(const uint8_t* row) {
    if (!row || width_ <= 0) return false;
    rowRgba_.assign((size_t)width_ * 4U, 255);
    uint8_t* out = rowRgba_.data();

    for (int32_t x = 0; x < width_; ++x) {
      uint8_t r = 0, g = 0, b = 0, a = 255;
      switch (colorType_) {
        case PNG_PIXEL_GRAYSCALE: {
          uint32_t graw = readPackedSample(row, x);
          uint8_t gray = scaleSample(graw, bitDepth_);
          r = g = b = gray;
          if (!trns_.empty()) {
            uint16_t key = trns_.size() >= 2 ? (uint16_t)(((uint16_t)trns_[0] << 8) | trns_[1]) : 0xffff;
            if ((bitDepth_ == 16 ? (graw << 8) : graw) == key) a = 0;
          }
          break;
        }
        case PNG_PIXEL_TRUECOLOR: {
          const uint8_t* p = row + (size_t)x * (bitDepth_ == 16 ? 6U : 3U);
          r = p[0]; g = p[bitDepth_ == 16 ? 2 : 1]; b = p[bitDepth_ == 16 ? 4 : 2];
          if (trns_.size() >= 6) {
            uint16_t kr = (uint16_t)(((uint16_t)trns_[0] << 8) | trns_[1]);
            uint16_t kg = (uint16_t)(((uint16_t)trns_[2] << 8) | trns_[3]);
            uint16_t kb = (uint16_t)(((uint16_t)trns_[4] << 8) | trns_[5]);
            uint16_t rv = bitDepth_ == 16 ? (uint16_t)(((uint16_t)p[0] << 8) | p[1]) : p[0];
            uint16_t gv = bitDepth_ == 16 ? (uint16_t)(((uint16_t)p[2] << 8) | p[3]) : p[1];
            uint16_t bv = bitDepth_ == 16 ? (uint16_t)(((uint16_t)p[4] << 8) | p[5]) : p[2];
            if (rv == kr && gv == kg && bv == kb) a = 0;
          }
          break;
        }
        case PNG_PIXEL_INDEXED: {
          uint32_t idx = readPackedSample(row, x);
          if (idx < palette_.size()) {
            const Rgba& c = palette_[idx];
            r = c.r; g = c.g; b = c.b; a = c.a;
          }
          break;
        }
        case PNG_PIXEL_GRAYSCALE_ALPHA: {
          const uint8_t* p = row + (size_t)x * (bitDepth_ == 16 ? 4U : 2U);
          r = g = b = p[0];
          a = p[bitDepth_ == 16 ? 2 : 1];
          break;
        }
        case PNG_PIXEL_TRUECOLOR_ALPHA: {
          const uint8_t* p = row + (size_t)x * (bitDepth_ == 16 ? 8U : 4U);
          r = p[0]; g = p[bitDepth_ == 16 ? 2 : 1]; b = p[bitDepth_ == 16 ? 4 : 2]; a = p[bitDepth_ == 16 ? 6 : 3];
          break;
        }
        default:
          return false;
      }
      out[(size_t)x * 4U + 0] = r;
      out[(size_t)x * 4U + 1] = g;
      out[(size_t)x * 4U + 2] = b;
      out[(size_t)x * 4U + 3] = a;
    }
    return true;
  }

  void updateAlphaFlags() {
    hasAlpha_ = false;
    if (colorType_ == PNG_PIXEL_TRUECOLOR_ALPHA || colorType_ == PNG_PIXEL_GRAYSCALE_ALPHA) hasAlpha_ = true;
    if (colorType_ == PNG_PIXEL_INDEXED) {
      for (const Rgba& c : palette_) if (c.a < 255) { hasAlpha_ = true; break; }
    }
    if (!trns_.empty()) hasAlpha_ = true;
    pixelType_ = hasAlpha_ ? PNG_PIXEL_TRUECOLOR_ALPHA : PNG_PIXEL_TRUECOLOR;
  }

  bool validFormat() const {
    if (width_ <= 0 || height_ <= 0) return false;
    if (compression_ != 0 || filter_ != 0) return false;
    if (interlace_ != 0) return false;
    switch (colorType_) {
      case PNG_PIXEL_GRAYSCALE: return bitDepth_ == 1 || bitDepth_ == 2 || bitDepth_ == 4 || bitDepth_ == 8 || bitDepth_ == 16;
      case PNG_PIXEL_TRUECOLOR: return bitDepth_ == 8 || bitDepth_ == 16;
      case PNG_PIXEL_INDEXED: return bitDepth_ == 1 || bitDepth_ == 2 || bitDepth_ == 4 || bitDepth_ == 8;
      case PNG_PIXEL_GRAYSCALE_ALPHA: return bitDepth_ == 8 || bitDepth_ == 16;
      case PNG_PIXEL_TRUECOLOR_ALPHA: return bitDepth_ == 8 || bitDepth_ == 16;
      default: return false;
    }
  }

public:
  int32_t open(const char* filename,
               void* (*openCb)(const char*, int32_t*),
               void (*closeCb)(void*),
               int32_t (*readCb)(PNGFILE*, uint8_t*, int32_t),
               int32_t (*seekCb)(PNGFILE*, int32_t),
               int (*drawCb)(PNGDRAW*)) {
    close();
    if (!filename || !openCb || !readCb || !drawCb) return -1;
    openCb_ = openCb;
    closeCb_ = closeCb;
    readCb_ = readCb;
    seekCb_ = seekCb;
    drawCb_ = drawCb;

    int32_t size = 0;
    void* h = openCb_(filename, &size);
    if (!h || size <= 0) return -1;
    file_.fHandle = h;
    file_.iSize = size;
    file_.iPos = 0;
    opened_ = true;

    const uint8_t sigExpected[8] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    uint8_t sig[8];
    if (!readExact(sig, sizeof(sig)) || std::memcmp(sig, sigExpected, sizeof(sig)) != 0) { close(); return -1; }

    bool gotIHDR = false;
    bool gotIEND = false;
    while (!gotIEND && file_.iPos < file_.iSize) {
      uint32_t len = 0;
      if (!readU32(len)) { close(); return -1; }
      uint8_t type[5] = {0,0,0,0,0};
      if (!readExact(type, 4)) { close(); return -1; }
      if (len > (64U * 1024U * 1024U)) { close(); return -1; }

      std::vector<uint8_t> data;
      if (len) {
        data.resize(len);
        if (!readExact(data.data(), data.size())) { close(); return -1; }
      }
      if (!skipBytes(4)) { close(); return -1; }

      if (std::memcmp(type, "IHDR", 4) == 0) {
        if (len != 13) { close(); return -1; }
        width_ = (int32_t)be32(data.data());
        height_ = (int32_t)be32(data.data() + 4);
        bitDepth_ = data[8];
        colorType_ = data[9];
        compression_ = data[10];
        filter_ = data[11];
        interlace_ = data[12];
        gotIHDR = true;
      } else if (std::memcmp(type, "PLTE", 4) == 0) {
        palette_.clear();
        size_t count = data.size() / 3U;
        palette_.reserve(count);
        for (size_t i = 0; i < count; ++i) {
          Rgba c;
          c.r = data[i * 3U + 0];
          c.g = data[i * 3U + 1];
          c.b = data[i * 3U + 2];
          c.a = 255;
          palette_.push_back(c);
        }
      } else if (std::memcmp(type, "tRNS", 4) == 0) {
        trns_ = data;
        if (colorType_ == PNG_PIXEL_INDEXED) {
          for (size_t i = 0; i < trns_.size() && i < palette_.size(); ++i) palette_[i].a = trns_[i];
        }
      } else if (std::memcmp(type, "IDAT", 4) == 0) {
        size_t old = idat_.size();
        idat_.resize(old + data.size());
        if (!data.empty()) std::memcpy(idat_.data() + old, data.data(), data.size());
      } else if (std::memcmp(type, "IEND", 4) == 0) {
        gotIEND = true;
      }
    }

    updateAlphaFlags();
    if (!gotIHDR || !gotIEND || idat_.empty() || !validFormat()) { close(); return -1; }
    if (colorType_ == PNG_PIXEL_INDEXED && palette_.empty()) { close(); return -1; }
    return PNG_SUCCESS;
  }

  int getPixelType() const { return pixelType_; }
  bool hasAlpha() const { return hasAlpha_; }
  int32_t getWidth() const { return width_; }
  int32_t getHeight() const { return height_; }

  int32_t decode(void*, int) {
    if (!opened_ || !drawCb_ || width_ <= 0 || height_ <= 0 || idat_.empty()) return -1;
    size_t rb = rowBytes();
    if (rb == 0) return -1;
    size_t inflatedSize = (rb + 1U) * (size_t)height_;
    if (inflatedSize == 0 || inflatedSize > (128U * 1024U * 1024U)) return -1;

    std::vector<uint8_t> inflated(inflatedSize);
    uLongf destLen = (uLongf)inflated.size();
    int zr = ::uncompress(inflated.data(), &destLen, idat_.data(), (uLong)idat_.size());
    if (zr != Z_OK || destLen < inflatedSize) return -1;

    std::vector<uint8_t> prev(rb, 0), cur(rb, 0);
    size_t inPos = 0;
    size_t bpp = filterBppBytes();
    for (int32_t y = 0; y < height_; ++y) {
      uint8_t filterType = inflated[inPos++];
      if (!unfilterRow(filterType, inflated.data() + inPos, cur.data(), y ? prev.data() : nullptr, rb, bpp)) return -1;
      inPos += rb;
      if (!expandRowToRgba(cur.data())) return -1;
      PNGDRAW draw;
      draw.y = (int)y;
      draw.iWidth = (int)width_;
      draw.pPixels = rowRgba_.data();
      if (!drawCb_(&draw)) return -1;
      prev.swap(cur);
    }
    return PNG_SUCCESS;
  }

  void close() {
    if (opened_ && closeCb_) closeCb_(file_.fHandle);
    file_ = PNGFILE();
    openCb_ = nullptr;
    closeCb_ = nullptr;
    readCb_ = nullptr;
    seekCb_ = nullptr;
    drawCb_ = nullptr;
    width_ = height_ = 0;
    bitDepth_ = colorType_ = compression_ = filter_ = interlace_ = 0;
    opened_ = false;
    hasAlpha_ = false;
    pixelType_ = PNG_PIXEL_TRUECOLOR;
    idat_.clear();
    palette_.clear();
    trns_.clear();
    rowRgba_.clear();
  }

  void getLineAsRGB565(PNGDRAW* draw, uint16_t* out, int, uint32_t) {
    if (!draw || !draw->pPixels || !out || draw->iWidth <= 0) return;
    const uint8_t* s = draw->pPixels;
    for (int x = 0; x < draw->iWidth; ++x) {
      uint8_t r = s[(size_t)x * 4U + 0];
      uint8_t g = s[(size_t)x * 4U + 1];
      uint8_t b = s[(size_t)x * 4U + 2];
      out[x] = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
    }
  }

  bool getAlphaMask(PNGDRAW* draw, uint8_t* mask, int threshold) {
    if (!draw || !draw->pPixels || !mask || draw->iWidth <= 0) return false;
    size_t bytes = ((size_t)draw->iWidth + 7U) / 8U;
    std::memset(mask, 0, bytes);
    const uint8_t* s = draw->pPixels;
    for (int x = 0; x < draw->iWidth; ++x) {
      uint8_t a = s[(size_t)x * 4U + 3];
      if (a >= (uint8_t)threshold) mask[(size_t)x >> 3] |= (uint8_t)(0x80U >> (x & 7));
    }
    return true;
  }
};

static inline uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
#ifndef TFT_BL
#define TFT_BL 0
#endif
#ifndef TFT_BLACK
#define TFT_BLACK     color565(0, 0, 0)
#define TFT_WHITE     color565(255, 255, 255)
#define TFT_RED       color565(255, 0, 0)
#define TFT_GREEN     color565(0, 255, 0)
#define TFT_BLUE      color565(0, 0, 255)
#define TFT_YELLOW    color565(255, 255, 0)
#define TFT_CYAN      color565(0, 255, 255)
#define TFT_DARKGREY  color565(64, 64, 64)
#define TFT_LIGHTGREY color565(192, 192, 192)
#endif

#ifndef TL_DATUM
#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define MC_DATUM 4
#define MR_DATUM 5
#endif

struct TS_Point {
  int16_t x;
  int16_t y;
  int16_t z;
  TS_Point(int16_t px = 0, int16_t py = 0, int16_t pz = 0) : x(px), y(py), z(pz) {}
};

inline bool gDesktopRunning = true;
inline SDL_Window* gWindow = nullptr;
inline SDL_Renderer* gRenderer = nullptr;
#if defined(_WIN32)
inline HWND gDesktopHwnd = nullptr;
#endif
inline int gMouseX = 0;
inline int gMouseY = 0;
inline bool gMouseDown = false;
inline bool gPhysicalMouseDown = false;
inline bool gTouchDown = false;
inline SDL_FingerID gActiveFingerId = 0;
inline SDL_Cursor* gInvisibleCursor = nullptr;
inline bool gDesktopCursorVisible = false;
inline bool gDesktopWindowRedrawRequested = false;
inline int gLastWindowW = 0;
inline int gLastWindowH = 0;
inline int gLastOutputW = 0;
inline int gLastOutputH = 0;

static inline void sdlSetColor565(uint16_t c) {
  uint8_t r = (uint8_t)(((c >> 11) & 0x1F) * 255 / 31);
  uint8_t g = (uint8_t)(((c >> 5) & 0x3F) * 255 / 63);
  uint8_t b = (uint8_t)((c & 0x1F) * 255 / 31);
  SDL_SetRenderDrawColor(gRenderer, r, g, b, 255);
}

inline bool desktopSdlEventPollingEnabled() {
  const char* v = std::getenv("MMDVM_DESKTOP_SDL_EVENTS");
  return !v || std::strcmp(v, "0") != 0;
}

inline bool desktopFullscreenEnabled() {
  const char* v = std::getenv("MMDVM_DESKTOP_FULLSCREEN");
  return !v || std::strcmp(v, "0") != 0;
}

inline void desktopRefreshPointerPressedState() {
  gMouseDown = gPhysicalMouseDown || gTouchDown;
}

inline void desktopMapWindowPoint(int windowX, int windowY, int& logicalX, int& logicalY) {
  int windowW = DESKTOP_SCREEN_W;
  int windowH = DESKTOP_SCREEN_H;
  if (gWindow) SDL_GetWindowSize(gWindow, &windowW, &windowH);
  if (windowW < 1) windowW = DESKTOP_SCREEN_W;
  if (windowH < 1) windowH = DESKTOP_SCREEN_H;

  logicalX = (int)(((int64_t)windowX * DESKTOP_SCREEN_W) / windowW);
  logicalY = (int)(((int64_t)windowY * DESKTOP_SCREEN_H) / windowH);
  logicalX = constrain(logicalX, 0, DESKTOP_SCREEN_W - 1);
  logicalY = constrain(logicalY, 0, DESKTOP_SCREEN_H - 1);
}

inline void desktopMapFingerPoint(float normalizedX, float normalizedY, int& logicalX, int& logicalY) {
  logicalX = constrain((int)std::lround(normalizedX * (float)DESKTOP_SCREEN_W), 0, DESKTOP_SCREEN_W - 1);
  logicalY = constrain((int)std::lround(normalizedY * (float)DESKTOP_SCREEN_H), 0, DESKTOP_SCREEN_H - 1);
}

inline void desktopApplyCursorVisibility() {
  if (gDesktopCursorVisible) {
    SDL_Cursor* defaultCursor = SDL_GetDefaultCursor();
    if (defaultCursor) SDL_SetCursor(defaultCursor);
    SDL_ShowCursor(SDL_ENABLE);
#if defined(_WIN32)
    ::SetCursor(::LoadCursor(nullptr, IDC_ARROW));
#endif
    return;
  }

  if (!gInvisibleCursor) {
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, 1, 1, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface) {
      SDL_FillRect(surface, nullptr, SDL_MapRGBA(surface->format, 0, 0, 0, 0));
      gInvisibleCursor = SDL_CreateColorCursor(surface, 0, 0);
      SDL_FreeSurface(surface);
    }
  }
  if (gInvisibleCursor) SDL_SetCursor(gInvisibleCursor);
  SDL_ShowCursor(SDL_DISABLE);
#if defined(_WIN32)
  ::SetCursor(nullptr);
#endif
}

inline void desktopSetCursorVisible(bool visible) {
  if (gDesktopCursorVisible == visible) {
    desktopApplyCursorVisibility();
    return;
  }
  gDesktopCursorVisible = visible;
  desktopTrace("[DESKTOP][INPUT] mouse cursor %s by config.\n", visible ? "visible" : "hidden");
  desktopApplyCursorVisibility();
}

inline bool desktopConsumeWindowRedrawRequest() {
  if (!gDesktopWindowRedrawRequested) return false;
  gDesktopWindowRedrawRequested = false;
  return true;
}

inline void desktopUpdateOutputTransform(bool forceLog = false) {
  if (!gWindow || !gRenderer) return;

  int windowW = 0;
  int windowH = 0;
  int outputW = 0;
  int outputH = 0;
  SDL_GetWindowSize(gWindow, &windowW, &windowH);
  if (SDL_GetRendererOutputSize(gRenderer, &outputW, &outputH) != 0) {
    outputW = windowW;
    outputH = windowH;
  }
  if (windowW < 1 || windowH < 1 || outputW < 1 || outputH < 1) return;

  const bool changed =
      windowW != gLastWindowW || windowH != gLastWindowH ||
      outputW != gLastOutputW || outputH != gLastOutputH;
  if (!changed && !forceLog) return;
  if (changed) gDesktopWindowRedrawRequested = true;

  SDL_RenderSetViewport(gRenderer, nullptr);
  SDL_RenderSetScale(
      gRenderer,
      (float)outputW / (float)DESKTOP_SCREEN_W,
      (float)outputH / (float)DESKTOP_SCREEN_H);

  gLastWindowW = windowW;
  gLastWindowH = windowH;
  gLastOutputW = outputW;
  gLastOutputH = outputH;

  desktopTrace(
      "[DESKTOP][VIDEO] window=%dx%d output=%dx%d logical=%dx%d scale=%.3fx%.3f%s\n",
      windowW, windowH, outputW, outputH, DESKTOP_SCREEN_W, DESKTOP_SCREEN_H,
      (double)outputW / (double)DESKTOP_SCREEN_W,
      (double)outputH / (double)DESKTOP_SCREEN_H,
      (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? " fullscreen" : " windowed");
}

inline void desktopKeyboardQuitOnly() {
#if defined(_WIN32)
#endif
}


#if defined(_WIN32)
inline void desktopWin32CaptureWindowHandle() {
  if (gDesktopHwnd || !gWindow) return;
  SDL_SysWMinfo info;
  SDL_VERSION(&info.version);
  if (SDL_GetWindowWMInfo(gWindow, &info)) {
    gDesktopHwnd = info.info.win.window;
    desktopTrace("[DESKTOP] Win32 HWND captured for non-SDL message pump.\n");
  } else {
    desktopTrace("[DESKTOP][WARN] SDL_GetWindowWMInfo failed: %s\n", SDL_GetError());
  }
}

inline int desktopWin32SignedLowWord(LPARAM v) { return (int)(short)(v & 0xFFFF); }
inline int desktopWin32SignedHighWord(LPARAM v) { return (int)(short)((v >> 16) & 0xFFFF); }

inline bool desktopWin32PumpMessagesNoSDL() {
  desktopWin32CaptureWindowHandle();
  MSG msg;
  bool keepRunning = true;
  while (::PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
    switch (msg.message) {
      case WM_QUIT:
      case WM_CLOSE:
      case WM_DESTROY:
        keepRunning = false;
        break;
      case WM_SETCURSOR:
        desktopApplyCursorVisibility();
        break;
      case WM_PAINT:
      case WM_SIZE:
      case WM_WINDOWPOSCHANGED:
      case WM_DISPLAYCHANGE:
        gDesktopWindowRedrawRequested = true;
        break;
      case WM_MOUSEMOVE:
        if (!gDesktopHwnd || msg.hwnd == gDesktopHwnd) {
          desktopMapWindowPoint(
              desktopWin32SignedLowWord(msg.lParam),
              desktopWin32SignedHighWord(msg.lParam),
              gMouseX, gMouseY);
        }
        break;
      case WM_LBUTTONDOWN:
        if (!gDesktopHwnd || msg.hwnd == gDesktopHwnd) {
          gPhysicalMouseDown = true;
          desktopRefreshPointerPressedState();
          desktopMapWindowPoint(
              desktopWin32SignedLowWord(msg.lParam),
              desktopWin32SignedHighWord(msg.lParam),
              gMouseX, gMouseY);
          if (gDesktopHwnd) ::SetCapture(gDesktopHwnd);
        }
        break;
      case WM_LBUTTONUP:
        if (!gDesktopHwnd || msg.hwnd == gDesktopHwnd || ::GetCapture() == gDesktopHwnd) {
          gPhysicalMouseDown = false;
          desktopRefreshPointerPressedState();
          desktopMapWindowPoint(
              desktopWin32SignedLowWord(msg.lParam),
              desktopWin32SignedHighWord(msg.lParam),
              gMouseX, gMouseY);
          if (::GetCapture() == gDesktopHwnd) ::ReleaseCapture();
        }
        break;
    }
    ::TranslateMessage(&msg);
    ::DispatchMessage(&msg);
    desktopApplyCursorVisibility();
  }

  if (gDesktopHwnd) {
    POINT pt;
    if (::GetCursorPos(&pt) && ::ScreenToClient(gDesktopHwnd, &pt)) {
      int windowW = DESKTOP_SCREEN_W;
      int windowH = DESKTOP_SCREEN_H;
      if (gWindow) SDL_GetWindowSize(gWindow, &windowW, &windowH);
      const bool inside = (pt.x >= 0 && pt.y >= 0 && pt.x < windowW && pt.y < windowH);
      const bool leftDown = ((::GetKeyState(VK_LBUTTON) & 0x8000) != 0);
      if (inside) {
        desktopMapWindowPoint((int)pt.x, (int)pt.y, gMouseX, gMouseY);
        gPhysicalMouseDown = leftDown;
        desktopRefreshPointerPressedState();
      } else if (!leftDown) {
        gPhysicalMouseDown = false;
        desktopRefreshPointerPressedState();
      }
    }
  }

  desktopUpdateOutputTransform();
  desktopApplyCursorVisibility();
  if (!keepRunning) gDesktopRunning = false;
  return keepRunning;
}
#else
inline bool desktopWin32PumpMessagesNoSDL() { return true; }
#endif

inline bool desktopWindowIsFullscreen() {
  return gWindow && ((SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0);
}

inline void desktopToggleFullscreen() {
  if (!gWindow) return;
  if (desktopWindowIsFullscreen()) {
    SDL_SetWindowFullscreen(gWindow, 0);
    SDL_SetWindowSize(gWindow, DESKTOP_SCREEN_W, DESKTOP_SCREEN_H);
    SDL_SetWindowPosition(gWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  } else {
    SDL_SetWindowFullscreen(gWindow, SDL_WINDOW_FULLSCREEN_DESKTOP);
  }
  gLastWindowW = gLastWindowH = gLastOutputW = gLastOutputH = 0;
  desktopUpdateOutputTransform(true);
  desktopApplyCursorVisibility();
}

inline void desktopPollEventsOnly() {
  if (!gWindow) return;
#if defined(_WIN32)
  if (!desktopSdlEventPollingEnabled()) {
    desktopWin32PumpMessagesNoSDL();
    return;
  }
#endif

  static bool touchLogged = false;
  SDL_Event ev;
  while (SDL_PollEvent(&ev)) {
    switch (ev.type) {
      case SDL_QUIT:
        gDesktopRunning = false;
        break;

      case SDL_WINDOWEVENT:
        if (ev.window.event == SDL_WINDOWEVENT_CLOSE) {
          gDesktopRunning = false;
        } else if (
            ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
            ev.window.event == SDL_WINDOWEVENT_RESIZED ||
            ev.window.event == SDL_WINDOWEVENT_MAXIMIZED ||
            ev.window.event == SDL_WINDOWEVENT_RESTORED ||
            ev.window.event == SDL_WINDOWEVENT_SHOWN) {
          gLastWindowW = gLastWindowH = gLastOutputW = gLastOutputH = 0;
          desktopUpdateOutputTransform(true);
          desktopApplyCursorVisibility();
        } else if (ev.window.event == SDL_WINDOWEVENT_EXPOSED) {
          gDesktopWindowRedrawRequested = true;
          desktopApplyCursorVisibility();
        } else if (
            ev.window.event == SDL_WINDOWEVENT_ENTER ||
            ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
          desktopApplyCursorVisibility();
        }
        break;

      case SDL_MOUSEMOTION:
        if (ev.motion.which != SDL_TOUCH_MOUSEID) {
          desktopMapWindowPoint(ev.motion.x, ev.motion.y, gMouseX, gMouseY);
        }
        break;

      case SDL_MOUSEBUTTONDOWN:
        if (ev.button.button == SDL_BUTTON_LEFT && ev.button.which != SDL_TOUCH_MOUSEID) {
          gPhysicalMouseDown = true;
          desktopRefreshPointerPressedState();
          desktopMapWindowPoint(ev.button.x, ev.button.y, gMouseX, gMouseY);
        }
        break;

      case SDL_MOUSEBUTTONUP:
        if (ev.button.button == SDL_BUTTON_LEFT && ev.button.which != SDL_TOUCH_MOUSEID) {
          gPhysicalMouseDown = false;
          desktopRefreshPointerPressedState();
          desktopMapWindowPoint(ev.button.x, ev.button.y, gMouseX, gMouseY);
        }
        break;

      case SDL_FINGERDOWN:
        if (!gTouchDown) {
          gTouchDown = true;
          gActiveFingerId = ev.tfinger.fingerId;
          desktopMapFingerPoint(ev.tfinger.x, ev.tfinger.y, gMouseX, gMouseY);
          desktopRefreshPointerPressedState();
          if (!touchLogged) {
            touchLogged = true;
            desktopTrace("[DESKTOP][INPUT] native touchscreen input active.\n");
          }
        }
        break;

      case SDL_FINGERMOTION:
        if (gTouchDown && ev.tfinger.fingerId == gActiveFingerId) {
          desktopMapFingerPoint(ev.tfinger.x, ev.tfinger.y, gMouseX, gMouseY);
        }
        break;

      case SDL_FINGERUP:
        if (gTouchDown && ev.tfinger.fingerId == gActiveFingerId) {
          desktopMapFingerPoint(ev.tfinger.x, ev.tfinger.y, gMouseX, gMouseY);
          gTouchDown = false;
          gActiveFingerId = 0;
          desktopRefreshPointerPressedState();
        }
        break;

      case SDL_KEYDOWN:
        if (ev.key.keysym.sym == SDLK_ESCAPE || ev.key.keysym.sym == SDLK_q) {
          gDesktopRunning = false;
        } else if (
            ev.key.keysym.sym == SDLK_F11 ||
            (ev.key.keysym.sym == SDLK_RETURN && (ev.key.keysym.mod & KMOD_ALT))) {
          desktopToggleFullscreen();
        }
        break;
    }
  }

  desktopUpdateOutputTransform();
  desktopApplyCursorVisibility();
}

inline bool desktopRunning() {
  desktopPollEventsOnly();
  return gDesktopRunning;
}

inline void desktopShutdown() {
  if (gInvisibleCursor) {
    SDL_FreeCursor(gInvisibleCursor);
    gInvisibleCursor = nullptr;
  }
  if (gRenderer) { SDL_DestroyRenderer(gRenderer); gRenderer = nullptr; }
  if (gWindow) { SDL_DestroyWindow(gWindow); gWindow = nullptr; }
  SDL_Quit();
  if (desktopLogFile()) { std::fflush(desktopLogFile()); std::fclose(desktopLogFile()); desktopLogFile() = nullptr; }
}

class DisplayCompat {
  uint8_t datum_ = TL_DATUM;
  uint8_t font_ = 2;
  uint8_t textSize_ = 1;
  uint16_t fg_ = TFT_WHITE;
  uint16_t bg_ = TFT_BLACK;

  int fontScale() const {
    int base = 1;
    if (font_ >= 4) base = 3;
    else if (font_ >= 2) base = 2;
    return std::max(1, base * (int)textSize_);
  }
  int glyphW() const { return (5 * fontScale()) + fontScale(); }
  int glyphH() const { return 7 * fontScale(); }

  static uint32_t decodeUtf8Codepoint(const String& text, size_t& index) {
    const size_t length = text.length();
    if (index >= length) return 0;

    const uint8_t c0 = (uint8_t)text.charAt(index++);
    if (c0 < 0x80) return c0;

    uint32_t codepoint = 0;
    uint8_t continuationCount = 0;
    if ((c0 & 0xE0) == 0xC0) {
      codepoint = c0 & 0x1F;
      continuationCount = 1;
      if (codepoint < 2) return '?';
    } else if ((c0 & 0xF0) == 0xE0) {
      codepoint = c0 & 0x0F;
      continuationCount = 2;
    } else if ((c0 & 0xF8) == 0xF0) {
      codepoint = c0 & 0x07;
      continuationCount = 3;
    } else {
      return '?';
    }

    for (uint8_t i = 0; i < continuationCount; ++i) {
      if (index >= length) return '?';
      const uint8_t cx = (uint8_t)text.charAt(index);
      if ((cx & 0xC0) != 0x80) return '?';
      ++index;
      codepoint = (codepoint << 6) | (cx & 0x3F);
    }

    if ((continuationCount == 2 && codepoint < 0x800) ||
        (continuationCount == 3 && codepoint < 0x10000) ||
        codepoint > 0x10FFFF ||
        (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
      return '?';
    }
    return codepoint;
  }

  static size_t utf8GlyphCount(const String& text) {
    size_t index = 0;
    size_t count = 0;
    while (index < text.length()) {
      decodeUtf8Codepoint(text, index);
      ++count;
    }
    return count;
  }

  static const uint8_t* glyphRows(uint32_t codepoint) {
    static const uint8_t SPACE[7]={0,0,0,0,0,0,0};
    static const uint8_t EXCL[7]={4,4,4,4,4,0,4};
    static const uint8_t QUOT[7]={10,10,10,0,0,0,0};
    static const uint8_t HASH[7]={10,10,31,10,31,10,10};
    static const uint8_t DOLL[7]={4,15,20,14,5,30,4};
    static const uint8_t PERC[7]={24,25,2,4,8,19,3};
    static const uint8_t AMP[7]={12,18,20,8,21,18,13};
    static const uint8_t APOS[7]={4,4,8,0,0,0,0};
    static const uint8_t LPAREN[7]={2,4,8,8,8,4,2};
    static const uint8_t RPAREN[7]={8,4,2,2,2,4,8};
    static const uint8_t STAR[7]={0,4,21,14,21,4,0};
    static const uint8_t PLUS[7]={0,4,4,31,4,4,0};
    static const uint8_t COMMA[7]={0,0,0,0,4,4,8};
    static const uint8_t MINUS[7]={0,0,0,31,0,0,0};
    static const uint8_t DOT[7]={0,0,0,0,0,12,12};
    static const uint8_t SLASH[7]={1,2,2,4,8,8,16};
    static const uint8_t COLON[7]={0,12,12,0,12,12,0};
    static const uint8_t SEMI[7]={0,12,12,0,4,4,8};
    static const uint8_t LT[7]={2,4,8,16,8,4,2};
    static const uint8_t EQ[7]={0,0,31,0,31,0,0};
    static const uint8_t GT[7]={8,4,2,1,2,4,8};
    static const uint8_t QUEST[7]={14,17,1,2,4,0,4};
    static const uint8_t AT[7]={14,17,23,21,23,16,14};
    static const uint8_t LBR[7]={14,8,8,8,8,8,14};
    static const uint8_t BS[7]={16,8,8,4,2,2,1};
    static const uint8_t RBR[7]={14,2,2,2,2,2,14};
    static const uint8_t CARET[7]={4,10,17,0,0,0,0};
    static const uint8_t UNDER[7]={0,0,0,0,0,0,31};
    static const uint8_t GRAVE[7]={8,4,2,0,0,0,0};
    static const uint8_t LBRACE[7]={2,4,4,8,4,4,2};
    static const uint8_t BAR[7]={4,4,4,4,4,4,4};
    static const uint8_t RBRACE[7]={8,4,4,2,4,4,8};
    static const uint8_t TILDE[7]={0,0,8,21,2,0,0};
    static const uint8_t A_UMLAUT[7]={10,0,14,17,31,17,17};
    static const uint8_t O_UMLAUT[7]={10,0,14,17,17,17,14};
    static const uint8_t U_UMLAUT[7]={10,0,17,17,17,17,14};
    static const uint8_t ESZETT[7]={14,17,18,28,18,17,30};
    static const uint8_t DEGREE[7]={6,9,9,6,0,0,0};
    static const uint8_t D0[7]={14,17,19,21,25,17,14};
    static const uint8_t D1[7]={4,12,4,4,4,4,14};
    static const uint8_t D2[7]={14,17,1,2,4,8,31};
    static const uint8_t D3[7]={30,1,1,14,1,1,30};
    static const uint8_t D4[7]={2,6,10,18,31,2,2};
    static const uint8_t D5[7]={31,16,30,1,1,17,14};
    static const uint8_t D6[7]={6,8,16,30,17,17,14};
    static const uint8_t D7[7]={31,1,2,4,8,8,8};
    static const uint8_t D8[7]={14,17,17,14,17,17,14};
    static const uint8_t D9[7]={14,17,17,15,1,2,12};
    static const uint8_t A[7]={14,17,17,31,17,17,17};
    static const uint8_t B[7]={30,17,17,30,17,17,30};
    static const uint8_t C[7]={14,17,16,16,16,17,14};
    static const uint8_t D[7]={30,17,17,17,17,17,30};
    static const uint8_t E[7]={31,16,16,30,16,16,31};
    static const uint8_t F[7]={31,16,16,30,16,16,16};
    static const uint8_t G[7]={14,17,16,23,17,17,15};
    static const uint8_t H[7]={17,17,17,31,17,17,17};
    static const uint8_t I[7]={14,4,4,4,4,4,14};
    static const uint8_t J[7]={7,2,2,2,18,18,12};
    static const uint8_t K[7]={17,18,20,24,20,18,17};
    static const uint8_t L[7]={16,16,16,16,16,16,31};
    static const uint8_t M[7]={17,27,21,21,17,17,17};
    static const uint8_t N[7]={17,25,21,19,17,17,17};
    static const uint8_t O[7]={14,17,17,17,17,17,14};
    static const uint8_t P[7]={30,17,17,30,16,16,16};
    static const uint8_t Q[7]={14,17,17,17,21,18,13};
    static const uint8_t R[7]={30,17,17,30,20,18,17};
    static const uint8_t S[7]={15,16,16,14,1,1,30};
    static const uint8_t T[7]={31,4,4,4,4,4,4};
    static const uint8_t U[7]={17,17,17,17,17,17,14};
    static const uint8_t V[7]={17,17,17,17,17,10,4};
    static const uint8_t W[7]={17,17,17,21,21,21,10};
    static const uint8_t X[7]={17,17,10,4,10,17,17};
    static const uint8_t Y[7]={17,17,10,4,4,4,4};
    static const uint8_t Z[7]={31,1,2,4,8,16,31};
    switch (codepoint) {
      case 0x00C4: case 0x00E4: return A_UMLAUT;
      case 0x00D6: case 0x00F6: return O_UMLAUT;
      case 0x00DC: case 0x00FC: return U_UMLAUT;
      case 0x00DF: return ESZETT;
      case 0x00B0: return DEGREE;
      case 0x00A0: codepoint = ' '; break;
      case 0x2013: case 0x2014: codepoint = '-'; break;
      case 0x2018: case 0x2019: codepoint = '\''; break;
      case 0x201C: case 0x201D: codepoint = '"'; break;
      default: break;
    }
    char ch = codepoint <= 0x7F ? (char)codepoint : '?';
    if (ch >= 'a' && ch <= 'z') ch = (char)std::toupper((unsigned char)ch);
    switch (ch) {
      case ' ': return SPACE; case '!': return EXCL; case '"': return QUOT; case '#': return HASH;
      case '$': return DOLL; case '%': return PERC; case '&': return AMP; case '\'': return APOS;
      case '(': return LPAREN; case ')': return RPAREN; case '*': return STAR; case '+': return PLUS;
      case ',': return COMMA; case '-': return MINUS; case '.': return DOT; case '/': return SLASH;
      case ':': return COLON; case ';': return SEMI; case '<': return LT; case '=': return EQ;
      case '>': return GT; case '?': return QUEST; case '@': return AT; case '[': return LBR;
      case '\\': return BS; case ']': return RBR; case '^': return CARET; case '_': return UNDER;
      case '`': return GRAVE; case '{': return LBRACE; case '|': return BAR; case '}': return RBRACE;
      case '~': return TILDE;
      case '0': return D0; case '1': return D1; case '2': return D2; case '3': return D3; case '4': return D4;
      case '5': return D5; case '6': return D6; case '7': return D7; case '8': return D8; case '9': return D9;
      case 'A': return A; case 'B': return B; case 'C': return C; case 'D': return D; case 'E': return E;
      case 'F': return F; case 'G': return G; case 'H': return H; case 'I': return I; case 'J': return J;
      case 'K': return K; case 'L': return L; case 'M': return M; case 'N': return N; case 'O': return O;
      case 'P': return P; case 'Q': return Q; case 'R': return R; case 'S': return S; case 'T': return T;
      case 'U': return U; case 'V': return V; case 'W': return W; case 'X': return X; case 'Y': return Y; case 'Z': return Z;
      default: return QUEST;
    }
  }
  void drawGlyphBitmap(uint32_t codepoint, int x, int y, uint16_t color) {
    if (codepoint == ' ' || codepoint == 0x00A0) return;
    const int scale = fontScale();
    const uint8_t* rows = glyphRows(codepoint);
    sdlSetColor565(color);
    for (int row = 0; row < 7; ++row) {
      for (int col = 0; col < 5; ++col) {
        if (rows[row] & (1u << (4 - col))) {
          SDL_Rect r { x + col * scale, y + row * scale, scale, scale };
          SDL_RenderFillRect(gRenderer, &r);
        }
      }
    }
  }
public:
  void init() {
    if (!gWindow) {
      desktopInitLog();
      SDL_SetMainReady();
      SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
      SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
      SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
      if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        desktopTrace("[DESKTOP][FATAL] SDL_Init failed: %s\n", SDL_GetError());
        gDesktopRunning = false;
        return;
      }
      Uint32 windowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
      if (desktopFullscreenEnabled()) windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
      gWindow = SDL_CreateWindow(
          "MMDVM-Display - Desktop",
          SDL_WINDOWPOS_CENTERED,
          SDL_WINDOWPOS_CENTERED,
          DESKTOP_SCREEN_W,
          DESKTOP_SCREEN_H,
          windowFlags);
      if (!gWindow) {
        desktopTrace("[DESKTOP][FATAL] SDL_CreateWindow failed: %s\n", SDL_GetError());
        gDesktopRunning = false;
        return;
      }
      const char* useAccel = std::getenv("MMDVM_DESKTOP_ACCEL");
      if (useAccel && std::strcmp(useAccel, "0") != 0) {
        gRenderer = SDL_CreateRenderer(gWindow, -1, SDL_RENDERER_ACCELERATED);
      }
      if (!gRenderer) gRenderer = SDL_CreateRenderer(gWindow, -1, SDL_RENDERER_SOFTWARE);
      if (!gRenderer) {
        desktopTrace("[DESKTOP][FATAL] SDL renderer creation failed: %s\n", SDL_GetError());
        gDesktopRunning = false;
        return;
      } else {
        desktopTrace("[DESKTOP] SDL renderer ready (%s).\n", (useAccel && std::strcmp(useAccel, "0") != 0) ? "accelerated" : "software");
      }
      desktopUpdateOutputTransform(true);
      desktopApplyCursorVisibility();
    }
    fillScreen(TFT_BLACK);
    flush();
  }
  bool ready() const { return gRenderer != nullptr; }
  void setRotation(uint8_t) {}
  int16_t width() const { return DESKTOP_SCREEN_W; }
  int16_t height() const { return DESKTOP_SCREEN_H; }
  void flush() {
    if (ready()) {
      desktopPollEventsOnly();
      desktopUpdateOutputTransform();
      desktopApplyCursorVisibility();
      SDL_RenderPresent(gRenderer);
    }
  }
  void setTextWrap(bool) {}
  void setTextDatum(uint8_t d) { datum_ = d; }
  void setTextFont(uint8_t f) { font_ = f ? f : 1; }
  void setTextSize(uint8_t s) { textSize_ = s ? s : 1; }
  void setTextColor(uint16_t fg, uint16_t bg = TFT_BLACK) { fg_ = fg; bg_ = bg; }
  int16_t textWidth(const String& s) { return (int16_t)(utf8GlyphCount(s) * (size_t)glyphW()); }

  void fillScreen(uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_RenderClear(gRenderer); }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_Rect r{x,y,w,h}; SDL_RenderFillRect(gRenderer,&r); }
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_Rect r{x,y,w,h}; SDL_RenderDrawRect(gRenderer,&r); }
  void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t, uint16_t c) { drawRect(x,y,w,h,c); }
  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t, uint16_t c) { fillRect(x,y,w,h,c); }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_RenderDrawLine(gRenderer, x, y, x + w - 1, y); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_RenderDrawLine(gRenderer, x, y, x, y + h - 1); }
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_RenderDrawLine(gRenderer, x0, y0, x1, y1); }
  void drawPixel(int16_t x, int16_t y, uint16_t c) { if (!ready()) return; sdlSetColor565(c); SDL_RenderDrawPoint(gRenderer, x, y); }
  void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t c) { if (!ready()) return; sdlSetColor565(c); for (int y=-r;y<=r;y++) for (int x=-r;x<=r;x++) if (x*x+y*y<=r*r) SDL_RenderDrawPoint(gRenderer,x0+x,y0+y); }
  void drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t c) { if (!ready()) return; sdlSetColor565(c); for (int a=0;a<360;a+=4) { double rad=a*3.141592653589793/180.0; SDL_RenderDrawPoint(gRenderer,x0+(int)(std::cos(rad)*r),y0+(int)(std::sin(rad)*r)); } }
  void pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t* data) {
    if (!data || !ready() || w <= 0 || h <= 0) return;
    SDL_Texture* texture = SDL_CreateTexture(gRenderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (texture) {
      if (SDL_UpdateTexture(texture, nullptr, data, (int)w * (int)sizeof(uint16_t)) == 0) {
        SDL_Rect dst { x, y, w, h };
        SDL_RenderCopy(gRenderer, texture, nullptr, &dst);
        SDL_DestroyTexture(texture);
        return;
      }
      SDL_DestroyTexture(texture);
    }
    for (int yy=0; yy<h; ++yy) for (int xx=0; xx<w; ++xx) drawPixel(x+xx, y+yy, data[yy*w+xx]);
  }
  void pushLvglArea(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t* data) { pushImage(x,y,w,h,data); }
  void startWrite() {}
  void endWrite() {}
  int16_t drawString(const String& text, int16_t x, int16_t y) {
    if (!ready()) return 0;
    int w = textWidth(text);
    int h = glyphH();
    int sx = x, sy = y;
    if (datum_ == TC_DATUM || datum_ == MC_DATUM) sx -= w / 2;
    else if (datum_ == TR_DATUM || datum_ == MR_DATUM) sx -= w;
    if (datum_ == ML_DATUM || datum_ == MC_DATUM || datum_ == MR_DATUM) sy -= h / 2;
    fillRect(sx, sy, w, h, bg_);
    size_t byteIndex = 0;
    int glyphIndex = 0;
    while (byteIndex < text.length()) {
      const uint32_t codepoint = decodeUtf8Codepoint(text, byteIndex);
      drawGlyphBitmap(codepoint, sx + glyphIndex * glyphW(), sy, fg_);
      ++glyphIndex;
    }
    return w;
  }
};

class TouchCompat {
public:
  void begin(SPIClass&) {}
  void setRotation(uint8_t) {}
  bool touched() { desktopPollEventsOnly(); return gMouseDown; }
  TS_Point getPoint() { desktopPollEventsOnly(); return TS_Point((int16_t)gMouseX, (int16_t)gMouseY, gMouseDown ? 1 : 0); }
};

