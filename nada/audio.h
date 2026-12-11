//  Nada's file,    Mariam and youssef reuse this for your sounds when needed 
//    Audio::loadSfx("footstep", findAsset("sounds/footstep.wav"));  
//    Audio::play("footstep");  

#ifndef AUDIO_H
#define AUDIO_H

#include <algorithm>
#include <iostream>
#include <map>
#include <string>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
  #define NOMINMAX
  #endif
    #ifdef APIENTRY
  #undef APIENTRY
  #endif
  #include <windows.h>
  #include <mmsystem.h>
  #ifdef _MSC_VER
    #pragma comment(lib, "winmm.lib")
  #endif
#endif

namespace Audio
{
#ifdef _WIN32
    namespace detail
    {
        inline bool musicMuted = false;
        inline bool musicLoaded = false;
        inline float pollTimer = 0.0f;

        inline bool send(const std::string& command, std::string* reply = nullptr)
        {
            char buffer[128] = { 0 };
            MCIERROR error = mciSendStringA(command.c_str(), buffer, sizeof(buffer), nullptr);
            if (error)
            {
                char text[256] = { 0 };
                mciGetErrorStringA(error, text, sizeof(text));
                std::cerr << "[Audio] '" << command << "' failed: " << text << "\n";
                return false;
            }
            if (reply) *reply = buffer;
            return true;
        }

        inline bool open(const std::string& alias, const std::string& file, bool canChangeVolume = false)
        {
            std::string path = file;
            std::replace(path.begin(), path.end(), '/', '\\');           // MCI likes backslashes
            std::string lower = path;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            bool mp3 = lower.size() > 4 && lower.substr(lower.size() - 4) == ".mp3";
            // youssef: waveaudio cant change volume so the music uses mpegvideo (works for wav too)
            return send("open \"" + path + "\" type " + (mp3 || canChangeVolume ? "mpegvideo" : "waveaudio") + " alias " + alias);
        }
    }

    inline void init() {}

    // sound effects (short sounds, can overlap with the music)
    inline void loadSfx(const std::string& name, const std::string& file)
    {
        detail::open("sfx_" + name, file);
    }
    inline void play(const std::string& name)
    {
        detail::send("play sfx_" + name + " from 0");
    }

    // background music (loops; keep calling update() every frame) 
    inline void playMusic(const std::string& file, int volume0to1000 = 450)
    {
        if (detail::musicLoaded) detail::send("close bgm");
        detail::musicLoaded = detail::open("bgm", file, true);
        if (detail::musicLoaded)
        {
            detail::send("setaudio bgm volume to " + std::to_string(volume0to1000));
            detail::send("play bgm from 0");
        }
    }
    inline void toggleMusic()
    {
        if (!detail::musicLoaded) return;
        detail::musicMuted = !detail::musicMuted;
        detail::send(detail::musicMuted ? "pause bgm" : "resume bgm");
        std::cout << "[Audio] music " << (detail::musicMuted ? "OFF" : "ON") << "\n";
    }
    inline void update(float dt)     // restarts the music when it reaches its end
    {
        if (!detail::musicLoaded || detail::musicMuted) return;
        detail::pollTimer += dt;
        if (detail::pollTimer < 0.25f) return;
        detail::pollTimer = 0.0f;
        std::string mode;
        if (detail::send("status bgm mode", &mode) && mode == "stopped")
            detail::send("play bgm from 0");
    }
    inline void shutdown() { mciSendStringA("close all", nullptr, 0, nullptr); }

#else   
    inline void init() { std::cout << "[Audio] sound is only implemented for Windows (winmm); running silent.\n"; }
    inline void loadSfx(const std::string&, const std::string&) {}
    inline void play(const std::string&) {}
    inline void playMusic(const std::string&, int = 450) {}
    inline void toggleMusic() {}
    inline void update(float) {}
    inline void shutdown() {}
#endif
}

#endif
