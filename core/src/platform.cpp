#include "platform.h"
#include <cstdlib>
#include <cstdio>
#include <filesystem>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  #include <commdlg.h>
#endif

namespace coleco::platform {

namespace fs = std::filesystem;

std::string app_data_dir() {
#ifdef _WIN32
    const char* local = std::getenv("LOCALAPPDATA");
    if (local && *local) {
        return std::string(local) + "\\HodgkinsStudios\\CipherColecoVision";
    }
    const char* appdata = std::getenv("APPDATA");
    if (appdata && *appdata) {
        return std::string(appdata) + "\\HodgkinsStudios\\CipherColecoVision";
    }
    return "HodgkinsStudios\\CipherColecoVision";
#else
    const char* xdg = std::getenv("XDG_DATA_HOME");
    if (xdg && *xdg) {
        return std::string(xdg) + "/HodgkinsStudios/CipherColecoVision";
    }
    const char* home = std::getenv("HOME");
    if (home && *home) {
        return std::string(home) + "/.local/share/HodgkinsStudios/CipherColecoVision";
    }
    return ".local/share/HodgkinsStudios/CipherColecoVision";
#endif
}

bool ensure_dir(const std::string& path) {
    std::error_code ec;
    if (path.empty()) return false;
    if (fs::exists(path, ec)) return fs::is_directory(path, ec);
    return fs::create_directories(path, ec) || fs::exists(path, ec);
}

std::string open_file_dialog(const std::string& title,
                             const std::string& initial_dir,
                             const std::string& filter_label,
                             const std::string& extensions) {
#ifdef _WIN32
    // Native Win32 file picker (UTF-16 wide API)
    wchar_t file_buf[MAX_PATH] = L"";
    std::wstring wtitle(title.begin(), title.end());
    std::wstring wdir(initial_dir.begin(), initial_dir.end());

    // Build double-null-terminated filter string (e.g. "ROM files\0*.col;*.rom;*.bin\0All\0*.*\0\0")
    std::wstring wpattern;
    size_t start = 0;
    while (start < extensions.size()) {
        size_t sp = extensions.find(' ', start);
        std::string tok = extensions.substr(start, sp == std::string::npos ? std::string::npos : sp - start);
        if (!tok.empty()) {
            if (!wpattern.empty()) wpattern += L";";
            wpattern.append(tok.begin(), tok.end());
        }
        if (sp == std::string::npos) break;
        start = sp + 1;
    }
    if (wpattern.empty()) wpattern = L"*.*";
    std::wstring wfilter(filter_label.begin(), filter_label.end());
    wfilter.push_back(L'\0');
    wfilter += wpattern;
    wfilter.push_back(L'\0');
    wfilter += L"All files";
    wfilter.push_back(L'\0');
    wfilter += L"*.*";
    wfilter.push_back(L'\0');
    wfilter.push_back(L'\0');

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile = file_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = wfilter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrTitle = wtitle.c_str();
    if (!wdir.empty()) ofn.lpstrInitialDir = wdir.c_str();
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn)) {
        int needed = WideCharToMultiByte(CP_UTF8, 0, file_buf, -1, nullptr, 0, nullptr, nullptr);
        if (needed > 1) {
            std::string out(static_cast<size_t>(needed - 1), '\0');
            WideCharToMultiByte(CP_UTF8, 0, file_buf, -1, out.data(), needed, nullptr, nullptr);
            return out;
        }
    }
    return "";
#else
    if (std::system("command -v zenity >/dev/null 2>&1") != 0) {
        return "";
    }
    std::string filter = filter_label + " | " + extensions;
    std::string cmd = "zenity --file-selection";
    if (!initial_dir.empty()) {
        cmd += " --filename=\"" + initial_dir + "/\"";
    }
    cmd += " --title=\"" + title + "\" --file-filter=\"" + filter + "\" 2>/dev/null";
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    char buf[4096];
    std::string result;
    if (fgets(buf, sizeof(buf), pipe)) {
        result = buf;
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
            result.pop_back();
        }
    }
    pclose(pipe);
    return result;
#endif
}

} // namespace coleco::platform
