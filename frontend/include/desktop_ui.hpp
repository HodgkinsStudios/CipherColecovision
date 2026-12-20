// UI primitives derived from CipherNES Ubuntu (MIT, Copyright (c) 2026 Jacob Hodgkins).
#pragma once
#include "sdl2_minimal.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
namespace desktop {
enum PadBindingKind {
    PAD_BIND_NONE = 0,
    PAD_BIND_STANDARD_DIRECTION = 1,
    PAD_BIND_GAMEPAD_BUTTON = 2,
    PAD_BIND_GAMEPAD_AXIS = 3,
    PAD_BIND_JOYSTICK_BUTTON = 4,
    PAD_BIND_JOYSTICK_AXIS = 5,
    PAD_BIND_JOYSTICK_HAT = 6
};

struct PadBinding {
    int kind;
    int control;
    int direction;
    PadBinding(int k = PAD_BIND_NONE, int c = -1, int d = 0) : kind(k), control(c), direction(d) {}
};

struct HostController {
    SDL_GameController* gamepad;
    SDL_Joystick* joystick;
    SDL_JoystickID instanceId;
    bool mapped;
    bool ownsJoystick;
    std::string name;
    std::string guid;
    std::string persistentId;
    int axes;
    int buttons;
    int hats;
    HostController() : gamepad(NULL), joystick(NULL), instanceId(-1), mapped(false), ownsJoystick(false),
        axes(0), buttons(0), hats(0) {}
};

struct SDLApi {
    void* library;
    int (*Init)(Uint32);
    int (*InitSubSystem)(Uint32);
    void (*StartTextInput)();
    void (*StopTextInput)();
    void (*Quit)();
    const char* (*GetError)();
    int (*SetHint)(const char*, const char*);
    SDL_Window* (*CreateWindow)(const char*, int, int, int, int, Uint32);
    void (*DestroyWindow)(SDL_Window*);
    void (*SetWindowTitle)(SDL_Window*, const char*);
    void (*SetWindowIcon)(SDL_Window*, void*);
    void* (*CreateRGBSurfaceFrom)(void*, int, int, int, int, Uint32, Uint32, Uint32, Uint32);
    void (*FreeSurface)(void*);
    void (*SetWindowMinimumSize)(SDL_Window*, int, int);
    int (*SetWindowFullscreen)(SDL_Window*, Uint32);
    Uint32 (*GetWindowID)(SDL_Window*);
    void (*GetWindowSize)(SDL_Window*, int*, int*);
    SDL_Renderer* (*CreateRenderer)(SDL_Window*, int, Uint32);
    void (*DestroyRenderer)(SDL_Renderer*);
    SDL_Texture* (*CreateTexture)(SDL_Renderer*, Uint32, int, int, int);
    void (*DestroyTexture)(SDL_Texture*);
    int (*UpdateTexture)(SDL_Texture*, const SDL_Rect*, const void*, int);
    int (*SetTextureBlendMode)(SDL_Texture*, int)=nullptr;
    int (*SetRenderDrawColor)(SDL_Renderer*, Uint8, Uint8, Uint8, Uint8);
    int (*SetRenderDrawBlendMode)(SDL_Renderer*, int);
    int (*RenderClear)(SDL_Renderer*);
    int (*RenderCopy)(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_Rect*);
    int (*RenderFillRect)(SDL_Renderer*, const SDL_Rect*);
    int (*RenderDrawRect)(SDL_Renderer*, const SDL_Rect*);
    int (*RenderDrawLine)(SDL_Renderer*, int, int, int, int);
    int (*RenderReadPixels)(SDL_Renderer*, const SDL_Rect*, Uint32, void*, int);
    void (*RenderPresent)(SDL_Renderer*);
    int (*GetRendererOutputSize)(SDL_Renderer*, int*, int*);
    int (*PollEvent)(SDL_Event*);
    const Uint8* (*GetKeyboardState)(int*);
    void (*Delay)(Uint32);
    Uint64 (*GetPerformanceCounter)();
    Uint64 (*GetPerformanceFrequency)();
    Uint32 (*GetTicks)();
    void (*Free)(void*);
    SDL_AudioDeviceID (*OpenAudioDevice)(const char*, int, const SDL_AudioSpec*, SDL_AudioSpec*, int);
    void (*CloseAudioDevice)(SDL_AudioDeviceID);
    void (*PauseAudioDevice)(SDL_AudioDeviceID, int);
    int (*QueueAudio)(SDL_AudioDeviceID, const void*, Uint32);
    Uint32 (*GetQueuedAudioSize)(SDL_AudioDeviceID);
    void (*ClearQueuedAudio)(SDL_AudioDeviceID);
    int (*NumJoysticks)();
    int (*IsGameController)(int);
    const char* (*JoystickNameForIndex)(int);
    SDL_Joystick* (*JoystickOpen)(int);
    void (*JoystickClose)(SDL_Joystick*);
    SDL_JoystickID (*JoystickInstanceID)(SDL_Joystick*);
    SDL_JoystickGUID (*JoystickGetGUID)(SDL_Joystick*);
    void (*JoystickGetGUIDString)(SDL_JoystickGUID, char*, int);
    int (*JoystickNumAxes)(SDL_Joystick*);
    int (*JoystickNumButtons)(SDL_Joystick*);
    int (*JoystickNumHats)(SDL_Joystick*);
    Sint16 (*JoystickGetAxis)(SDL_Joystick*, int);
    Uint8 (*JoystickGetButton)(SDL_Joystick*, int);
    Uint8 (*JoystickGetHat)(SDL_Joystick*, int);
    SDL_GameController* (*GameControllerOpen)(int);
    void (*GameControllerClose)(SDL_GameController*);
    const char* (*GameControllerName)(SDL_GameController*);
    SDL_Joystick* (*GameControllerGetJoystick)(SDL_GameController*);
    Uint8 (*GameControllerGetButton)(SDL_GameController*, int);
    Sint16 (*GameControllerGetAxis)(SDL_GameController*, int);
    int (*GameControllerAddMapping)(const char*);
    int (*SetThreadPriority)(int);

    SDLApi() : library(NULL) { clearPointers(); }
    ~SDLApi() { if (library) dlclose(library); }

    void clearPointers() {
        Init = NULL; Quit = NULL; GetError = NULL; SetHint = NULL;
        CreateWindow = NULL; DestroyWindow = NULL; SetWindowTitle = NULL;
        SetWindowIcon = NULL; CreateRGBSurfaceFrom = NULL; FreeSurface = NULL;
        SetWindowMinimumSize = NULL; SetWindowFullscreen = NULL;
        GetWindowID = NULL; GetWindowSize = NULL;
        CreateRenderer = NULL; DestroyRenderer = NULL; CreateTexture = NULL;
        DestroyTexture = NULL; UpdateTexture = NULL; SetRenderDrawColor = NULL;
        SetRenderDrawBlendMode = NULL; RenderClear = NULL; RenderCopy = NULL;
        RenderFillRect = NULL; RenderDrawRect = NULL; RenderDrawLine = NULL; RenderReadPixels = NULL;
        RenderPresent = NULL; GetRendererOutputSize = NULL; PollEvent = NULL;
        GetKeyboardState = NULL; Delay = NULL; GetPerformanceCounter = NULL;
        GetPerformanceFrequency = NULL; GetTicks = NULL; Free = NULL; SetThreadPriority = NULL;
        OpenAudioDevice = NULL; CloseAudioDevice = NULL; PauseAudioDevice = NULL;
        QueueAudio = NULL; GetQueuedAudioSize = NULL; ClearQueuedAudio = NULL;
        NumJoysticks = NULL; IsGameController = NULL; GameControllerOpen = NULL;
        JoystickNameForIndex = NULL; JoystickOpen = NULL; JoystickClose = NULL;
        JoystickInstanceID = NULL; JoystickGetGUID = NULL; JoystickGetGUIDString = NULL;
        JoystickNumAxes = NULL; JoystickNumButtons = NULL; JoystickNumHats = NULL;
        JoystickGetAxis = NULL; JoystickGetButton = NULL; JoystickGetHat = NULL;
        GameControllerClose = NULL; GameControllerName = NULL; GameControllerGetJoystick = NULL;
        GameControllerGetButton = NULL; GameControllerGetAxis = NULL;
        GameControllerAddMapping = NULL;
    }

    template<typename T> bool symbol(T& target, const char* name) {
        target = reinterpret_cast<T>(dlsym(library, name));
        if (!target) {
            std::cerr << "Missing SDL2 symbol: " << name << "\n";
            return false;
        }
        return true;
    }

    bool load() {
#if defined(__APPLE__)
        const char* overridePath = std::getenv("CIPHERCV_SDL2_LIBRARY");
        if (overridePath && *overridePath) library = dlopen(overridePath, RTLD_NOW | RTLD_LOCAL);
        const char* names[] = {
            "@executable_path/../Frameworks/libSDL2-2.0.0.dylib",
            "@executable_path/../Frameworks/libSDL2.dylib",
            "libSDL2-2.0.0.dylib", "libSDL2.dylib",
            "/opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib",
            "/usr/local/opt/sdl2/lib/libSDL2-2.0.0.dylib"
        };
#else
        const char* names[] = { "libSDL2-2.0.so.0", "libSDL2.so" };
#endif
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && !library; ++i)
            library = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
        if (!library) return false;
#define LOAD_SDL(name) if (!symbol(name, "SDL_" #name)) return false
        LOAD_SDL(Init); LOAD_SDL(InitSubSystem); LOAD_SDL(StartTextInput); LOAD_SDL(StopTextInput); LOAD_SDL(Quit); LOAD_SDL(GetError); LOAD_SDL(SetHint);
        LOAD_SDL(CreateWindow); LOAD_SDL(DestroyWindow); LOAD_SDL(SetWindowTitle);
        SetWindowIcon = reinterpret_cast<void (*)(SDL_Window*, void*)>(dlsym(library, "SDL_SetWindowIcon"));
        CreateRGBSurfaceFrom = reinterpret_cast<void* (*)(void*, int, int, int, int, Uint32, Uint32, Uint32, Uint32)>(dlsym(library, "SDL_CreateRGBSurfaceFrom"));
        FreeSurface = reinterpret_cast<void (*)(void*)>(dlsym(library, "SDL_FreeSurface"));
        LOAD_SDL(SetWindowMinimumSize); LOAD_SDL(SetWindowFullscreen);
        LOAD_SDL(GetWindowID); LOAD_SDL(GetWindowSize);
        LOAD_SDL(CreateRenderer); LOAD_SDL(DestroyRenderer); LOAD_SDL(CreateTexture);
        LOAD_SDL(DestroyTexture); LOAD_SDL(UpdateTexture);
        SetTextureBlendMode=reinterpret_cast<decltype(SetTextureBlendMode)>(dlsym(library,"SDL_SetTextureBlendMode")); LOAD_SDL(SetRenderDrawColor);
        LOAD_SDL(SetRenderDrawBlendMode); LOAD_SDL(RenderClear); LOAD_SDL(RenderCopy);
        LOAD_SDL(RenderFillRect); LOAD_SDL(RenderDrawRect); LOAD_SDL(RenderDrawLine);
        LOAD_SDL(RenderReadPixels);
        LOAD_SDL(RenderPresent); LOAD_SDL(GetRendererOutputSize); LOAD_SDL(PollEvent);
        LOAD_SDL(GetKeyboardState); LOAD_SDL(Delay); LOAD_SDL(GetPerformanceCounter);
        LOAD_SDL(GetPerformanceFrequency); LOAD_SDL(GetTicks);
        if (!symbol(Free, "SDL_free")) return false;
        LOAD_SDL(OpenAudioDevice); LOAD_SDL(CloseAudioDevice); LOAD_SDL(PauseAudioDevice);
        LOAD_SDL(QueueAudio); LOAD_SDL(GetQueuedAudioSize); LOAD_SDL(ClearQueuedAudio);
        LOAD_SDL(NumJoysticks); LOAD_SDL(IsGameController); LOAD_SDL(GameControllerOpen);
        LOAD_SDL(JoystickNameForIndex); LOAD_SDL(JoystickOpen); LOAD_SDL(JoystickClose);
        LOAD_SDL(JoystickInstanceID); LOAD_SDL(JoystickGetGUID); LOAD_SDL(JoystickGetGUIDString);
        LOAD_SDL(JoystickNumAxes); LOAD_SDL(JoystickNumButtons); LOAD_SDL(JoystickNumHats);
        LOAD_SDL(JoystickGetAxis); LOAD_SDL(JoystickGetButton); LOAD_SDL(JoystickGetHat);
        LOAD_SDL(GameControllerClose); LOAD_SDL(GameControllerName); LOAD_SDL(GameControllerGetJoystick);
        LOAD_SDL(GameControllerGetButton); LOAD_SDL(GameControllerGetAxis);
        GameControllerAddMapping = reinterpret_cast<int (*)(const char*)>(dlsym(library, "SDL_GameControllerAddMapping"));
        SetThreadPriority = reinterpret_cast<int (*)(int)>(dlsym(library, "SDL_SetThreadPriority"));
#undef LOAD_SDL
        return true;
    }
};

std::string baseName(const std::string& path) {
    size_t p = path.find_last_of("/\\");
    return p == std::string::npos ? path : path.substr(p + 1);
}

std::string stemName(const std::string& path) {
    std::string name = baseName(path);
    size_t dot = name.find_last_of('.');
    if (dot != std::string::npos) name.resize(dot);
    return name.empty() ? std::string("Unknown") : name;
}

std::string lowerText(std::string value) {
    for (size_t i = 0; i < value.size(); ++i)
        value[i] = char(std::tolower(static_cast<unsigned char>(value[i])));
    return value;
}

bool hasExtension(const std::string& path, const char* extension) {
    std::string a = lowerText(path);
    std::string b = lowerText(extension ? extension : "");
    return a.size() >= b.size() && a.compare(a.size() - b.size(), b.size(), b) == 0;
}

std::vector<unsigned char> readBinary(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) return std::vector<unsigned char>();
    in.seekg(0, std::ios::end);
    std::streamoff length = in.tellg();
    in.seekg(0, std::ios::beg);
    if (length <= 0) return std::vector<unsigned char>();
    std::vector<unsigned char> data(static_cast<size_t>(length));
    in.read(reinterpret_cast<char*>(&data[0]), length);
    if (!in) data.clear();
    return data;
}

bool writeBinary(const std::string& path, const std::vector<unsigned char>& data) {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) return false;
    if (!data.empty()) out.write(reinterpret_cast<const char*>(&data[0]), data.size());
    return out.good();
}

void appendU32LE(std::vector<unsigned char>& out, uint32_t v) {
    out.push_back(static_cast<unsigned char>(v));
    out.push_back(static_cast<unsigned char>(v >> 8));
    out.push_back(static_cast<unsigned char>(v >> 16));
    out.push_back(static_cast<unsigned char>(v >> 24));
}

void appendU64LE(std::vector<unsigned char>& out, uint64_t v) {
    for (int shift = 0; shift < 64; shift += 8)
        out.push_back(static_cast<unsigned char>(v >> shift));
}

uint64_t readU64LE(const unsigned char* p) {
    uint64_t value = 0;
    for (int shift = 0; shift < 64; shift += 8)
        value |= uint64_t(p[shift / 8]) << shift;
    return value;
}

void appendU32BE(std::vector<unsigned char>& out, uint32_t v) {
    out.push_back(static_cast<unsigned char>(v >> 24));
    out.push_back(static_cast<unsigned char>(v >> 16));
    out.push_back(static_cast<unsigned char>(v >> 8));
    out.push_back(static_cast<unsigned char>(v));
}

uint32_t readU32LE(const unsigned char* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

uint32_t readU32BE(const unsigned char* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

uint32_t crc32(const void* bytes, size_t size) {
    const unsigned char* p = static_cast<const unsigned char*>(bytes);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

uint32_t adler32(const std::vector<unsigned char>& data) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < data.size(); ++i) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

void pngChunk(std::vector<unsigned char>& png, const char type[4], const std::vector<unsigned char>& payload) {
    appendU32BE(png, static_cast<uint32_t>(payload.size()));
    size_t crcStart = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), payload.begin(), payload.end());
    uint32_t sum = crc32(&png[crcStart], 4 + payload.size());
    appendU32BE(png, sum);
}

bool writePng(const std::string& path, const uint32_t* argb, int width, int height) {
    if (!argb || width <= 0 || height <= 0) return false;
    std::vector<unsigned char> raw;
    raw.reserve(static_cast<size_t>(height) * (1u + static_cast<size_t>(width) * 3u));
    for (int y = 0; y < height; ++y) {
        raw.push_back(0);
        for (int x = 0; x < width; ++x) {
            uint32_t c = argb[y * width + x];
            raw.push_back(static_cast<unsigned char>(c >> 16));
            raw.push_back(static_cast<unsigned char>(c >> 8));
            raw.push_back(static_cast<unsigned char>(c));
        }
    }

    std::vector<unsigned char> z;
    z.push_back(0x78); z.push_back(0x01);
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t amount = std::min<size_t>(65535, raw.size() - pos);
        bool finalBlock = pos + amount == raw.size();
        z.push_back(finalBlock ? 1 : 0);
        uint16_t len = static_cast<uint16_t>(amount);
        uint16_t nlen = static_cast<uint16_t>(~len);
        z.push_back(static_cast<unsigned char>(len)); z.push_back(static_cast<unsigned char>(len >> 8));
        z.push_back(static_cast<unsigned char>(nlen)); z.push_back(static_cast<unsigned char>(nlen >> 8));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + amount);
        pos += amount;
    }
    appendU32BE(z, adler32(raw));

    std::vector<unsigned char> png;
    const unsigned char signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    png.insert(png.end(), signature, signature + 8);
    std::vector<unsigned char> ihdr;
    appendU32BE(ihdr, static_cast<uint32_t>(width));
    appendU32BE(ihdr, static_cast<uint32_t>(height));
    ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    pngChunk(png, "IHDR", ihdr);
    pngChunk(png, "IDAT", z);
    pngChunk(png, "IEND", std::vector<unsigned char>());
    return writeBinary(path, png);
}

struct AviIndexEntry { char id[4]; uint32_t flags, offset, size; };

class AviWriter {
public:
    AviWriter() : width(0), height(0), fps(60), scale(1), sampleRate(44100), frameCount(0), audioSamples(0),
        riffSizePos(0), hdrlSizePos(0), moviListSizePos(0), moviStart(0), avihFramesPos(0),
        strhVidLenPos(0), strhAudLenPos(0), openFlag(false) {}
    ~AviWriter() { close(); }

    bool open(const std::string& path, int w, int h, int f, int rate, int timeScale=1) {
        close(); width = w; height = h; fps = f; scale=timeScale; sampleRate = rate;
        frameCount = audioSamples = 0; index.clear();
        out.open(path.c_str(), std::ios::binary | std::ios::trunc);
        if (!out) return false;
        writeHeaders(); openFlag = true; return true;
    }
    bool isOpen() const { return openFlag; }
    bool healthy() { return out.good() && tell() >= 0 && tell() < 1900000000L; }
    void addFrame(const uint32_t* pixels) {
        if (!openFlag || !pixels) return;
        std::vector<unsigned char> frame(static_cast<size_t>(width) * height * 4u);
        for (int y = 0; y < height; ++y)
            std::memcpy(&frame[static_cast<size_t>(y) * width * 4u], pixels + (height - 1 - y) * width, static_cast<size_t>(width) * 4u);
        long start = tell(); fourcc("00db"); u32(frame.size());
        out.write(reinterpret_cast<const char*>(&frame[0]), frame.size()); pad();
        addIndex("00db", 0x10, static_cast<uint32_t>(start - moviStart), frame.size()); ++frameCount;
    }
    void addAudio(const int16_t* pcm, int count) {
        if (!openFlag || !pcm || count <= 0) return;
        uint32_t bytes = static_cast<uint32_t>(count * 2);
        long start = tell(); fourcc("01wb"); u32(bytes);
        out.write(reinterpret_cast<const char*>(pcm), bytes); pad();
        addIndex("01wb", 0, static_cast<uint32_t>(start - moviStart), bytes); audioSamples += count;
    }
    void close() {
        if (!openFlag) { if (out.is_open()) out.close(); return; }
        long afterMovi = tell(); seek(moviListSizePos); u32(afterMovi - moviListSizePos - 4); seek(afterMovi);
        fourcc("idx1"); u32(index.size() * 16u);
        for (size_t i = 0; i < index.size(); ++i) {
            out.write(index[i].id, 4); u32(index[i].flags); u32(index[i].offset); u32(index[i].size);
        }
        long end = tell(); seek(avihFramesPos); u32(frameCount); seek(strhVidLenPos); u32(frameCount);
        seek(strhAudLenPos); u32(audioSamples); seek(riffSizePos); u32(end - 8); seek(end);
        out.close(); openFlag = false;
    }
private:
    int width, height, fps, scale, sampleRate, frameCount, audioSamples;
    std::ofstream out; std::vector<AviIndexEntry> index;
    long riffSizePos, hdrlSizePos, moviListSizePos, moviStart, avihFramesPos, strhVidLenPos, strhAudLenPos;
    bool openFlag;
    long tell() { return static_cast<long>(out.tellp()); }
    void seek(long p) { out.seekp(p, std::ios::beg); }
    void fourcc(const char* s) { out.write(s, 4); }
    void u16(uint16_t v) { char b[2] = { char(v), char(v >> 8) }; out.write(b, 2); }
    void u32(uint32_t v) { char b[4] = { char(v), char(v >> 8), char(v >> 16), char(v >> 24) }; out.write(b, 4); }
    void s32(int32_t v) { u32(static_cast<uint32_t>(v)); }
    void pad() { if (tell() & 1) { char z = 0; out.write(&z, 1); } }
    void addIndex(const char* id, uint32_t flags, uint32_t offset, uint32_t size) {
        AviIndexEntry e; std::memcpy(e.id, id, 4); e.flags = flags; e.offset = offset; e.size = size; index.push_back(e);
    }
    void writeHeaders() {
        fourcc("RIFF"); riffSizePos = tell(); u32(0); fourcc("AVI ");
        fourcc("LIST"); hdrlSizePos = tell(); u32(0); fourcc("hdrl");
        fourcc("avih"); u32(56); u32(uint32_t(1000000ull*scale/fps)); u32(uint32_t(uint64_t(width)*height*4*fps/scale)); u32(0); u32(0x10);
        avihFramesPos = tell(); u32(0); u32(0); u32(2); u32(width * height * 4); u32(width); u32(height);
        u32(0); u32(0); u32(0); u32(0);
        fourcc("LIST"); long vidSize = tell(); u32(0); fourcc("strl"); fourcc("strh"); u32(56);
        fourcc("vids"); fourcc("DIB "); u32(0); u16(0); u16(0); u32(0); u32(scale); u32(fps); u32(0);
        strhVidLenPos = tell(); u32(0); u32(width * height * 4); u32(0xFFFFFFFFu); u32(0);
        u16(0); u16(0); u16(width); u16(height); fourcc("strf"); u32(40); u32(40); s32(width); s32(height);
        u16(1); u16(32); u32(0); u32(width * height * 4); s32(0); s32(0); u32(0); u32(0);
        long afterVid = tell(); seek(vidSize); u32(afterVid - vidSize - 4); seek(afterVid);
        fourcc("LIST"); long audSize = tell(); u32(0); fourcc("strl"); fourcc("strh"); u32(56);
        fourcc("auds"); u32(0); u32(0); u16(0); u16(0); u32(0); u32(1); u32(sampleRate); u32(0);
        strhAudLenPos = tell(); u32(0); u32(2048); u32(0xFFFFFFFFu); u32(2);
        u16(0); u16(0); u16(0); u16(0); fourcc("strf"); u32(16); u16(1); u16(1); u32(sampleRate);
        u32(sampleRate * 2); u16(2); u16(16); long afterAud = tell(); seek(audSize); u32(afterAud - audSize - 4); seek(afterAud);
        long afterHdrl = tell(); seek(hdrlSizePos); u32(afterHdrl - hdrlSizePos - 4); seek(afterHdrl);
        fourcc("LIST"); moviListSizePos = tell(); u32(0); fourcc("movi"); moviStart = tell();
    }
};

const uint8_t FONT_DIGITS[10][7] = {
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}
};
const uint8_t FONT_LETTERS[26][7] = {
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};

const uint8_t* glyph(char c) {
    static const uint8_t blank[7] = {0,0,0,0,0,0,0};
    static const uint8_t dash[7] = {0,0,0,31,0,0,0};
    static const uint8_t colon[7] = {0,4,4,0,4,4,0};
    static const uint8_t dot[7] = {0,0,0,0,0,4,4};
    static const uint8_t slash[7] = {1,2,2,4,8,8,16};
    static const uint8_t lt[7] = {2,4,8,16,8,4,2};
    static const uint8_t gt[7] = {8,4,2,1,2,4,8};
    static const uint8_t plus[7] = {0,4,4,31,4,4,0};
    static const uint8_t bang[7] = {4,4,4,4,4,0,4};
    static const uint8_t question[7] = {14,17,1,2,4,0,4};
    static const uint8_t lparen[7] = {2,4,8,8,8,4,2};
    static const uint8_t rparen[7] = {8,4,2,2,2,4,8};
    static const uint8_t equals[7] = {0,0,31,0,31,0,0};
    static const uint8_t percent[7] = {17,2,4,8,17,0,0};
    static const uint8_t underscore[7] = {0,0,0,0,0,0,31};
    static const uint8_t quote[7] = {4,4,0,0,0,0,0};
    static const uint8_t lbracket[7] = {14,8,8,8,8,8,14};
    static const uint8_t rbracket[7] = {14,2,2,2,2,2,14};
    static const uint8_t comma[7] = {0,0,0,0,0,4,8};
    c = char(std::toupper(static_cast<unsigned char>(c)));
    if (c >= 'A' && c <= 'Z') return FONT_LETTERS[c - 'A'];
    if (c >= '0' && c <= '9') return FONT_DIGITS[c - '0'];
    switch (c) { case '-': return dash; case ':': return colon; case '.': return dot; case '/': return slash;
        case '<': return lt; case '>': return gt; case '+': return plus; case '!': return bang; case '?': return question;
        case '(': return lparen; case ')': return rparen; case '=': return equals; case '%': return percent;
        case '_': return underscore; case '\'': return quote; case '[': return lbracket; case ']': return rbracket; case ',': return comma; }
    return blank;
}

int textWidth(const std::string& text, int scale = 2) { return static_cast<int>(text.size()) * 6 * scale; }

bool pointInRect(int x, int y, const SDL_Rect& r) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

std::string scancodeName(SDL_Scancode key) {
    if (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_Z) return std::string(1, char('A' + key - SDL_SCANCODE_A));
    if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_9) return std::string(1, char('1' + key - SDL_SCANCODE_1));
    switch (key) {
        case SDL_SCANCODE_0: return "0"; case SDL_SCANCODE_UP: return "UpArrow"; case SDL_SCANCODE_DOWN: return "DownArrow";
        case SDL_SCANCODE_LEFT: return "LeftArrow"; case SDL_SCANCODE_RIGHT: return "RightArrow";
        case SDL_SCANCODE_RETURN: return "Enter"; case SDL_SCANCODE_BACKSPACE: return "Back";
        case SDL_SCANCODE_SPACE: return "Space"; case SDL_SCANCODE_MINUS: return "Minus"; case SDL_SCANCODE_EQUALS: return "Equals";
        case SDL_SCANCODE_F1: return "F1"; case SDL_SCANCODE_F2: return "F2"; case SDL_SCANCODE_F3: return "F3";
        case SDL_SCANCODE_F4: return "F4"; case SDL_SCANCODE_F5: return "F5"; case SDL_SCANCODE_F6: return "F6";
        case SDL_SCANCODE_F7: return "F7"; case SDL_SCANCODE_F8: return "F8"; case SDL_SCANCODE_F9: return "F9";
        case SDL_SCANCODE_F10: return "F10"; case SDL_SCANCODE_F11: return "F11"; case SDL_SCANCODE_F12: return "F12";
        default: return "Unassigned";
    }
}

std::string controllerButtonName(int button) {
    switch(button){case SDL_CONTROLLER_BUTTON_A:return"PAD A";case SDL_CONTROLLER_BUTTON_B:return"PAD B";case SDL_CONTROLLER_BUTTON_X:return"PAD X";case SDL_CONTROLLER_BUTTON_Y:return"PAD Y";
        case SDL_CONTROLLER_BUTTON_BACK:return"PAD BACK";case SDL_CONTROLLER_BUTTON_GUIDE:return"PAD GUIDE";case SDL_CONTROLLER_BUTTON_START:return"PAD START";
        case SDL_CONTROLLER_BUTTON_LEFTSTICK:return"PAD L3";case SDL_CONTROLLER_BUTTON_RIGHTSTICK:return"PAD R3";
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:return"PAD LB";case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:return"PAD RB";
        case SDL_CONTROLLER_BUTTON_DPAD_UP:return"PAD UP";case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return"PAD DOWN";case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return"PAD LEFT";case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return"PAD RIGHT";
        case SDL_CONTROLLER_BUTTON_MISC1:return"PAD MISC";case SDL_CONTROLLER_BUTTON_PADDLE1:return"PAD P1";case SDL_CONTROLLER_BUTTON_PADDLE2:return"PAD P2";
        case SDL_CONTROLLER_BUTTON_PADDLE3:return"PAD P3";case SDL_CONTROLLER_BUTTON_PADDLE4:return"PAD P4";case SDL_CONTROLLER_BUTTON_TOUCHPAD:return"PAD TOUCH";
        default:return button<0?"NONE":"PAD BUTTON "+std::to_string(button);}
}

std::string controllerAxisName(int axis) {
    switch (axis) {
        case SDL_CONTROLLER_AXIS_LEFTX: return "LEFT X";
        case SDL_CONTROLLER_AXIS_LEFTY: return "LEFT Y";
        case SDL_CONTROLLER_AXIS_RIGHTX: return "RIGHT X";
        case SDL_CONTROLLER_AXIS_RIGHTY: return "RIGHT Y";
        case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return "LEFT TRIGGER";
        case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return "RIGHT TRIGGER";
        default: return "AXIS " + std::to_string(axis);
    }
}

std::string padBindingName(const PadBinding& binding) {
    if (binding.kind == PAD_BIND_NONE) return "NONE";
    if (binding.kind == PAD_BIND_STANDARD_DIRECTION) {
        const char* names[4] = { "DPAD/LSTICK UP", "DPAD/LSTICK DOWN", "DPAD/LSTICK LEFT", "DPAD/LSTICK RIGHT" };
        return binding.control >= 0 && binding.control < 4 ? names[binding.control] : "DPAD/LSTICK";
    }
    if (binding.kind == PAD_BIND_GAMEPAD_BUTTON) return controllerButtonName(binding.control);
    if (binding.kind == PAD_BIND_GAMEPAD_AXIS) return "PAD " + controllerAxisName(binding.control) + (binding.direction < 0 ? " -" : " +");
    if (binding.kind == PAD_BIND_JOYSTICK_BUTTON) return "JOY BUTTON " + std::to_string(binding.control + 1);
    if (binding.kind == PAD_BIND_JOYSTICK_AXIS) return "JOY AXIS " + std::to_string(binding.control) + (binding.direction < 0 ? " -" : " +");
    if (binding.kind == PAD_BIND_JOYSTICK_HAT) {
        std::string dir = binding.direction == SDL_HAT_UP ? "UP" : binding.direction == SDL_HAT_DOWN ? "DOWN" :
            binding.direction == SDL_HAT_LEFT ? "LEFT" : binding.direction == SDL_HAT_RIGHT ? "RIGHT" : std::to_string(binding.direction);
        return "JOY HAT " + std::to_string(binding.control) + " " + dir;
    }
    return "NONE";
}

std::string padBindingToken(const PadBinding& binding) {
    if (binding.kind == PAD_BIND_STANDARD_DIRECTION) return "SDLDirection" + std::to_string(binding.control);
    if (binding.kind == PAD_BIND_GAMEPAD_BUTTON) return "SDLButton" + std::to_string(binding.control);
    if (binding.kind == PAD_BIND_GAMEPAD_AXIS) return "SDLAxis" + std::to_string(binding.control) + (binding.direction < 0 ? "-" : "+");
    if (binding.kind == PAD_BIND_JOYSTICK_BUTTON) return "JoyButton" + std::to_string(binding.control);
    if (binding.kind == PAD_BIND_JOYSTICK_AXIS) return "JoyAxis" + std::to_string(binding.control) + (binding.direction < 0 ? "-" : "+");
    if (binding.kind == PAD_BIND_JOYSTICK_HAT) return "JoyHat" + std::to_string(binding.control) + ":" + std::to_string(binding.direction);
    return "NONE";
}

PadBinding parsePadBinding(const std::string& token) {
    if (token.empty() || token == "NONE" || token == "Unassigned") return PadBinding();
    if (token.find("SDLDirection") == 0) return PadBinding(PAD_BIND_STANDARD_DIRECTION, std::atoi(token.c_str() + 12), 0);
    if (token.find("SDLButton") == 0) { int button = std::atoi(token.c_str() + 9); return button < 0 ? PadBinding() : PadBinding(PAD_BIND_GAMEPAD_BUTTON, button, 0); }
    if (token.find("SDLAxis") == 0) {
        const char* p = token.c_str() + 7; int axis = std::atoi(p); char last = token.empty() ? '+' : token[token.size() - 1];
        return PadBinding(PAD_BIND_GAMEPAD_AXIS, axis, last == '-' ? -1 : 1);
    }
    if (token.find("JoyButton") == 0) { int button = std::atoi(token.c_str() + 9); return button < 0 ? PadBinding() : PadBinding(PAD_BIND_JOYSTICK_BUTTON, button, 0); }
    if (token.find("JoyAxis") == 0) {
        const char* p = token.c_str() + 7; int axis = std::atoi(p); char last = token.empty() ? '+' : token[token.size() - 1];
        return PadBinding(PAD_BIND_JOYSTICK_AXIS, axis, last == '-' ? -1 : 1);
    }
    if (token.find("JoyHat") == 0) {
        size_t colon = token.find(':');
        if (colon != std::string::npos) return PadBinding(PAD_BIND_JOYSTICK_HAT, std::atoi(token.substr(6, colon - 6).c_str()), std::atoi(token.substr(colon + 1).c_str()));
    }
    return PadBinding();
}

SDL_Scancode parseScancode(const std::string& value) {
    if (value.size() == 1 && value[0] >= 'A' && value[0] <= 'Z') return SDL_SCANCODE_A + value[0] - 'A';
    if(value.size()==1&&value[0]>='1'&&value[0]<='9')return SDL_SCANCODE_1+value[0]-'1';if(value=="0")return SDL_SCANCODE_0;
    if (value == "UpArrow") return SDL_SCANCODE_UP; if (value == "DownArrow") return SDL_SCANCODE_DOWN;
    if (value == "LeftArrow") return SDL_SCANCODE_LEFT; if (value == "RightArrow") return SDL_SCANCODE_RIGHT;
    if (value == "Enter") return SDL_SCANCODE_RETURN; if (value == "Back" || value == "Backspace") return SDL_SCANCODE_BACKSPACE;
    if (value == "Space") return SDL_SCANCODE_SPACE; if (value == "Minus") return SDL_SCANCODE_MINUS;
    if (value == "Equals") return SDL_SCANCODE_EQUALS;
    if(value.size()>=2&&value[0]=='F'){int n=std::atoi(value.c_str()+1);if(n>=1&&n<=12)return SDL_SCANCODE_F1+n-1;}
    return SDL_SCANCODE_UNKNOWN;
}

char scancodeCharacter(SDL_Scancode key, bool shift) {
    if (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_Z) return char((shift ? 'A' : 'a') + key - SDL_SCANCODE_A);
    if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_9) return char('1' + key - SDL_SCANCODE_1);
    if (key == SDL_SCANCODE_0) return '0'; if (key == SDL_SCANCODE_SPACE) return ' ';
    if (key == SDL_SCANCODE_MINUS) return shift ? '_' : '-'; if (key == SDL_SCANCODE_EQUALS) return shift ? '+' : '=';
    return 0;
}

void drawText(SDLApi& sdl, SDL_Renderer* renderer, int x, int y, const std::string& text, int scale,
              Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha = 255) {
    sdl.SetRenderDrawColor(renderer, red, green, blue, alpha);
    int cursor = x;
    for (size_t i = 0; i < text.size(); ++i) {
        const uint8_t* rows = glyph(text[i]);
        for (int row = 0; row < 7; ++row) for (int col = 0; col < 5; ++col) {
            if (rows[row] & (1u << (4 - col))) {
                SDL_Rect r = { cursor + col * scale, y + row * scale, scale, scale };
                sdl.RenderFillRect(renderer, &r);
            }
        }
        cursor += 6 * scale;
    }
}

void drawPanel(SDLApi& sdl, SDL_Renderer* renderer, const SDL_Rect& rect, Uint8 r = 12, Uint8 g = 20, Uint8 b = 32) {
    sdl.SetRenderDrawColor(renderer, r, g, b, 255); sdl.RenderFillRect(renderer, &rect);
    sdl.SetRenderDrawColor(renderer, 78, 139, 196, 255); sdl.RenderDrawRect(renderer, &rect);
}

void drawButton(SDLApi& sdl, SDL_Renderer* renderer, const SDL_Rect& rect, const std::string& label, bool hot = false) {
    sdl.SetRenderDrawColor(renderer, hot ? 45 : 28, hot ? 102 : 58, hot ? 150 : 86, 255); sdl.RenderFillRect(renderer, &rect);
    sdl.SetRenderDrawColor(renderer, hot ? 170 : 96, hot ? 220 : 158, 255, 255); sdl.RenderDrawRect(renderer, &rect);
    int scale = rect.w >= textWidth(label, 2) + 16 ? 2 : 1;
    drawText(sdl, renderer, rect.x + std::max(6, (rect.w - textWidth(label, scale)) / 2), rect.y + (rect.h - 7 * scale) / 2, label, scale, 238, 244, 250);
}

void drawTextBox(SDLApi& sdl, SDL_Renderer* renderer, const SDL_Rect& rect, const std::string& label, const std::string& value, bool active) {
    drawText(sdl, renderer, rect.x, rect.y - 23, label, 2, 150, 195, 230);
    sdl.SetRenderDrawColor(renderer, active ? 22 : 8, active ? 55 : 18, active ? 82 : 28, 255); sdl.RenderFillRect(renderer, &rect);
    sdl.SetRenderDrawColor(renderer, active ? 255 : 86, active ? 210 : 144, active ? 90 : 190, 255); sdl.RenderDrawRect(renderer, &rect);
    drawText(sdl, renderer, rect.x + 10, rect.y + 11, value + (active ? "_" : ""), 2, 235, 242, 248);
}

// Display the native desktop file/folder chooser. No embedded file browser.
// Linux uses the desktop's file chooser (zenity or KDE kdialog), macOS uses
// the standard AppleScript-backed Cocoa open panel. Commands are fixed strings.

}
