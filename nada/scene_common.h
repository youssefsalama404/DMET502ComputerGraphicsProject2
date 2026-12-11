
//  Nada  loader, scenes, sun, Scene 1 models, horror object motion, sounds
//    youssef player, cameras, bounds, Scene 2 models, flashlight
//   mariam  interactions, point lights, interactive models, horror light flicker
#ifndef SCENE_COMMON_H
#define SCENE_COMMON_H

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cctype>
#include <deque>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Lab 4 code/model.h"

namespace Keys
{
    // nada
    constexpr int SCENE_1          = GLFW_KEY_1;            // go to Scene 1 at any time
    constexpr int SCENE_2          = GLFW_KEY_2;            // go to Scene 2 at any time
    constexpr int HORROR_TOGGLE    = GLFW_KEY_H;            // horror effect on/off (everyone reacts to it)
    constexpr int SUN_AUTO_TOGGLE  = GLFW_KEY_U;            // sun colour: animated <-> fixed
    constexpr int SUN_NEXT_COLOR   = GLFW_KEY_I;            // sun colour: next preset
    constexpr int SUN_DIMMER       = GLFW_KEY_LEFT_BRACKET; // sun darker
    constexpr int SUN_BRIGHTER     = GLFW_KEY_RIGHT_BRACKET;// sun brighter
    constexpr int MUSIC_TOGGLE     = GLFW_KEY_M;            // background music on/off
    constexpr int QUIT             = GLFW_KEY_ESCAPE;

    // youssef: W A S D move, arrow keys turn,
    //   view buttons e.g. T = Top, F = Front, G = Side, V = Perspective toggle
    //  mariam: E = interact
}


class KeyLatch
{
    std::map<int, bool> wasDown;
public:
    bool pressed(GLFWwindow* window, int key)
    {
        bool now = glfwGetKey(window, key) == GLFW_PRESS;
        bool before = wasDown[key];
        wasDown[key] = now;
        return now && !before;
    }
};

inline std::string findAsset(const std::string& relative)
{
    std::vector<std::string> roots;
#ifdef PROJECT_ROOT
    roots.push_back(std::string(PROJECT_ROOT) + "/");
#endif
    roots.push_back("");
    roots.push_back("../");
    roots.push_back("../../");
    roots.push_back("../../../");
    for (const std::string& r : roots)
    {
        std::error_code ec;
        std::filesystem::path p = r + relative;
        if (std::filesystem::exists(p, ec))
            return p.generic_string();   
    }
    return relative;          
}


inline std::string findModelFile(const std::string& relative)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    std::string direct = findAsset(relative);
    if (fs::is_regular_file(direct, ec)) return direct;

    bool isFolder = fs::is_directory(direct, ec);
    fs::path folder = isFolder ? fs::path(direct)
                               : fs::path(findAsset(fs::path(relative).parent_path().generic_string()));
    if (folder.empty() || !fs::is_directory(folder, ec)) return direct;

    auto extensionOf = [](const fs::path& p) {
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        return ext;
    };
    const char* preferred[] = { ".gltf", ".glb", ".fbx", ".obj", ".dae", ".3ds" };   // order of preference
    for (const char* wanted : preferred)
    {
        if (isFolder)
        {
            fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
            for (; !ec && it != end; it.increment(ec))
                if (it->is_regular_file(ec) && extensionOf(it->path()) == wanted) return it->path().generic_string();
        }
        else
        {
            fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
            for (; !ec && it != end; it.increment(ec))
                if (it->is_regular_file(ec) && extensionOf(it->path()) == wanted) return it->path().generic_string();
        }
        ec.clear();
    }
    return direct;                            
}

struct Transform
{
    glm::vec3 position{ 0.0f };
    glm::vec3 rotationDeg{ 0.0f };   // x, y, z in degrees
    glm::vec3 scale{ 1.0f };

    glm::mat4 matrix() const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, glm::radians(rotationDeg.y), glm::vec3(0, 1, 0));
        m = glm::rotate(m, glm::radians(rotationDeg.x), glm::vec3(1, 0, 0));
        m = glm::rotate(m, glm::radians(rotationDeg.z), glm::vec3(0, 0, 1));
        return glm::scale(m, scale);
    }
};

// Nada HORROR OBJECT MOTION: objects that move slowly on their own while
//      obj.horror = HorrorInfo{ HorrorMotion::Sway, 0.6f, 2.0f, 0.0f };
//   Sway    : rocks back and forth like it is creaking   amount = degrees
//   Breathe : grows and shrinks slowly                   amount = fraction (0.05 = 5 %)
//   Drift   : slowly floats in a small circle            amount = metres
//   Twitch  : sudden short shakes                        amount = degrees
enum class HorrorMotion { None, Sway, Breathe, Drift, Twitch };

struct HorrorInfo
{
    HorrorMotion type = HorrorMotion::None;
    float speed  = 1.0f;    
    float amount = 1.0f;     
    float phase  = 0.0f;   
};


enum class AnimType { None, Rotate, Translate, Scale, ColorChange };

struct InteractionInfo
{
    bool  interactive = false;
    float range = 3.0f;      // max distance player -> object to allow the key press
    float viewAngleDeg = 45.0f;    // max angle between the camera's front and the object
    glm::vec3 cameraPos{ 0.0f };  // camera pose while interacting
    float cameraYaw = -90.0f;
    float cameraPitch = 0.0f;
    AnimType anim = AnimType::None;
    float duration = 4.0f;   // seconds until the object resets
    bool  active = false;      // running right now?
    float timer = 0.0f;
};

struct SceneObject
{
    std::string name;
    Model* model = nullptr;          // owned by the Scene
    bool usePlaceholder = false;     

    Transform base;    // starting pose: the pose to RESET to after an interaction
    Transform current;      
    glm::mat4 fitMatrix{ 1.0f };     

    glm::vec3 tint{ 1.0f };         
    float shininess = 32.0f;

    HorrorInfo horror; 
    glm::vec3 horrorPos{ 0.0f };
    glm::vec3 horrorRot{ 0.0f };
    glm::vec3 horrorScale{ 1.0f };

    InteractionInfo interaction;    

    glm::mat4 modelMatrix() const
    {
        Transform t = current;
        t.position += horrorPos;
        t.rotationDeg += horrorRot;
        t.scale *= horrorScale;
        return t.matrix() * fitMatrix;
    }
    glm::vec3 worldPosition() const { return current.position; }
};

struct SceneBounds                 
{
    float minX = -20.0f, maxX = 20.0f, minZ = -20.0f, maxZ = 20.0f;
};

struct Scene
{
    std::string name;

    std::vector<std::unique_ptr<Model>> models;   
    std::deque<SceneObject> objects;              
    std::unique_ptr<Mesh> ground;          
    float groundShininess = 8.0f;


    SceneBounds bounds;
    glm::vec3 playerStart{ 0.0f, 0.0f, 10.0f };
    float playerStartYaw = -90.0f;

    glm::vec3 sunDirection{ -0.3f, -1.0f, -0.25f };
    float sunBrightness = 1.0f;
    glm::vec3 fogColor{ 0.17f, 0.23f, 0.21f };    // forest mist also the background colour
    float fogDensity = 0.02f;     // 0 = no fog

    
    std::vector<glm::vec3> lampPositions;

    SceneObject& addObject(const std::string& objName, const std::string& modelRelPath,
                           const Transform& base, float fitSize, bool sitOnGround = true)
    {
        std::string file = findModelFile(modelRelPath);   
        models.push_back(std::make_unique<Model>(file));
        Model* m = models.back().get();

        objects.emplace_back();
        SceneObject& o = objects.back();
        o.name = objName;
        o.model = m;
        o.base = base;
        o.current = base;

        if (m->loaded)
        {
            std::cout << "[Model] " << objName << "  <-  " << file << "\n";
            glm::vec3 size = m->boundsMax - m->boundsMin;
            float maxExtent = glm::max(size.x, glm::max(size.y, size.z));
            float k = (fitSize > 0.0f && maxExtent > 1e-6f) ? fitSize / maxExtent : 1.0f;
            glm::vec3 c = 0.5f * (m->boundsMin + m->boundsMax);
            float yOffset = sitOnGround ? m->boundsMin.y : c.y;
            o.fitMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(k)) *
                          glm::translate(glm::mat4(1.0f), glm::vec3(-c.x, -yOffset, -c.z));
        }
        else
        {
            std::cout << "[WARNING] model for '" << objName << "' not found in: " << modelRelPath
                      << "\n          -> a bark-textured box is drawn instead. Unzip the Poly Haven download into that folder (see models/MODELS_AND_CREDITS.md)\n";
            o.usePlaceholder = true;
            float k = fitSize > 0.0f ? fitSize : 1.0f;
            o.fitMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(k)) *
                          glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.5f, 0.0f));
        }
        return o;
    }

    SceneObject* findObject(const std::string& objName)
    {
        for (auto& o : objects)
            if (o.name == objName) return &o;
        return nullptr;
    }
};

inline void setGround(Scene& scene, float halfSize, float uvRepeat, const std::string& textureRelPath)
{
    float h = halfSize, r = uvRepeat;
    std::vector<Vertex> v = {
        { glm::vec3(-h, 0, -h), glm::vec3(0, 1, 0), glm::vec2(0, 0) },
        { glm::vec3( h, 0, -h), glm::vec3(0, 1, 0), glm::vec2(r, 0) },
        { glm::vec3( h, 0,  h), glm::vec3(0, 1, 0), glm::vec2(r, r) },
        { glm::vec3(-h, 0,  h), glm::vec3(0, 1, 0), glm::vec2(0, r) },
    };
    std::vector<unsigned int> idx = { 0, 3, 2, 0, 2, 1 };

    Texture tex;
    tex.id = TextureFromFile(findAsset(textureRelPath).c_str(), "");
    tex.type = "texture_diffuse";
    tex.path = textureRelPath;
    scene.ground = std::make_unique<Mesh>(v, idx, std::vector<Texture>{ tex });
}

inline Mesh& placeholderMesh()
{
    static Mesh* mesh = nullptr;
    if (!mesh)
    {
        const glm::vec3 n[6] = { {0,0,1}, {0,0,-1}, {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0} };
        std::vector<Vertex> v;
        std::vector<unsigned int> idx;
        for (int f = 0; f < 6; f++)
        {
            glm::vec3 a = glm::abs(n[f].y) > 0.5f ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
            glm::vec3 t = glm::normalize(glm::cross(a, n[f]));
            glm::vec3 b = glm::cross(n[f], t);
            unsigned int base = (unsigned int)v.size();
            v.push_back({ 0.5f * (n[f] - t - b), n[f], glm::vec2(0, 0) });
            v.push_back({ 0.5f * (n[f] + t - b), n[f], glm::vec2(1, 0) });
            v.push_back({ 0.5f * (n[f] + t + b), n[f], glm::vec2(1, 1) });
            v.push_back({ 0.5f * (n[f] - t + b), n[f], glm::vec2(0, 1) });
            unsigned int q[6] = { 0, 1, 2, 0, 2, 3 };
            for (unsigned int i : q) idx.push_back(base + i);
        }
        Texture tex;
        tex.id = TextureFromFile(findAsset("textures/bark.png").c_str(), "");
        tex.type = "texture_diffuse";
        tex.path = "placeholder";
        mesh = new Mesh(v, idx, std::vector<Texture>{ tex });
    }
    return *mesh;
}


struct GameState
{
    int   sceneIndex = 0;  // 0 = Scene 1, 1 = Scene 2
    bool  horrorOn = false;  // toggled with Keys::HORROR_TOGGLE
    float horrorBlend = 0.0f;   // 0..1, eases in/out: use it so the effect fades instead of snapping
    float time = 0.0f;     // seconds since start
    float dt = 0.0f;   // seconds of the last frame (time-based movement!)
};
inline GameState game;       

#endif
