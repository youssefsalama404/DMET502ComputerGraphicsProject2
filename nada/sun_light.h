#ifndef SUN_LIGHT_H
#define SUN_LIGHT_H

#include <glm/glm.hpp>
#include <cmath>
#include <iostream>

#include "Lab 4 code/shader.h"
#include "scene_common.h"

inline const char* SUN_GLSL = R"(
struct DirLight {
    vec3 direction;   // direction the light TRAVELS (from the sun towards the scene)
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);              // fragment -> light
    float diff = max(dot(normal, lightDir), 0.0);             // diffuse
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);   // specular

    vec3 ambient  = light.ambient  * gDiffuse;
    vec3 diffuse  = light.diffuse  * diff * gDiffuse;
    vec3 specular = light.specular * spec * gSpecular;
    return ambient + diffuse + specular;
}
)";


class SunLight
{
public:
    glm::vec3 direction{ -0.3f, -1.0f, -0.25f };
    float intensity = 1.0f;          // [ ] keys change it
    bool  animated = true;      // U key
    float shimmer = 0.25f;           // how strong the animated colour change is (0..1)

    // current values sent to the shader
    glm::vec3 color{ 1.0f };
    glm::vec3 ambient{ 0.0f }, diffuse{ 0.0f }, specular{ 0.0f };

    // use the sun settings stored in the scene (called when the scene changes)
    void applyScene(const Scene& scene)
    {
        direction = glm::normalize(scene.sunDirection);
        intensity = scene.sunBrightness;
    }

    // keyboard control - call every frame
    void handleInput(GLFWwindow* window, KeyLatch& keys)
    {
        if (keys.pressed(window, Keys::SUN_AUTO_TOGGLE))
        {
            animated = !animated;
            std::cout << "[Sun] colour animation " << (animated ? "ON" : "OFF") << "\n";
        }
        if (keys.pressed(window, Keys::SUN_NEXT_COLOR))
        {
            preset = (preset + 1) % PRESET_COUNT;
            std::cout << "[Sun] colour preset: " << presets[preset].name << "\n";
        }
        if (keys.pressed(window, Keys::SUN_DIMMER))
        {
            intensity = glm::max(0.0f, intensity - 0.15f);
            std::cout << "[Sun] brightness " << intensity << "\n";
        }
        if (keys.pressed(window, Keys::SUN_BRIGHTER))
        {
            intensity = glm::min(2.5f, intensity + 0.15f);
            std::cout << "[Sun] brightness " << intensity << "\n";
        }
    }

    // automatic colour change - call every frame with the time in seconds
    void update(float time)
    {
        glm::vec3 base = presets[preset].color;
        if (animated)
        {
            // Lab 5 ch. 3: one sin() per colour channel with speeds 2.0 / 0.7 / 1.3
            glm::vec3 wave(std::sin(time * 2.0f), std::sin(time * 0.7f), std::sin(time * 1.3f));
            color = glm::clamp(base * (1.0f + shimmer * wave), 0.0f, 1.0f);
        }
        else
            color = base;

        // Ch. 3 uses diffuse = colour*0.5 and ambient = diffuse*0.2;
        // slightly stronger ambient here so the forest is never pitch black.
        diffuse  = color * 0.5f * intensity;
        ambient  = diffuse * 0.3f;
        specular = color * 0.4f * intensity;
    }

    // send to the "dirLight" struct of the shader
    void upload(Shader& shader) const
    {
        shader.setVec3("dirLight.direction", direction);
        shader.setVec3("dirLight.ambient", ambient);
        shader.setVec3("dirLight.diffuse", diffuse);
        shader.setVec3("dirLight.specular", specular);
    }

private:
    struct Preset { const char* name; glm::vec3 color; };
    static constexpr int PRESET_COUNT = 5;
    int preset = 0;
    const Preset presets[PRESET_COUNT] = {
        { "afternoon sun (warm yellow)",  glm::vec3(1.00f, 0.92f, 0.70f) },
        { "moonlight (cold blue)",        glm::vec3(0.40f, 0.52f, 0.95f) },
        { "sunset (orange)",              glm::vec3(1.00f, 0.50f, 0.22f) },
        { "eerie mist (sickly green)",    glm::vec3(0.40f, 1.00f, 0.45f) },
        { "blood moon (red)",             glm::vec3(1.00f, 0.12f, 0.08f) },
    };
};

#endif
