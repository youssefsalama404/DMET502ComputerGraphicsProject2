// youssef my scenery models (all different from nadas and mariams)
// call once after scenes.load() for each scene, same as mariams interactive objects
#ifndef YOUSSEF_MODELS_H
#define YOUSSEF_MODELS_H

#include <random>
#include <string>
#include <vector>

#include "nada/scene_common.h"

namespace YoussefModels
{
    // loads a model file once so lots of copies can share it (way faster than loading it 40 times)
    inline Model* loadOnce(Scene& s, const std::string& path)
    {
        s.models.push_back(std::make_unique<Model>(findModelFile(path)));
        if (!s.models.back()->loaded) std::cout << "[WARNING] cant find " << path << "\n";
        return s.models.back().get();
    }

    // one copy of a shared model, sized so its widest side = size, standing on its own ground (its y = 0)
    inline SceneObject& addCopy(Scene& s, const std::string& name, Model* m, glm::vec3 pos, float rotY, float size)
    {
        s.objects.emplace_back();
        SceneObject& o = s.objects.back();
        o.name = name;
        o.model = m;
        o.base.position = pos;
        o.base.rotationDeg = glm::vec3(0.0f, rotY, 0.0f);
        o.current = o.base;

        if (m->loaded)
        {
            glm::vec3 ext = m->boundsMax - m->boundsMin;
            float k = size / glm::max(ext.x, glm::max(ext.y, ext.z));  // scale so it ends up the size we want
            glm::vec3 c = 0.5f * (m->boundsMin + m->boundsMax);
            o.fitMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(k)) * glm::translate(glm::mat4(1.0f), glm::vec3(-c.x, 0.0f, -c.z));  // middle on x z, keep its own ground
        }
        else  // model missing = bark box like nadas placeholder
        {
            o.usePlaceholder = true;
            o.fitMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(size)) * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.5f, 0.0f));
        }
        return o;
    }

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

            // 2) 3) 4) trees: a ring of them around the edge so the boundry looks like the forest gets too thick
            // plus some spread around inside. each file is loaded once and shared by all its copies
            Model* trees[3] = {
                loadOnce(s, "models/youssef/trees/pine_tree.glb"),
                loadOnce(s, "models/youssef/trees/pine_tree (1).glb"),
                loadOnce(s, "models/youssef/trees/tree_gn.glb"),
            };
            float minSize[3] = { 8.0f, 7.0f, 9.0f };   // random size range per tree type (widest side)
            float maxSize[3] = { 12.0f, 11.0f, 13.0f };

            std::mt19937 rng(502);  // fixed seed = same "random" forest every run (and in the video)
            auto rnd = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
            int count = 0;

            auto plant = [&](glm::vec3 pos) {
                int type = (int)rnd(0.0f, 2.999f);  // pick one of the 3 trees
                SceneObject& o = addCopy(s, "tree_" + std::to_string(count++), trees[type], pos, rnd(0.0f, 360.0f), rnd(minSize[type], maxSize[type]));
                o.shininess = 6.0f;
                o.horror = HorrorInfo{ HorrorMotion::Sway, rnd(0.5f, 0.9f), rnd(1.5f, 2.5f), rnd(0.0f, 6.28f) };  // sway in horror mode, each a bit different
            };

            // edge ring: walk around the square just outside where bb8 can go (bounds are -20..20, ground is -22..22)
            for (float a = -20.0f; a < 20.0f; a += rnd(3.5f, 5.0f))
            {
                plant(glm::vec3(a, 0.0f, -21.0f + rnd(-0.6f, 0.6f)));  // back
                plant(glm::vec3(a + 2.0f, 0.0f, 21.0f + rnd(-0.6f, 0.6f)));  // front
                plant(glm::vec3(-21.0f + rnd(-0.6f, 0.6f), 0.0f, a + 1.0f));  // left
                plant(glm::vec3(21.0f + rnd(-0.6f, 0.6f), 0.0f, a + 3.0f));  // right
            }

            // a few inside, kept away from everything else so nothing overlaps and the paths stay open
            std::vector<glm::vec3> taken = {
                { 0, 0, 14 }, { 0, 0, -12 },                                     // bb8 start, hut
                { -11, 0, -13 }, { 14, 0, -10 }, { 12, 0, 4 }, { -14, 0, 3 },     // nadas models
                { 3, 0, 6 }, { -5, 0, 0 }, { 3.8f, 0, -8.6f }, { -3.6f, 0, -8.8f },  // mariams objects (chair + chest are by the hut now)
                { -3, 0, 10 }, { 8, 0, 0 },                                      // mariams lamps
            };
            int inside = 0;
            for (int tries = 0; tries < 500 && inside < 8; tries++)
            {
                glm::vec3 p(rnd(-17.0f, 17.0f), 0.0f, rnd(-17.0f, 17.0f));
                bool ok = true;
                for (const glm::vec3& q : taken)
                    if (glm::length(p - q) < 5.0f) { ok = false; break; }  // at least 5 units from anything
                if (!ok) continue;
                plant(p);
                taken.push_back(p);
                inside++;
            }
        }
        else  // scene 2 cabin
        {
            // walls: 3 wallpaper panels on each side so the room is closed and the wallpaper isnt stretched
            // they sit just outside the rooms boundry (-6..6) so bb8 stops right before them
            Model* wall = loadOnce(s, "models/youssef/wallpaper.glb");
            const float edge = 6.2f;               // how far the walls are from the middle
            const float panel = 2.0f * edge / 3.0f;  // 3 panels fill one side exactly
            for (int i = 0; i < 3; i++)
            {
                float along = -edge + panel * (i + 0.5f);  // middle of this panel along the side
                addCopy(s, "wall_back_" + std::to_string(i), wall, glm::vec3(along, 0.0f, -edge), 90.0f, panel);
                addCopy(s, "wall_front_" + std::to_string(i), wall, glm::vec3(along, 0.0f, edge), 90.0f, panel);
                addCopy(s, "wall_left_" + std::to_string(i), wall, glm::vec3(-edge, 0.0f, along), 0.0f, panel);
                addCopy(s, "wall_right_" + std::to_string(i), wall, glm::vec3(edge, 0.0f, along), 0.0f, panel);
            }
            for (SceneObject& o : s.objects)
                if (o.name.rfind("wall_", 0) == 0) o.shininess = 8.0f;  // paper isnt shiny

            // my other cabin models (Khronos glTF sample models, licences next to them in models/youssef/cabin)
            {   // 2) old leather sofa against the right wall, facing into the room
                Transform t;
                t.position = glm::vec3(5.0f, 0.0f, 1.0f);
                t.rotationDeg = glm::vec3(0.0f, -90.0f, 0.0f);
                SceneObject& o = s.addObject("sofa", "models/youssef/cabin/SheenWoodLeatherSofa.glb", t, 2.4f);
                o.shininess = 16.0f;
                o.horror = HorrorInfo{ HorrorMotion::Breathe, 0.8f, 0.04f, 0.5f };  // swells like something is under it
            }
            {   // 3) pot of glowing coals in the middle of the room = the fire (point light sits on it, see interactions.h)
                Transform t;
                t.position = glm::vec3(-2.0f, 0.0f, -2.5f);
                SceneObject& o = s.addObject("coal_pot", "models/youssef/cabin/PotOfCoals.glb", t, 0.8f);
                o.shininess = 48.0f;  // copper
                o.horror = HorrorInfo{ HorrorMotion::Drift, 0.6f, 0.15f, 1.0f };  // slides around on its own
            }
            {   // 4) fish trophy hung on the right wall above the sofa
                Transform t;
                t.position = glm::vec3(5.95f, 2.3f, 1.0f);
                t.rotationDeg = glm::vec3(0.0f, 90.0f, 0.0f);
                SceneObject& o = s.addObject("fish_trophy", "models/youssef/cabin/BarramundiFish.glb", t, 1.2f, false);
                o.shininess = 32.0f;
                o.horror = HorrorInfo{ HorrorMotion::Twitch, 0.7f, 12.0f, 2.0f };  // flaps like its still alive
            }
            {   // 5) antique camera on its tripod in the front left corner, pointing at the room
                Transform t;
                t.position = glm::vec3(-4.8f, 0.0f, 4.6f);
                t.rotationDeg = glm::vec3(0.0f, 135.0f, 0.0f);
                SceneObject& o = s.addObject("antique_camera", "models/youssef/cabin/AntiqueCamera.glb", t, 1.7f);
                o.shininess = 32.0f;
                o.horror = HorrorInfo{ HorrorMotion::Sway, 0.5f, 4.0f, 3.0f };  // slowly turns and creaks
            }
        }
    }
}

#endif
