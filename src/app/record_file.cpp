#include "app/record_file.h"

#include <cstdlib>
#include <exception>
#include <vector>

#include "app/sdl.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace kawai {

namespace {

#ifdef _WIN32
std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return {};
    const int length = static_cast<int>(text.size());
    std::string result(WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), length, result.data(), static_cast<int>(result.size()), nullptr,
                        nullptr);
    return result;
}

// Names are in the code page of the Windows that ran the Original.
std::string codePageToUtf8(const std::string& text) {
    if (text.empty()) return {};
    const int length = static_cast<int>(text.size());
    std::wstring wide(MultiByteToWideChar(CP_ACP, 0, text.data(), length, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_ACP, 0, text.data(), length, wide.data(), static_cast<int>(wide.size()));
    return toUtf8(wide);
}

// Where the Original may have left its file. Without administrator rights,
// Windows redirects what it writes to the Windows folder to VirtualStore.
std::vector<std::string> originalFiles(const std::string& folder) {
    std::vector<std::string> files{folder + "d4s.hst"};
    wchar_t windows[MAX_PATH];
    const UINT length = GetWindowsDirectoryW(windows, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return files;
    if (const wchar_t* local = _wgetenv(L"LOCALAPPDATA"))
        files.push_back(toUtf8(std::wstring(local) + L"\\VirtualStore" + (windows + 2) + L"\\d4s.hst"));
    files.push_back(toUtf8(std::wstring(windows) + L"\\d4s.hst"));
    return files;
}

Record importOriginal(const std::string& folder) {
    for (const std::string& path : originalFiles(folder)) {
        if (!fileExists(path)) continue;
        try {
            Record::Entries entries =
                parseOriginalRecord(readFile(path), [](unsigned char c) { return IsDBCSLeadByte(c) != 0; }).entries();
            for (auto& entry : entries) entry.name = codePageToUtf8(entry.name);
            SDL_Log("Record taken over from %s", path.c_str());
            return Record(std::move(entries));
        } catch (const std::exception& e) {
            SDL_Log("%s: %s", path.c_str(), e.what());
        }
    }
    return {};
}
#else
Record importOriginal(const std::string&) { return {}; }
#endif

std::string recordPath(const std::string& folder, BoardSize size) {
    if (size == kOriginalRules.board) return folder + "record.txt";
    return folder + "record-" + std::to_string(size.columns) + "x" + std::to_string(size.rows) + ".txt";
}

}  // namespace

Record loadRecord(const std::string& folder, BoardSize size) {
    const std::string path = recordPath(folder, size);
    if (!fileExists(path)) {
        if (size != kOriginalRules.board) return {};
        const Record record = importOriginal(folder);
        if (record.entries().front().score > 0) saveRecord(folder, size, record);
        return record;
    }
    try {
        return parseRecord(readFile(path));
    } catch (const std::exception& e) {
        throw std::runtime_error(path + ": " + e.what());
    }
}

bool saveRecord(const std::string& folder, BoardSize size, const Record& record) {
    const std::string path = recordPath(folder, size), text = formatRecord(record);
    SDL_RWops* file = SDL_RWFromFile(path.c_str(), "wb");
    const bool written = file && SDL_RWwrite(file, text.data(), 1, text.size()) == text.size();
    const bool closed = file && SDL_RWclose(file) == 0;
    if (!written || !closed) SDL_Log("%s: %s", path.c_str(), SDL_GetError());
    return written && closed;
}

}  // namespace kawai
