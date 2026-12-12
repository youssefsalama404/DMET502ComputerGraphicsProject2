// youssef flashlight = spot light coming out of bb8s eye, pointing where his head faces
// the glsl is the CalcSpotLight from lab 5 (6_multiple_lights.cpp), only change is it uses
// gDiffuse / gSpecular from the world shader instead of material.diffuse like mariams point lights
// K = on / off, flickers in horror mode
#ifndef FLASHLIGHT_H
#define FLASHLIGHT_H

#include <glm/glm.hpp>
#include <cmath>
#include <iostream>

#include "Lab 4 code/shader.h"
#include "nada/scene_common.h"

namespace Keys
{
    constexpr int FLASHLIGHT = GLFW_KEY_K;
}

// shader part, added to the world shader in world_shader.h
inline const char* SPOT_GLSL = R"(
struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;        // cos of the inner angle (full brightness inside)
    float outerCutOff;   // cos of the outer angle (fades to 0 between inner and outer)

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform SpotLight spotLight;

// same as lab 5
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // attenuation (further = darker)
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // spotlight intensity (inside the cone = 1, soft edge, outside = 0)
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    // combine results
    vec3 ambient = light.ambient * gDiffuse;
    vec3 diffuse = light.diffuse * diff * gDiffuse;
    vec3 specular = light.specular * spec * gSpecular;
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    return (ambient + diffuse + specular);
}
)";

inline const char* SPOT_CALL_GLSL = "    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);\n";

class Flashlight
{
public:
    bool on = true;

    void handleInput(GLFWwindow* window, KeyLatch& keys)
    {
        if (keys.pressed(window, Keys::FLASHLIGHT))
        {
            on = !on;
            std::cout << "[Flashlight] " << (on ? "ON" : "OFF") << "\n";
        }
    }

    // call every frame after worldShader.use(), pos = bb8s eye, yaw pitch = where hes looking
    void upload(Shader& shader, glm::vec3 pos, float yaw, float pitch, float time, float horror)
    {
        // aim a bit down so the light lands on the ground in front of him
        float y = glm::radians(yaw), p = glm::radians(pitch - 8.0f);
        glm::vec3 dir(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p));

        // horror = flickers and sometimes almost dies, fades in with horror (0..1)
        float flicker = 1.0f;
        if (horror > 0.0f)
        {
            float buzz = 0.15f * std::sin(time * 37.0f) * std::sin(time * 11.0f);
            float dip = glm::smoothstep(0.6f, 0.95f, std::sin(time * 1.7f) * std::sin(time * 4.3f));  // the almost dying bits
            flicker = 1.0f - horror * (buzz + 0.85f * dip);
        }
        float power = on ? flicker : 0.0f;  // off = no light at all
        glm::vec3 color = glm::vec3(1.0f, 0.95f, 0.85f) * power;  // warm white

        shader.setVec3("spotLight.position", pos);
        shader.setVec3("spotLight.direction", dir);
        shader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
        shader.setVec3("spotLight.diffuse", color * 1.6f);
        shader.setVec3("spotLight.specular", color);
        shader.setFloat("spotLight.constant", 1.0f);
        shader.setFloat("spotLight.linear", 0.09f);       // lab 5 values, reaches about 50 units
        shader.setFloat("spotLight.quadratic", 0.032f);
        shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(15.0f)));      // a bit wider than the labs 12.5
        shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(22.0f)));  // soft edge
    }
};

#endif
