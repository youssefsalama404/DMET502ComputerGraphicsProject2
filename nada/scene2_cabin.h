#ifndef SCENE2_CABIN_H
#define SCENE2_CABIN_H

#include "scene_common.h"

inline void buildScene2(Scene& s)
{
    s.name = "Scene 2 - Inside the cabin";

    setGround(s, 8.0f, 4.0f, "textures/wood_floor.png");    // wooden floor of the room
    s.groundShininess = 24.0f;          // varnished boards: a little shiny

    s.bounds = { -6.0f, 6.0f, -6.0f, 6.0f };    // one room: 12 x 12 units
    s.playerStart = glm::vec3(0.0f, 0.0f, 2.0f);   // a bit into the room so the 3rd person camera fits behind bb8
    s.playerStartYaw = -90.0f;

    s.sunDirection = glm::vec3(0.30f, -1.0f, -0.20f);// dim light through a window
    s.sunBrightness = 0.7f;
    s.fogColor = glm::vec3(0.07f, 0.05f, 0.04f);  // dark warm room
    s.fogDensity = 0.030f;

}

#endif
