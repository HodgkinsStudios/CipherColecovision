#pragma once

#include <string>
#include "core_export.h"

namespace coleco::platform {

// Returns the platform-appropriate base data directory for CipherColecoVision:
//   Linux:   $XDG_DATA_HOME/HodgkinsStudios/CipherColecoVision
//            (default: $HOME/.local/share/HodgkinsStudios/CipherColecoVision)
//   Windows: %LOCALAPPDATA%\HodgkinsStudios\CipherColecoVision
//            (fallback: %APPDATA%\HodgkinsStudios\CipherColecoVision)
COLECO_API std::string app_data_dir();

// Opens a native OS file picker dialog if available (zenity on Linux, GetOpenFileNameW on Windows).
// Returns empty string if cancelled or if no native dialog is available (GUI falls back to built-in browser).
COLECO_API std::string open_file_dialog(const std::string& title,
                             const std::string& initial_dir,
                             const std::string& filter_label,
                             const std::string& extensions);

// Ensures a directory tree exists (portable std::filesystem wrapper).
COLECO_API bool ensure_dir(const std::string& path);

} // namespace coleco::platform
