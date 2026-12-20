cmake_minimum_required(VERSION 3.16)
project(CipherColecoVision VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_HEADLESS_ONLY "Build only headless CLI + tests without GUI" OFF)
option(BUILD_TESTS "Build automated unit test suite" ON)

# Shared core library:
#   Ubuntu/Linux: libciphercolecovision_core.so
#   Windows:      ciphercolecovision_core.dll
set(CORE_SOURCES
    core/src/platform.cpp
    core/src/z80.cpp
    core/src/tms9918a.cpp
    core/src/sn76489.cpp
    core/src/ay8910.cpp
    core/src/controller.cpp
    core/src/memory.cpp
    core/src/colecovision.cpp
    core/src/config.cpp
)

add_library(ciphercolecovision_core SHARED ${CORE_SOURCES})
target_include_directories(ciphercolecovision_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core/include)
target_compile_definitions(ciphercolecovision_core PRIVATE COLECO_CORE_BUILD_SHARED=1)
set_target_properties(ciphercolecovision_core PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
)

if(MSVC)
    target_compile_options(ciphercolecovision_core PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(ciphercolecovision_core PUBLIC _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(ciphercolecovision_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(ciphercolecovision_core PUBLIC comdlg32)
endif()

# Frontend executable (dynamically links libciphercolecovision_core;
# dynamically loads libSDL2-2.0.so.0 / optional libcairo.so.2 / libgio-2.0.so.0 at runtime)
if(NOT BUILD_HEADLESS_ONLY)
    find_package(ZLIB REQUIRED)
    find_package(Threads REQUIRED)
    if(WIN32)
        add_executable(CipherColecoVision WIN32 frontend/src/main.cpp frontend/src/sdl2_gui.cpp)
    else()
        add_executable(CipherColecoVision frontend/src/main.cpp frontend/src/sdl2_gui.cpp)
    endif()

    target_include_directories(CipherColecoVision PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/frontend/include)
    target_link_libraries(CipherColecoVision PRIVATE ciphercolecovision_core ZLIB::ZLIB Threads::Threads ${CMAKE_DL_LIBS})

    if(MSVC)
        target_compile_options(CipherColecoVision PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(CipherColecoVision PRIVATE -Wall -Wextra -Wpedantic)
        set_target_properties(CipherColecoVision PROPERTIES BUILD_RPATH "$ORIGIN" INSTALL_RPATH "$ORIGIN/../lib")
    endif()
else()
    add_executable(CipherColecoVision frontend/src/main.cpp)
    target_include_directories(CipherColecoVision PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/frontend/include)
    target_compile_definitions(CipherColecoVision PRIVATE COLECO_HEADLESS_ONLY=1)
    target_link_libraries(CipherColecoVision PRIVATE ciphercolecovision_core)
    if(MSVC)
        target_compile_options(CipherColecoVision PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(CipherColecoVision PRIVATE -Wall -Wextra -Wpedantic)
        set_target_properties(CipherColecoVision PROPERTIES BUILD_RPATH "$ORIGIN" INSTALL_RPATH "$ORIGIN/../lib")
    endif()
endif()

if(BUILD_TESTS)
    enable_testing()
    add_executable(CipherColecoVision_tests tests/test_suite.cpp)
    target_link_libraries(CipherColecoVision_tests PRIVATE ciphercolecovision_core)
    if(MSVC)
        target_compile_options(CipherColecoVision_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(CipherColecoVision_tests PRIVATE -Wall -Wextra -Wpedantic)
        set_target_properties(CipherColecoVision_tests PROPERTIES BUILD_RPATH "$ORIGIN")
    endif()
    add_test(NAME ColecoUnitTests COMMAND CipherColecoVision_tests)
endif()

install(TARGETS ciphercolecovision_core CipherColecoVision
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
install(DIRECTORY core/include/ DESTINATION include/ciphercolecovision)
