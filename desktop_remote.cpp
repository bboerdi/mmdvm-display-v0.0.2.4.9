#if defined(_WIN32) && defined(__GNUC__) && !defined(_MSC_VER)
extern "C" {
    int at_quick_exit(void (*func)(void));
    void quick_exit(int status) __attribute__((__noreturn__));
    struct timespec;
    int timespec_get(struct timespec* ts, int base);
}
#endif

#if defined(_WIN32) && defined(__GNUC__) && !defined(_MSC_VER) && defined(MMDVM_REMOTE_MINGW_CRT_SHIM)
#ifndef __cdecl
#define __cdecl __attribute__((__cdecl__))
#endif
extern "C" {
    typedef int (__cdecl *mmdvm_remote_pifv)(void);
    typedef void (__cdecl *mmdvm_remote_pvfv)(void);

    int __cdecl _initterm_e(mmdvm_remote_pifv* first, mmdvm_remote_pifv* last) {
        for (; first != last; ++first) {
            if (*first) {
                const int result = (**first)();
                if (result != 0) return result;
            }
        }
        return 0;
    }

    int __cdecl _crt_atexit(mmdvm_remote_pvfv) {
        return 0;
    }
}
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/core.hpp>
#endif

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #include <objidl.h>
  #include <gdiplus.h>
  #ifdef _MSC_VER
    #pragma comment(lib, "ws2_32.lib")
  #endif
  using socket_t = SOCKET;
  static constexpr socket_t INVALID_SOCKET_VALUE = INVALID_SOCKET;
#else
  #include <arpa/inet.h>
  #include <netdb.h>
  #include <sys/socket.h>
  #include <sys/types.h>
  #include <sys/time.h>
  #include <unistd.h>
  #include <netinet/tcp.h>
  #include <X11/Xlib.h>
  #include <X11/Xutil.h>
  #include <X11/extensions/Xinerama.h>
  using socket_t = int;
  static constexpr socket_t INVALID_SOCKET_VALUE = -1;
#endif

struct Config {
    std::string esp32_ip = "192.168.0.1";
    int esp32_port = 81;
    int monitor_number = 2;
    int target_fps = 12;
    int jpeg_quality = 35;
    std::size_t chunk_size = 4096 * 2;
    int output_width = 320;
    int output_height = 240;
};

static std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto first = s.find_first_not_of(ws);
    if (first == std::string::npos) return "";
    const auto last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}

static Config load_config(const std::string& path) {
    Config cfg;
    std::ifstream in(path);
    if (!in) {
        std::cerr << "config.txt not found; using default ESP32_IP=" << cfg.esp32_ip
                  << " ESP32_PORT=" << cfg.esp32_port << "\n";
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        const auto hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        line = trim(line);
        if (line.empty()) continue;

        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = trim(line.substr(0, eq));
        std::string value = trim(line.substr(eq + 1));
        if (value.size() >= 2 &&
            ((value.front() == '"' && value.back() == '"') ||
             (value.front() == '\'' && value.back() == '\''))) {
            value = value.substr(1, value.size() - 2);
        }

        try {
            if (key == "ESP32_IP") cfg.esp32_ip = value;
            else if (key == "ESP32_PORT") cfg.esp32_port = std::stoi(value);
            else if (key == "MONITOR_NUMBER") cfg.monitor_number = std::stoi(value);
            else if (key == "TARGET_FPS") cfg.target_fps = std::stoi(value);
            else if (key == "JPEG_QUALITY") cfg.jpeg_quality = std::stoi(value);
            else if (key == "CHUNK_SIZE") cfg.chunk_size = static_cast<std::size_t>(std::stoul(value));
            else if (key == "OUTPUT_WIDTH") cfg.output_width = std::stoi(value);
            else if (key == "OUTPUT_HEIGHT") cfg.output_height = std::stoi(value);
        } catch (const std::exception& e) {
            std::cerr << "Ignoring invalid config value for " << key << ": " << value << "\n";
        }
    }

    cfg.esp32_port = std::max(1, std::min(65535, cfg.esp32_port));
    cfg.monitor_number = std::max(1, cfg.monitor_number);
    cfg.target_fps = std::max(1, cfg.target_fps);
    cfg.jpeg_quality = std::max(1, std::min(100, cfg.jpeg_quality));
    cfg.chunk_size = std::max<std::size_t>(1, cfg.chunk_size);
    cfg.output_width = std::max(1, cfg.output_width);
    cfg.output_height = std::max(1, cfg.output_height);
    return cfg;
}

static std::string base64_encode(const std::vector<std::uint8_t>& data) {
    static const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((data.size() + 2) / 3) * 4);

    for (std::size_t i = 0; i < data.size(); i += 3) {
        const std::uint32_t b0 = data[i];
        const std::uint32_t b1 = (i + 1 < data.size()) ? data[i + 1] : 0;
        const std::uint32_t b2 = (i + 2 < data.size()) ? data[i + 2] : 0;
        const std::uint32_t triple = (b0 << 16) | (b1 << 8) | b2;

        out.push_back(table[(triple >> 18) & 0x3F]);
        out.push_back(table[(triple >> 12) & 0x3F]);
        out.push_back(i + 1 < data.size() ? table[(triple >> 6) & 0x3F] : '=');
        out.push_back(i + 2 < data.size() ? table[triple & 0x3F] : '=');
    }
    return out;
}

static std::vector<std::uint8_t> random_bytes(std::size_t n) {
    std::vector<std::uint8_t> out(n);
    std::random_device rd;
    for (auto& b : out) b = static_cast<std::uint8_t>(rd() & 0xFF);
    return out;
}

class TcpSocket {
public:
    TcpSocket() = default;
    ~TcpSocket() { close(); }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    bool connect_to(const std::string& host, int port) {
#ifdef _WIN32
        static std::once_flag wsa_once;
        static bool wsa_ok = false;
        std::call_once(wsa_once, []() {
            WSADATA wsa_data{};
            wsa_ok = (WSAStartup(MAKEWORD(2, 2), &wsa_data) == 0);
        });
        if (!wsa_ok) throw std::runtime_error("WSAStartup failed");
#endif

        close();

        struct addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;

        struct addrinfo* result = nullptr;
        const std::string port_str = std::to_string(port);
        const int gai = getaddrinfo(host.c_str(), port_str.c_str(), &hints, &result);
        if (gai != 0) {
            std::cerr << "getaddrinfo failed for " << host << ":" << port << "\n";
            return false;
        }

        for (auto* rp = result; rp != nullptr; rp = rp->ai_next) {
            socket_t s = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
            if (s == INVALID_SOCKET_VALUE) continue;
            if (::connect(s, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0) {
                sock_ = s;
                set_socket_timeouts(3000);
                freeaddrinfo(result);
                return true;
            }
#ifdef _WIN32
            closesocket(s);
#else
            ::close(s);
#endif
        }

        freeaddrinfo(result);
        return false;
    }

    bool send_all(const void* data, std::size_t len) {
        const auto* p = static_cast<const char*>(data);
        while (len > 0) {
#ifdef _WIN32
            const int sent = ::send(sock_, p, static_cast<int>(std::min<std::size_t>(len, 65536)), 0);
#else
            const ssize_t sent = ::send(sock_, p, len, 0);
#endif
            if (sent <= 0) return false;
            p += sent;
            len -= static_cast<std::size_t>(sent);
        }
        return true;
    }

    int recv_some(void* data, std::size_t len) {
#ifdef _WIN32
        return ::recv(sock_, static_cast<char*>(data), static_cast<int>(len), 0);
#else
        return static_cast<int>(::recv(sock_, data, len, 0));
#endif
    }

    bool valid() const { return sock_ != INVALID_SOCKET_VALUE; }

    void close() {
        if (sock_ == INVALID_SOCKET_VALUE) return;
#ifdef _WIN32
        shutdown(sock_, SD_BOTH);
        closesocket(sock_);
#else
        shutdown(sock_, SHUT_RDWR);
        ::close(sock_);
#endif
        sock_ = INVALID_SOCKET_VALUE;
    }

private:
    void set_socket_timeouts(int timeout_ms) {
        if (sock_ == INVALID_SOCKET_VALUE) return;
#ifdef _WIN32
        DWORD tv = static_cast<DWORD>(timeout_ms);
        setsockopt(sock_, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&tv), sizeof(tv));
        setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof(tv));
        BOOL one = TRUE;
        setsockopt(sock_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof(one));
#else
        struct timeval tv{};
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        setsockopt(sock_, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        int one = 1;
        setsockopt(sock_, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
#endif
    }

    socket_t sock_ = INVALID_SOCKET_VALUE;
};

class WebSocketClient {
public:
    bool connect(const std::string& host, int port) {
        if (!tcp_.connect_to(host, port)) return false;

        const std::string key = base64_encode(random_bytes(16));
        std::ostringstream request;
        request << "GET / HTTP/1.1\r\n"
                << "Host: " << host << ":" << port << "\r\n"
                << "Upgrade: websocket\r\n"
                << "Connection: Upgrade\r\n"
                << "Sec-WebSocket-Key: " << key << "\r\n"
                << "Sec-WebSocket-Version: 13\r\n"
                << "\r\n";

        const std::string req = request.str();
        if (!tcp_.send_all(req.data(), req.size())) return false;

        std::string response;
        char buffer[1024];
        while (response.find("\r\n\r\n") == std::string::npos) {
            const int n = tcp_.recv_some(buffer, sizeof(buffer));
            if (n <= 0) return false;
            response.append(buffer, buffer + n);
            if (response.size() > 8192) return false;
        }

        return response.find(" 101 ") != std::string::npos ||
               response.find(" 101\r\n") != std::string::npos ||
               response.find("HTTP/1.1 101") != std::string::npos;
    }

    bool send_text(const std::string& text) {
        return send_frame(0x1, reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    }

    bool send_binary(const std::vector<std::uint8_t>& data) {
        return send_frame(0x2, data.data(), data.size());
    }

    bool send_binary(const std::uint8_t* data, std::size_t len) {
        return send_frame(0x2, data, len);
    }

    bool read_text_message(std::string& out) {
        out.clear();
        while (true) {
            std::uint8_t opcode = 0;
            std::vector<std::uint8_t> payload;
            if (!read_frame(opcode, payload)) return false;

            if (opcode == 0x1) {
                out.assign(payload.begin(), payload.end());
                return true;
            }
            if (opcode == 0x8) {
                return false;
            }
            if (opcode == 0x9) {
                send_frame(0xA, payload.data(), payload.size());
            }
        }
    }

    void close() { tcp_.close(); }

private:
    bool send_frame(std::uint8_t opcode, const std::uint8_t* payload, std::size_t len) {
        std::lock_guard<std::mutex> lock(write_mutex_);

        std::vector<std::uint8_t> frame;
        frame.reserve(len + 16);
        frame.push_back(static_cast<std::uint8_t>(0x80 | (opcode & 0x0F)));

        const std::uint8_t mask_bit = 0x80;
        if (len <= 125) {
            frame.push_back(static_cast<std::uint8_t>(mask_bit | len));
        } else if (len <= 65535) {
            frame.push_back(mask_bit | 126);
            frame.push_back(static_cast<std::uint8_t>((len >> 8) & 0xFF));
            frame.push_back(static_cast<std::uint8_t>(len & 0xFF));
        } else {
            frame.push_back(mask_bit | 127);
            for (int i = 7; i >= 0; --i) {
                frame.push_back(static_cast<std::uint8_t>((static_cast<std::uint64_t>(len) >> (8 * i)) & 0xFF));
            }
        }

        const auto mask = random_bytes(4);
        frame.insert(frame.end(), mask.begin(), mask.end());
        for (std::size_t i = 0; i < len; ++i) {
            frame.push_back(static_cast<std::uint8_t>(payload[i] ^ mask[i % 4]));
        }

        return tcp_.send_all(frame.data(), frame.size());
    }

    bool recv_exact(void* data, std::size_t len) {
        auto* p = static_cast<std::uint8_t*>(data);
        while (len > 0) {
            const int n = tcp_.recv_some(p, len);
            if (n <= 0) return false;
            p += n;
            len -= static_cast<std::size_t>(n);
        }
        return true;
    }

    bool read_frame(std::uint8_t& opcode, std::vector<std::uint8_t>& payload) {
        std::uint8_t header[2];
        if (!recv_exact(header, 2)) return false;

        opcode = header[0] & 0x0F;
        const bool masked = (header[1] & 0x80) != 0;
        std::uint64_t len = header[1] & 0x7F;

        if (len == 126) {
            std::uint8_t ext[2];
            if (!recv_exact(ext, 2)) return false;
            len = (static_cast<std::uint64_t>(ext[0]) << 8) | ext[1];
        } else if (len == 127) {
            std::uint8_t ext[8];
            if (!recv_exact(ext, 8)) return false;
            len = 0;
            for (std::uint8_t b : ext) len = (len << 8) | b;
        }

        if (len > 16 * 1024 * 1024) return false;

        std::uint8_t mask[4] = {0, 0, 0, 0};
        if (masked && !recv_exact(mask, 4)) return false;

        payload.resize(static_cast<std::size_t>(len));
        if (len > 0 && !recv_exact(payload.data(), payload.size())) return false;

        if (masked) {
            for (std::size_t i = 0; i < payload.size(); ++i) {
                payload[i] = static_cast<std::uint8_t>(payload[i] ^ mask[i % 4]);
            }
        }
        return true;
    }

    TcpSocket tcp_;
    std::mutex write_mutex_;
};

struct MonitorRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

#ifdef _WIN32
static BOOL CALLBACK enum_monitor_proc(HMONITOR hmon, HDC, LPRECT, LPARAM data) {
    auto* monitors = reinterpret_cast<std::vector<MonitorRect>*>(data);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (GetMonitorInfo(hmon, &info)) {
        RECT r = info.rcMonitor;
        monitors->push_back({r.left, r.top, r.right - r.left, r.bottom - r.top});
    }
    return TRUE;
}

class GdiplusSession {
public:
    GdiplusSession() {
        Gdiplus::GdiplusStartupInput input;
        const Gdiplus::Status status = Gdiplus::GdiplusStartup(&token_, &input, nullptr);
        if (status != Gdiplus::Ok) {
            throw std::runtime_error("GDI+ startup failed");
        }
    }

    ~GdiplusSession() {
        if (token_ != 0) {
            Gdiplus::GdiplusShutdown(token_);
        }
    }

    GdiplusSession(const GdiplusSession&) = delete;
    GdiplusSession& operator=(const GdiplusSession&) = delete;

private:
    ULONG_PTR token_ = 0;
};

static int get_encoder_clsid(const wchar_t* mime_type, CLSID* clsid) {
    UINT encoder_count = 0;
    UINT encoder_bytes = 0;
    Gdiplus::GetImageEncodersSize(&encoder_count, &encoder_bytes);
    if (encoder_bytes == 0 || encoder_count == 0) return -1;

    std::vector<std::uint8_t> storage(encoder_bytes);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(storage.data());
    if (Gdiplus::GetImageEncoders(encoder_count, encoder_bytes, encoders) != Gdiplus::Ok) return -1;

    for (UINT i = 0; i < encoder_count; ++i) {
        if (encoders[i].MimeType && std::wcscmp(encoders[i].MimeType, mime_type) == 0) {
            *clsid = encoders[i].Clsid;
            return static_cast<int>(i);
        }
    }
    return -1;
}
#endif

class ScreenCapturer {
public:
    explicit ScreenCapturer(int monitor_number) : monitor_number_(monitor_number) {
#ifndef _WIN32
        XInitThreads();
        display_ = XOpenDisplay(nullptr);
        if (!display_) throw std::runtime_error("Could not open X11 display. Are you running under X11?");
#endif
        rect_ = get_monitor_rect();
        std::cout << "Capture started: Display " << monitor_number_
                  << " (" << rect_.width << "x" << rect_.height
                  << " at " << rect_.x << "," << rect_.y << ")\n";
    }

    ~ScreenCapturer() {
#ifndef _WIN32
        if (display_) XCloseDisplay(display_);
#endif
    }

    MonitorRect rect() const { return rect_; }

    std::vector<std::uint8_t> capture_rgb565(int output_width, int output_height) {
#ifdef _WIN32
        HDC screen_dc = GetDC(nullptr);
        if (!screen_dc) throw std::runtime_error("GetDC failed");

        HDC source_dc = CreateCompatibleDC(screen_dc);
        HDC resized_dc = CreateCompatibleDC(screen_dc);
        HBITMAP source_bitmap = CreateCompatibleBitmap(screen_dc, rect_.width, rect_.height);
        HBITMAP resized_bitmap = CreateCompatibleBitmap(screen_dc, output_width, output_height);
        if (!source_dc || !resized_dc || !source_bitmap || !resized_bitmap) {
            if (source_bitmap) DeleteObject(source_bitmap);
            if (resized_bitmap) DeleteObject(resized_bitmap);
            if (source_dc) DeleteDC(source_dc);
            if (resized_dc) DeleteDC(resized_dc);
            ReleaseDC(nullptr, screen_dc);
            throw std::runtime_error("CreateCompatibleDC/CreateCompatibleBitmap failed");
        }

        HGDIOBJ old_source = SelectObject(source_dc, source_bitmap);
        HGDIOBJ old_resized = SelectObject(resized_dc, resized_bitmap);
        bool ok = BitBlt(source_dc, 0, 0, rect_.width, rect_.height,
                         screen_dc, rect_.x, rect_.y, SRCCOPY | CAPTUREBLT) != 0;
        if (ok) {
            SetStretchBltMode(resized_dc, HALFTONE);
            SetBrushOrgEx(resized_dc, 0, 0, nullptr);
            ok = StretchBlt(resized_dc, 0, 0, output_width, output_height,
                            source_dc, 0, 0, rect_.width, rect_.height, SRCCOPY) != 0;
        }

        SelectObject(resized_dc, old_resized);

        std::vector<std::uint8_t> bgra;
        if (ok) {
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = output_width;
            bmi.bmiHeader.biHeight = -output_height;
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            bgra.resize(static_cast<std::size_t>(output_width) * static_cast<std::size_t>(output_height) * 4U);
            ok = GetDIBits(screen_dc, resized_bitmap, 0, static_cast<UINT>(output_height),
                           bgra.data(), &bmi, DIB_RGB_COLORS) != 0;
        }

        SelectObject(source_dc, old_source);
        DeleteObject(source_bitmap);
        DeleteObject(resized_bitmap);
        DeleteDC(source_dc);
        DeleteDC(resized_dc);
        ReleaseDC(nullptr, screen_dc);
        if (!ok || bgra.empty()) throw std::runtime_error("Windows RGB565 capture failed");

        std::vector<std::uint8_t> rgb565(static_cast<std::size_t>(output_width) * static_cast<std::size_t>(output_height) * 2U);
        for (std::size_t i = 0, p = 0; i < bgra.size(); i += 4U, p += 2U) {
            const std::uint8_t b = bgra[i + 0U];
            const std::uint8_t g = bgra[i + 1U];
            const std::uint8_t r = bgra[i + 2U];
            const std::uint16_t pixel = static_cast<std::uint16_t>(((r & 0xF8U) << 8) |
                                                                   ((g & 0xFCU) << 3) |
                                                                   (b >> 3));
            rgb565[p + 0U] = static_cast<std::uint8_t>(pixel >> 8);
            rgb565[p + 1U] = static_cast<std::uint8_t>(pixel & 0xFFU);
        }
        return rgb565;
#else
        cv::Mat screen = capture_bgr();
        cv::Mat resized;
        cv::resize(screen, resized, cv::Size(output_width, output_height), 0, 0, cv::INTER_LINEAR);
        std::vector<std::uint8_t> rgb565(static_cast<std::size_t>(output_width) * static_cast<std::size_t>(output_height) * 2U);
        std::size_t p = 0;
        for (int y = 0; y < resized.rows; ++y) {
            const auto* row = resized.ptr<cv::Vec3b>(y);
            for (int x = 0; x < resized.cols; ++x) {
                const std::uint8_t b = row[x][0];
                const std::uint8_t g = row[x][1];
                const std::uint8_t r = row[x][2];
                const std::uint16_t pixel = static_cast<std::uint16_t>(((r & 0xF8U) << 8) |
                                                                       ((g & 0xFCU) << 3) |
                                                                       (b >> 3));
                rgb565[p++] = static_cast<std::uint8_t>(pixel >> 8);
                rgb565[p++] = static_cast<std::uint8_t>(pixel & 0xFFU);
            }
        }
        return rgb565;
#endif
    }

#ifdef _WIN32
    std::vector<std::uint8_t> capture_jpeg(int output_width, int output_height, int jpeg_quality) {
        HDC screen_dc = GetDC(nullptr);
        if (!screen_dc) throw std::runtime_error("GetDC failed");

        HDC source_dc = CreateCompatibleDC(screen_dc);
        HDC resized_dc = CreateCompatibleDC(screen_dc);
        HBITMAP source_bitmap = CreateCompatibleBitmap(screen_dc, rect_.width, rect_.height);
        HBITMAP resized_bitmap = CreateCompatibleBitmap(screen_dc, output_width, output_height);
        if (!source_dc || !resized_dc || !source_bitmap || !resized_bitmap) {
            if (source_bitmap) DeleteObject(source_bitmap);
            if (resized_bitmap) DeleteObject(resized_bitmap);
            if (source_dc) DeleteDC(source_dc);
            if (resized_dc) DeleteDC(resized_dc);
            ReleaseDC(nullptr, screen_dc);
            throw std::runtime_error("CreateCompatibleDC/CreateCompatibleBitmap failed");
        }

        HGDIOBJ old_source = SelectObject(source_dc, source_bitmap);
        HGDIOBJ old_resized = SelectObject(resized_dc, resized_bitmap);

        bool ok = BitBlt(source_dc, 0, 0, rect_.width, rect_.height,
                         screen_dc, rect_.x, rect_.y, SRCCOPY | CAPTUREBLT) != 0;
        if (ok) {
            SetStretchBltMode(resized_dc, HALFTONE);
            SetBrushOrgEx(resized_dc, 0, 0, nullptr);
            ok = StretchBlt(resized_dc, 0, 0, output_width, output_height,
                            source_dc, 0, 0, rect_.width, rect_.height, SRCCOPY) != 0;
        }

        std::vector<std::uint8_t> jpeg_data;
        if (ok) {
            Gdiplus::Bitmap bitmap(resized_bitmap, nullptr);
            CLSID jpeg_clsid{};
            if (get_encoder_clsid(L"image/jpeg", &jpeg_clsid) < 0) {
                ok = false;
            } else {
                ULONG quality = static_cast<ULONG>(std::max(1, std::min(100, jpeg_quality)));
                Gdiplus::EncoderParameters params{};
                params.Count = 1;
                params.Parameter[0].Guid = Gdiplus::EncoderQuality;
                params.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
                params.Parameter[0].NumberOfValues = 1;
                params.Parameter[0].Value = &quality;

                IStream* stream = nullptr;
                if (CreateStreamOnHGlobal(nullptr, TRUE, &stream) != S_OK || !stream) {
                    ok = false;
                } else {
                    const Gdiplus::Status status = bitmap.Save(stream, &jpeg_clsid, &params);
                    if (status == Gdiplus::Ok) {
                        HGLOBAL global = nullptr;
                        if (GetHGlobalFromStream(stream, &global) == S_OK && global) {
                            const SIZE_T size = GlobalSize(global);
                            const void* bytes = GlobalLock(global);
                            if (bytes && size > 0) {
                                const auto* p = static_cast<const std::uint8_t*>(bytes);
                                jpeg_data.assign(p, p + size);
                            }
                            if (bytes) GlobalUnlock(global);
                        }
                    }
                    stream->Release();
                }
            }
        }

        SelectObject(source_dc, old_source);
        SelectObject(resized_dc, old_resized);
        DeleteObject(source_bitmap);
        DeleteObject(resized_bitmap);
        DeleteDC(source_dc);
        DeleteDC(resized_dc);
        ReleaseDC(nullptr, screen_dc);

        if (!ok || jpeg_data.empty()) throw std::runtime_error("Windows GDI+ JPEG encoding failed");
        return jpeg_data;
    }
#else
    cv::Mat capture_bgr() {
        std::lock_guard<std::mutex> lock(x11_mutex_);
        Window root = DefaultRootWindow(display_);
        XImage* img = XGetImage(display_, root, rect_.x, rect_.y,
                                static_cast<unsigned int>(rect_.width),
                                static_cast<unsigned int>(rect_.height),
                                AllPlanes, ZPixmap);
        if (!img) throw std::runtime_error("XGetImage failed");

        cv::Mat bgr(rect_.height, rect_.width, CV_8UC3);
        const int r_shift = mask_shift(img->red_mask);
        const int g_shift = mask_shift(img->green_mask);
        const int b_shift = mask_shift(img->blue_mask);
        const int r_bits = mask_bits(img->red_mask);
        const int g_bits = mask_bits(img->green_mask);
        const int b_bits = mask_bits(img->blue_mask);

        for (int y = 0; y < rect_.height; ++y) {
            auto* row = bgr.ptr<cv::Vec3b>(y);
            for (int x = 0; x < rect_.width; ++x) {
                const unsigned long pixel = XGetPixel(img, x, y);
                const auto r = scale_to_8bit((pixel & img->red_mask) >> r_shift, r_bits);
                const auto g = scale_to_8bit((pixel & img->green_mask) >> g_shift, g_bits);
                const auto b = scale_to_8bit((pixel & img->blue_mask) >> b_shift, b_bits);
                row[x] = cv::Vec3b(b, g, r);
            }
        }

        XDestroyImage(img);
        return bgr;
    }
#endif

    void move_mouse_from_touch(int touch_x, int touch_y, int touch_width, int touch_height) {
        const int target_x = rect_.x + static_cast<int>((static_cast<double>(touch_x) / touch_width) * rect_.width);
        const int target_y = rect_.y + static_cast<int>((static_cast<double>(touch_y) / touch_height) * rect_.height);

#ifdef _WIN32
        SetCursorPos(target_x, target_y);
#else
        std::lock_guard<std::mutex> lock(x11_mutex_);
        XWarpPointer(display_, None, DefaultRootWindow(display_), 0, 0, 0, 0, target_x, target_y);
        XFlush(display_);
#endif
    }

private:
    MonitorRect get_monitor_rect() {
#ifdef _WIN32
        std::vector<MonitorRect> monitors;
        EnumDisplayMonitors(nullptr, nullptr, enum_monitor_proc, reinterpret_cast<LPARAM>(&monitors));
        if (!monitors.empty()) {
            const int index = std::min<int>(monitor_number_ - 1, static_cast<int>(monitors.size()) - 1);
            return monitors[index];
        }
        return {GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN),
                GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN)};
#else
        std::lock_guard<std::mutex> lock(x11_mutex_);
        int screen_count = 0;
        XineramaScreenInfo* screens = nullptr;
        if (XineramaIsActive(display_)) {
            screens = XineramaQueryScreens(display_, &screen_count);
        }

        if (screens && screen_count > 0) {
            const int index = std::min<int>(monitor_number_ - 1, screen_count - 1);
            MonitorRect r{screens[index].x_org, screens[index].y_org,
                          screens[index].width, screens[index].height};
            XFree(screens);
            return r;
        }

        const int screen = DefaultScreen(display_);
        return {0, 0, DisplayWidth(display_, screen), DisplayHeight(display_, screen)};
#endif
    }

#ifndef _WIN32
    static int mask_shift(unsigned long mask) {
        int shift = 0;
        while (mask && ((mask & 1UL) == 0)) {
            ++shift;
            mask >>= 1;
        }
        return shift;
    }

    static int mask_bits(unsigned long mask) {
        int bits = 0;
        while (mask) {
            bits += static_cast<int>(mask & 1UL);
            mask >>= 1;
        }
        return std::max(bits, 1);
    }

    static std::uint8_t scale_to_8bit(unsigned long value, int bits) {
        if (bits >= 8) return static_cast<std::uint8_t>(value >> (bits - 8));
        const unsigned long max_value = (1UL << bits) - 1UL;
        return static_cast<std::uint8_t>((value * 255UL) / max_value);
    }

    Display* display_ = nullptr;
    std::mutex x11_mutex_;
#endif

    int monitor_number_ = 1;
    MonitorRect rect_;
};

static bool parse_keyboard_message(const std::string& message, int& code) {
    if (message.rfind("KEY:", 0) != 0) return false;
    try {
        const std::string value = message.substr(4);
        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos) return false;
        code = std::stoi(value);
        return (code >= 32 && code <= 126) || code == 8 || code == 9 || code == 13;
    } catch (...) { return false; }
}

static bool parse_extended_key(const std::string& msg,int& mods,std::string& key){
    if(msg.rfind("K2:",0)!=0)return false;
    auto split=msg.find(':',3);
    if(split==std::string::npos)return false;
    auto mask=msg.substr(3,split-3); key=msg.substr(split+1);
    if(mask.empty()||mask.find_first_not_of("0123456789")!=std::string::npos||key.empty()||key.size()>16)return false;
    try{mods=std::stoi(mask);}catch(...){return false;}
    if(mods<0||mods>15)return false;
    const char* known[]={"Esc","Tab","Ins","Del","Home","End","PgUp","PgDn","PrtSc","Pause","Up","Down","Left","Right","Caps","Menu","Space","Backspace","Enter"};
    if(key.size()==1&&key[0]>=32&&key[0]<=126)return true;
    for(const auto* k:known)if(key==k)return true;
    if(key[0]=='F'&&key.size()<=3){try{int n=std::stoi(key.substr(1));return n>=1&&n<=12&&key=="F"+std::to_string(n);}catch(...){}}
    return false;
}
static void inject_extended_key(int mods,const std::string& key){
#ifdef _WIN32
    WORD vk=0;
    if(key.size()==1){SHORT result=VkKeyScanA(key[0]);if(result==-1)return;vk=LOBYTE(result);mods|=(HIBYTE(result)&1)?1:0;}
    else if(key[0]=='F'&&key.size()<=3)vk=VK_F1+std::stoi(key.substr(1))-1;
    else {
        const std::pair<const char*,WORD> named[]={ {"Esc",VK_ESCAPE},{"Tab",VK_TAB},{"Ins",VK_INSERT},{"Del",VK_DELETE},{"Home",VK_HOME},{"End",VK_END},{"PgUp",VK_PRIOR},{"PgDn",VK_NEXT},{"PrtSc",VK_SNAPSHOT},{"Pause",VK_PAUSE},{"Up",VK_UP},{"Down",VK_DOWN},{"Left",VK_LEFT},{"Right",VK_RIGHT},{"Caps",VK_CAPITAL},{"Menu",VK_APPS},{"Space",VK_SPACE},{"Backspace",VK_BACK},{"Enter",VK_RETURN} };
        for(const auto& item:named)if(key==item.first){vk=item.second;break;}
    }
    if(!vk)return;
    const WORD modifiers[]={VK_SHIFT,VK_CONTROL,VK_MENU,VK_LWIN};
    auto send=[](WORD v,bool release){INPUT input={};input.type=INPUT_KEYBOARD;input.ki.wVk=v;input.ki.dwFlags=release?KEYEVENTF_KEYUP:0;SendInput(1,&input,sizeof(input));};
    for(int i=0;i<4;i++)if(mods&(1<<i))send(modifiers[i],false);
    send(vk,false);send(vk,true);
    for(int i=3;i>=0;i--)if(mods&(1<<i))send(modifiers[i],true);
#else
    Display* display=XOpenDisplay(nullptr);if(!display)return;
    Window focus=None;int revert=0;XGetInputFocus(display,&focus,&revert);
    if(focus!=None&&focus!=PointerRoot){
        std::string name=key;
        const std::pair<const char*,const char*> aliases[]={{"Esc","Escape"},{"Ins","Insert"},{"Del","Delete"},{"PgUp","Prior"},{"PgDn","Next"},{"PrtSc","Print"},{"Caps","Caps_Lock"},{"Menu","Menu"},{"Space","space"},{"Backspace","BackSpace"},{"Enter","Return"},{"Up","Up"},{"Down","Down"},{"Left","Left"},{"Right","Right"}};
        for(const auto& item:aliases)if(name==item.first){name=item.second;break;}
        KeySym sym=XStringToKeysym(name.c_str());
        if(sym!=NoSymbol){KeyCode code=XKeysymToKeycode(display,sym);
            if(code){unsigned int state=(mods&1?ShiftMask:0)|(mods&2?ControlMask:0)|(mods&4?Mod1Mask:0)|(mods&8?Mod4Mask:0);
                XKeyEvent ev={};ev.display=display;ev.window=focus;ev.root=DefaultRootWindow(display);ev.time=CurrentTime;ev.same_screen=True;ev.keycode=code;ev.state=state;
                ev.type=KeyPress;XSendEvent(display,focus,True,KeyPressMask,reinterpret_cast<XEvent*>(&ev));
                ev.type=KeyRelease;XSendEvent(display,focus,True,KeyReleaseMask,reinterpret_cast<XEvent*>(&ev));XFlush(display);
            }
        }
    }
    XCloseDisplay(display);
#endif
}

static void inject_keyboard_key(int code) {
#ifdef _WIN32
    if (code == 8 || code == 9 || code == 13) {
        const WORD vk = code == 8 ? VK_BACK : (code == 9 ? VK_TAB : VK_RETURN);
        INPUT inputs[2] = {};
        for (int i = 0; i < 2; ++i) { inputs[i].type = INPUT_KEYBOARD; inputs[i].ki.wVk = vk; }
        inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, inputs, sizeof(INPUT));
    } else {
        INPUT inputs[2] = {};
        for (int i = 0; i < 2; ++i) {
            inputs[i].type = INPUT_KEYBOARD;
            inputs[i].ki.wScan = static_cast<WORD>(code);
            inputs[i].ki.dwFlags = KEYEVENTF_UNICODE | (i ? KEYEVENTF_KEYUP : 0);
        }
        SendInput(2, inputs, sizeof(INPUT));
    }
#else
    Display* display = XOpenDisplay(nullptr);
    if (!display) return;
    Window focus = None; int revert = 0;
    XGetInputFocus(display, &focus, &revert);
    if (focus != None && focus != PointerRoot) {
        const char ch = static_cast<char>(code);
        std::string name;
        if (code == 8) name = "BackSpace";
        else if (code == 9) name = "Tab";
        else if (code == 13) name = "Return";
        else if (code == 32) name = "space";
        else name.assign(1, ch);
        const KeySym sym = XStringToKeysym(name.c_str());
        const KeyCode key = sym == NoSymbol ? 0 : XKeysymToKeycode(display, sym);
        if (key) {
            const bool shifted = code >= 65 && code <= 90;
            XKeyEvent event = {};
            event.display = display; event.window = focus;
            event.root = DefaultRootWindow(display);
            event.time = CurrentTime; event.same_screen = True;
            event.keycode = key; event.state = shifted ? ShiftMask : 0;
            event.type = KeyPress;
            XSendEvent(display, focus, True, KeyPressMask, reinterpret_cast<XEvent*>(&event));
            event.type = KeyRelease;
            XSendEvent(display, focus, True, KeyReleaseMask, reinterpret_cast<XEvent*>(&event));
            XFlush(display);
        }
    }
    XCloseDisplay(display);
#endif
}

static bool parse_touch_message(const std::string& message, int& x, int& y) {
    constexpr const char* prefix = "TOUCH:";
    if (message.rfind(prefix, 0) != 0) return false;

    const std::string coords = message.substr(std::strlen(prefix));
    const auto comma = coords.find(',');
    if (comma == std::string::npos) return false;

    try {
        x = std::stoi(coords.substr(0, comma));
        y = std::stoi(coords.substr(comma + 1));
        return true;
    } catch (...) {
        return false;
    }
}

static bool parse_rgb565_request(const std::string& message, int& width, int& height) {
    constexpr const char* prefix = "REQUEST_FRAME_RGB565:";
    if (message.rfind(prefix, 0) != 0) return false;
    const std::string dims = message.substr(std::strlen(prefix));
    const auto x = dims.find('x');
    if (x == std::string::npos) return false;
    try {
        width = std::stoi(dims.substr(0, x));
        height = std::stoi(dims.substr(x + 1));
    } catch (...) {
        return false;
    }
    return width >= 1 && width <= 4096 && height >= 1 && height <= 4096;
}

static bool contains_request_frame(const std::string& message) {
    return message.find("REQUEST_FRAME") != std::string::npos;
}

static bool send_one_rgb565_frame(WebSocketClient& ws, ScreenCapturer& capturer,
                                  const Config& cfg, int width, int height,
                                  std::uint64_t& frame_counter) {
    std::cout << "RGB565 frame request accepted (" << width << "x" << height << "); capture start..." << std::flush;
    std::vector<std::uint8_t> frame = capturer.capture_rgb565(width, height);
    ++frame_counter;
    std::cout << " done, " << frame.size() << " bytes; send header..." << std::flush;

    const std::string header = "RGB565_FRAME_SIZE:" + std::to_string(frame.size());
    if (!ws.send_text(header)) {
        std::cout << " failed while sending RGB565 header\n";
        return false;
    }
    std::cout << " chunks..." << std::flush;
    for (std::size_t i = 0; i < frame.size(); i += cfg.chunk_size) {
        const std::size_t n = std::min(cfg.chunk_size, frame.size() - i);
        if (!ws.send_binary(frame.data() + i, n)) {
            std::cout << " failed at byte " << i << " of " << frame.size() << "\n";
            return false;
        }
    }
    std::cout << " done (#" << frame_counter << ")\n";
    return true;
}

static bool send_one_frame(WebSocketClient& ws, ScreenCapturer& capturer,
                           const Config& cfg, std::uint64_t& frame_counter) {
    std::cout << "Frame request accepted; capture start..." << std::flush;

#ifdef _WIN32
    std::vector<std::uint8_t> jpeg_data = capturer.capture_jpeg(
        cfg.output_width, cfg.output_height, cfg.jpeg_quality);
#else
    const std::vector<int> jpeg_params = {
        cv::IMWRITE_JPEG_QUALITY,
        cfg.jpeg_quality
    };
    cv::Mat screen = capturer.capture_bgr();
    cv::Mat resized;
    cv::resize(screen, resized, cv::Size(cfg.output_width, cfg.output_height), 0, 0, cv::INTER_LINEAR);

    std::vector<std::uint8_t> jpeg_data;
    if (!cv::imencode(".jpg", resized, jpeg_data, jpeg_params)) {
        throw std::runtime_error("JPEG encoding failed");
    }
#endif

    ++frame_counter;
    std::cout << " done, " << jpeg_data.size() << " bytes; send header..." << std::flush;

    const std::string header = "JPEG_FRAME_SIZE:" + std::to_string(jpeg_data.size());
    if (!ws.send_text(header)) {
        std::cout << " failed while sending header\n";
        return false;
    }

    std::cout << " chunks..." << std::flush;
    for (std::size_t i = 0; i < jpeg_data.size(); i += cfg.chunk_size) {
        const std::size_t n = std::min(cfg.chunk_size, jpeg_data.size() - i);
        if (!ws.send_binary(jpeg_data.data() + i, n)) {
            std::cout << " failed at byte " << i << " of " << jpeg_data.size() << "\n";
            return false;
        }
    }

    std::cout << " done (#" << frame_counter << ")\n";
    return true;
}

static void request_driven_loop(WebSocketClient& ws, ScreenCapturer& capturer,
                                const Config& cfg, std::atomic<bool>& running) {
    std::cout << "Connection is successful. Waiting for MMDVM REQUEST_FRAME messages...\n";
    std::cout << "Receiver-driven mode: the MMDVM refresh interval controls the rate.\n";

    std::uint64_t frame_counter = 0;
    int active_touch_width = cfg.output_width;
    int active_touch_height = cfg.output_height;

    while (running.load()) {
        std::string message;
        if (!ws.read_text_message(message)) {
            running.store(false);
            break;
        }

        std::cout << "RX text len=" << message.size() << ": [" << message << "]\n";

        int extended_mods=0;
        std::string extended_key;
        if(parse_extended_key(message,extended_mods,extended_key)){
            inject_extended_key(extended_mods,extended_key);
            continue;
        }
        int key_code = 0;
        if (parse_keyboard_message(message, key_code)) {
            inject_keyboard_key(key_code);
            continue;
        }

        int x_touch = 0;
        int y_touch = 0;
        if (parse_touch_message(message, x_touch, y_touch)) {
            capturer.move_mouse_from_touch(x_touch, y_touch, active_touch_width, active_touch_height);
            continue;
        }

        int rgb_width = 0;
        int rgb_height = 0;
        if (parse_rgb565_request(message, rgb_width, rgb_height)) {
            active_touch_width = rgb_width;
            active_touch_height = rgb_height;
            try {
                if (!send_one_rgb565_frame(ws, capturer, cfg, rgb_width, rgb_height, frame_counter)) {
                    running.store(false);
                    break;
                }
            } catch (const std::exception& e) {
                std::cerr << "RGB565 streaming error: " << e.what() << "\n";
                running.store(false);
                break;
            }
            continue;
        }

        if (contains_request_frame(message)) {
            try {
                if (!send_one_frame(ws, capturer, cfg, frame_counter)) {
                    running.store(false);
                    break;
                }
            } catch (const std::exception& e) {
                std::cerr << "Streaming error: " << e.what() << "\n";
                running.store(false);
                break;
            }
            continue;
        }

        if (message == "FRAME_DONE") {
            std::cout << "MMDVM finished drawing previous frame.\n";
        }
    }
}

int main() {
#ifdef _WIN32
    GdiplusSession gdiplus_session;
#endif

    const Config cfg = load_config("config.txt");
    const std::string uri = "ws://" + cfg.esp32_ip + ":" + std::to_string(cfg.esp32_port);

    while (true) {
        try {
            std::cout << "Connecting to MMDVM receiver: " << uri << "\n";

            WebSocketClient ws;
            if (!ws.connect(cfg.esp32_ip, cfg.esp32_port)) {
                std::cerr << "Connection failed. Retrying in 2 seconds...\n";
                std::this_thread::sleep_for(std::chrono::seconds(2));
                continue;
            }

            ScreenCapturer capturer(cfg.monitor_number);
            std::atomic<bool> running{true};

            request_driven_loop(ws, capturer, cfg, running);

            running.store(false);
            ws.close();

            std::cout << "Screen share connection lost. Retrying in 2 seconds...\n";
            std::this_thread::sleep_for(std::chrono::seconds(2));
        } catch (const std::exception& e) {
            std::cerr << "Unexpected error: " << e.what() << "\n";
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
}
