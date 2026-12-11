#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H

#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <vector>

#include "scene_common.h"
#include "audio.h"
#include "scene1_forest.h"     
#include "scene2_cabin.h"    

class SceneManager
{
public:
    static constexpr int SCENE_COUNT = 2;
    Scene scenes[SCENE_COUNT];
    int current = 0;


    std::vector<std::function<void(Scene&)>> onSceneChanged;

    void load()
    {
        buildScene1(scenes[0]);
        buildScene2(scenes[1]);
        game.sceneIndex = current;
    }

    Scene& active() { return scenes[current]; }

    // keys 1 / 2: jump to a scene at any time
    void handleInput(GLFWwindow* window, KeyLatch& keys)
    {
        bool want1 = keys.pressed(window, Keys::SCENE_1);
        bool want2 = keys.pressed(window, Keys::SCENE_2);
        if (want1) switchTo(0);
        if (want2) switchTo(1);
    }

    void switchTo(int index)
    {
        if (index < 0 || index >= SCENE_COUNT || index == current) return;
        current = index;
        game.sceneIndex = index;
        std::cout << "[Scene] " << active().name << "\n";
        Audio::play("scene_switch");                       // nada scene-switch sound
        for (auto& callback : onSceneChanged) callback(active());
    }

    // call once per frame: fades the horror effect in/out and moves the objects
    void update(float dt)
    {
        float target = game.horrorOn ? 1.0f : 0.0f;
        float step = dt / 1.5f;                            // 1.5 s fade
        if (game.horrorBlend < target) game.horrorBlend = std::min(target, game.horrorBlend + step);
        if (game.horrorBlend > target) game.horrorBlend = std::max(target, game.horrorBlend - step);

        applyHorrorMotion(active(), game.time, game.horrorBlend);
    }

    // draw ground + every object with its own model matrix 
    void draw(Shader& shader)
    {
        Scene& scene = active();
        shader.setVec3("objectTint", 1.0f, 1.0f, 1.0f);

        if (scene.ground)
        {
            shader.setMat4("model", glm::mat4(1.0f));
            shader.setFloat("material.shininess", scene.groundShininess);
            scene.ground->Draw(shader);
        }

        for (SceneObject& o : scene.objects)
        {
            shader.setMat4("model", o.modelMatrix());
            shader.setVec3("objectTint", o.tint);
            shader.setFloat("material.shininess", o.shininess);
            if (o.usePlaceholder || !o.model) placeholderMesh().Draw(shader);
            else                              o.model->Draw(shader);
        }
    }

private:
    // Nada horror objects animate slowly on their own 
   
    static void applyHorrorMotion(Scene& scene, float t, float k)
    {
        for (SceneObject& o : scene.objects)
        {
            const HorrorInfo& h = o.horror;
            o.horrorPos = glm::vec3(0.0f);
            o.horrorRot = glm::vec3(0.0f);
            o.horrorScale = glm::vec3(1.0f);
            if (h.type == HorrorMotion::None || k <= 0.0f) continue;

            float a = t * h.speed + h.phase;
            switch (h.type)
            {
            case HorrorMotion::Sway:      // creaking back and forth
                o.horrorRot.z = k * h.amount * std::sin(a);
                o.horrorRot.x = k * h.amount * 0.6f * std::sin(a * 0.7f + 1.3f);
                break;
            case HorrorMotion::Breathe:   // slowly swelling and shrinking
                o.horrorScale = glm::vec3(1.0f + k * h.amount * std::sin(a),
                                          1.0f + k * h.amount * 1.5f * std::sin(a),
                                          1.0f + k * h.amount * std::sin(a));
                break;
            case HorrorMotion::Drift:     // floating in a slow circle
                o.horrorPos = k * h.amount * glm::vec3(std::sin(a), 0.15f * std::sin(a * 1.7f), std::cos(a * 0.8f));
                break;
            case HorrorMotion::Twitch:    // mostly still, then sudden shakes
            {
                float burst = std::pow(std::max(0.0f, std::sin(a)), 12.0f);
                o.horrorRot.y = k * h.amount * burst * std::sin(t * 45.0f);
                o.horrorRot.z = k * h.amount * burst * std::sin(t * 37.0f + 1.0f);
                break;
            }
            default: break;
            }
        }
    }
};

#endif
