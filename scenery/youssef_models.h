// youssef my scenery models (4 per scene, all different from nadas and mariams so no repeats)
// call once after scenes.load() for each scene, same as mariams interactive objects
#ifndef YOUSSEF_MODELS_H
#define YOUSSEF_MODELS_H

#include "nada/scene_common.h"

namespace YoussefModels
{
    inline void add(Scene& s, int sceneIndex)
    {
        if (sceneIndex == 0)  // scene 1 forest
        {
            {   // 1) open round hut, at the back of the clearing straight ahead of where bb8 starts
                Transform t;
                t.position = glm::vec3(0.0f, 0.0f, -12.0f);
                t.rotationDeg = glm::vec3(0.0f, 20.0f, 0.0f);
                SceneObject& o = s.addObject("hut", "models/youssef/rustic_round_shelter_open_hut_3d_model_free.glb", t, 6.0f);  // 6 = widest side in units
                o.shininess = 4.0f;  // old wood and straw not shiny
                o.horror = HorrorInfo{ HorrorMotion::Breathe, 0.6f, 0.04f, 0.7f };  // slowly breathes in horror mode
            }
            // 2) 3) 4) next models go here
        }
        else  // scene 2 cabin
        {
            // 4 models go here
        }
    }
}

#endif
