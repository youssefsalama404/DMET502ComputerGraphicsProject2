// youssef bb8 sounds
// turn on sound when he starts moving, roll sound looping while he moves, turn off sound when he stops
// uses nadas audio.h for the one shot sounds, the loop is done here cuz audio.h cant loop and stop a sound
#ifndef PLAYER_SOUNDS_H
#define PLAYER_SOUNDS_H

#include <string>
#include <algorithm>

#include "nada/audio.h"
#include "nada/scene_common.h"

class PlayerSounds
{
public:
    void load()
    {
        Audio::loadSfx("bb8_on", findAsset("player_camera/player_sounds/bb8_on.wav"));
        Audio::loadSfx("bb8_off", findAsset("player_camera/player_sounds/bb8_off.wav"));

#ifdef _WIN32
        // the roll is opened as mpegvideo cuz that one can repeat forever by itself
        std::string path = findAsset("player_camera/player_sounds/bb8_roll.wav");
        std::replace(path.begin(), path.end(), '/', '\\');  // windows sound stuff wants backslashes
        rollLoaded = Audio::detail::send("open \"" + path + "\" type mpegvideo alias bb8_roll");
        if (rollLoaded) Audio::detail::send("setaudio bb8_roll volume to 800");  // 0 to 1000, a bit quieter
#endif
    }

    // call every frame with player.moving
    void update(bool moving, float dt)
    {
        // wait a tiny bit before saying he stopped, so tapping the keys doesnt spam on off on off
        if (moving) stillTime = 0.0f;
        else stillTime += dt;
        bool rolling = stillTime < 0.2f;

        if (rolling && !wasRolling)  // just started
        {
            Audio::play("bb8_on");
            loop(true);
        }
        if (!rolling && wasRolling)  // just stopped
        {
            loop(false);
            Audio::play("bb8_off");
        }
        wasRolling = rolling;
    }

private:
    bool wasRolling = false;
    bool rollLoaded = false;
    float stillTime = 1.0f;  // starts as "been still for a while"

    void loop(bool on)
    {
#ifdef _WIN32
        if (!rollLoaded) return;
        if (on) Audio::detail::send("play bb8_roll from 0 repeat");
        else Audio::detail::send("stop bb8_roll");
#else
        (void)on;
#endif
    }
};

#endif
