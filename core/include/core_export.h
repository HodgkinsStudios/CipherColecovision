#pragma once

// Cross-platform shared library export macro:
//   Ubuntu/Linux/macOS: builds libciphercolecovision_core.so / .dylib
//   Windows:            builds ciphercolecovision_core.dll
#if defined(_WIN32) || defined(__CYGWIN__)
  #ifdef COLECO_CORE_BUILD_SHARED
    #define COLECO_API __declspec(dllexport)
  #elif defined(COLECO_CORE_USE_STATIC)
    #define COLECO_API
  #else
    #define COLECO_API __declspec(dllimport)
  #endif
#elif defined(__GNUC__) || defined(__clang__)
  #ifdef COLECO_CORE_BUILD_SHARED
    #define COLECO_API __attribute__((visibility("default")))
  #else
    #define COLECO_API
  #endif
#else
  #define COLECO_API
#endif
