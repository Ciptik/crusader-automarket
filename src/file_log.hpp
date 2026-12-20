#pragma once
#include <windows.h>
#include <cstdio>
#include <cwchar>

// Keep the diagnostic path independent of the game's working directory.
// Call from game callbacks only, never directly from DllMain.
namespace market_log {
inline bool append(const char* line, DWORD size) noexcept {
    wchar_t path[MAX_PATH];
    const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return false;
    wchar_t* slash = std::wcsrchr(path, L'\\');
    constexpr wchar_t name[] = L"automarket.log";
    if (!slash || (slash + 1 - path) + sizeof(name)/sizeof(*name) > MAX_PATH)
        return false;
    std::wmemcpy(slash + 1, name, sizeof(name)/sizeof(*name));
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool ok = WriteFile(file, line, size, &written, nullptr) && written == size;
    CloseHandle(file);
    return ok;
}

inline void event(const char* message, const char* level = "INFO") noexcept {
    const DWORD saved = GetLastError();
    SYSTEMTIME t{};
    GetLocalTime(&t);
    char line[320];
    const int n = std::snprintf(line, sizeof(line),
        "%04u-%02u-%02u %02u:%02u:%02u.%03u pid=%lu [%s] %s\r\n",
        unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),
        unsigned(t.wMinute),unsigned(t.wSecond),unsigned(t.wMilliseconds),
        static_cast<unsigned long>(GetCurrentProcessId()), level, message);
    if (n > 0 && n < static_cast<int>(sizeof(line)) &&
        !append(line, static_cast<DWORD>(n))) OutputDebugStringA(line);
    SetLastError(saved);
}

inline void number(const char* label, unsigned long value, const char* level="INFO") noexcept {
    const DWORD saved = GetLastError();
    char text[128];
    std::snprintf(text, sizeof(text), "%s=%lu", label, value);
    event(text, level);
    SetLastError(saved);
}
}

// One flag per call site. No allocation or file access on subsequent frames.
#define MARKET_LOG_ONCE(message, level) do { \
    static const bool logged = (market_log::event(message, level), true); \
    (void)logged; \
} while (false)
