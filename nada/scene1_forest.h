#ifndef SCENE1_FOREST_H
#define SCENE1_FOREST_H

#include "scene_common.h"

inline void buildScene1(Scene& s)
{
    s.name = "Scene 1 - Forest outside the cabin";

    // ground: grass / dirt / leaves texture, tiled 14 x 14 times over 44 x 44 units ----
    setGround(s, 22.0f, 14.0f, "textures/forest_ground.png");
    s.groundShininess = 4.0f;                       // soil and moss barely shine


    s.bounds = { -20.0f, 20.0f, -20.0f, 20.0f };
    s.playerStart = glm::vec3(0.0f, 0.0f, 14.0f);
    s.playerStartYaw = -90.0f;        // looking towards -z

    // sun + mist look of this scene (the sun is in sun_light.h) ----
    s.sunDirection = glm::vec3(-0.40f, -0.85f, -0.30f);  // low sun: light comes from the side, trees get a bright and a dark side
    s.sunBrightness = 1.3f;
    s.fogColor = glm::vec3(0.17f, 0.23f, 0.21f);         // grey-green forest mist (also the background colour)
    s.fogDensity = 0.030f;

    

    {   // 1) big old tree stump (the file in pine_tree_01 is a stump): sways like it is creaking in horror mode
        Transform t;
        t.position = glm::vec3(-11.0f, 0.0f, -13.0f);
        t.rotationDeg = glm::vec3(0.0f, 35.0f, 0.0f);
        SceneObject& o = s.addObject("tree_stump", "models/scene1/pine_tree_01", t, 3.0f);   // real stump size (11 made it a hill)
        o.shininess = 8.0f;
        o.horror = HorrorInfo{ HorrorMotion::Sway, 0.7f, 2.0f, 0.0f };
    }
    {   // 2) rocks with moss: sudden shakes in horror mode
        Transform t;
        t.position = glm::vec3(14.0f, 0.0f, -10.0f);
        t.rotationDeg = glm::vec3(0.0f, -20.0f, 0.0f);
        SceneObject& o = s.addObject("rock_moss", "models/scene1/rock_moss_set_01", t, 6.0f);
        o.shininess = 16.0f;
        o.horror = HorrorInfo{ HorrorMotion::Twitch, 0.45f, 3.0f, 1.2f };
    }
    {   // 3) dead tree trunk: slowly breathes in horror mode
        Transform t;
        t.position = glm::vec3(12.0f, 0.0f, 4.0f);
        SceneObject& o = s.addObject("dead_trunk", "models/scene1/dead_tree_trunk", t, 5.0f);
        o.shininess = 4.0f;
        o.horror = HorrorInfo{ HorrorMotion::Breathe, 0.9f, 0.06f, 2.4f };
    }
    {   // 4) fern bush (the file in fir_tree_01 is a fern): drifts in a small slow circle in horror mode
        Transform t;
        t.position = glm::vec3(-14.0f, 0.0f, 3.0f);
        SceneObject& o = s.addObject("fern", "models/scene1/fir_tree_01", t, 2.0f);   // real fern size
        o.shininess = 8.0f;
        o.horror = HorrorInfo{ HorrorMotion::Drift, 0.5f, 0.35f, 4.0f };
    }

    
}

#endif
