
#ifndef WORLD_SHADER_H
#define WORLD_SHADER_H

#include <string>

#include "sun_light.h"
#include "mariam/interactions.h"
#include "player_camera/flashlight.h"

inline const char* WORLD_VERTEX_SHADER = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos   = vec3(model * vec4(aPos, 1.0));
    Normal    = mat3(transpose(inverse(model))) * aNormal;   // normal matrix (Lab 5 ch. 2)
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// declarations every light function can use
inline const char* WORLD_FRAGMENT_HEADER = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

struct Material {
    sampler2D texture_diffuse1;    // set by Mesh::Draw (Lab 4)
    sampler2D texture_specular1;
    bool  hasDiffuse;
    bool  hasSpecular;
    float shininess;
};
uniform Material material;

uniform vec3  viewPos;       // camera position
uniform vec3  objectTint;    // multiplies the texture (colour-change animation, white = unchanged)
uniform vec3  fogColor;      // forest mist
uniform float fogDensity;

vec3 gDiffuse;               // surface colour of this fragment (filled in main)
vec3 gSpecular;              // surface shininess colour of this fragment (filled in main)
)";

inline const char* WORLD_FRAGMENT_MAIN_BEGIN = R"(
void main()
{
    vec4 tex = material.hasDiffuse ? texture(material.texture_diffuse1, TexCoords) : vec4(0.7, 0.7, 0.7, 1.0);
    if (tex.a < 0.1) discard;                     // transparent parts of textures (leaves, needles ...)
    gDiffuse  = tex.rgb * objectTint;
    gSpecular = material.hasSpecular ? texture(material.texture_specular1, TexCoords).rgb : vec3(0.15);

    vec3 norm = normalize(Normal);
    if (!gl_FrontFacing) norm = -norm;            // thin models are lit on both sides
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 result = vec3(0.0);
)";

inline const char* WORLD_FRAGMENT_MAIN_END = R"(
    // forest mist: far things fade into the fog colour
    float d = length(viewPos - FragPos);
    float fog = clamp(1.0 - exp(-pow(d * fogDensity, 2.0)), 0.0, 1.0);
    result = mix(result, fogColor, fog);

    FragColor = vec4(result, 1.0);
}
)";


inline std::string buildWorldFragmentShader()
{
    std::string functions = SUN_GLSL;                                 
    std::string calls = "    result += CalcDirLight(dirLight, norm, viewDir);\n";
    functions += POINT_GLSL;
    calls += POINT_CALL_GLSL;
    functions += SPOT_GLSL;          // youssef flashlight (spot light)
    calls += SPOT_CALL_GLSL;


    return std::string(WORLD_FRAGMENT_HEADER) + functions + WORLD_FRAGMENT_MAIN_BEGIN + calls + WORLD_FRAGMENT_MAIN_END;
}

#endif
