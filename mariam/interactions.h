//mariam: interaction system+ point lights+ 8 interactive objects
//interaction logic: press E near an object and the camera flies to it the object animates then everything goes back to normal
//point lights: many lamps lighting the area around them each dimming the farther you get(handled by one array in the shader) horror flicker(lamps dim, black out, jitter, turn red and float) and L key to turn all lamps on/off
// 8 interactive objects (4 per scene) with diff animations (rotate/ move/ scale/ color)
//interaction + horror sounds
#ifndef INTERACTIONS_H
#define INTERACTIONS_H

#include <cmath>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "nada/scene_common.h"// Scene, SceneObject, InteractionInfo, AnimType, KeyLatch, game, Keys, findAsset
#include "Lab 4 code/shader.h" // shader (to upload the lamps)
#include "Lab 4 code/camera.h" // camera (the interaction moves it)
#include "nada/audio.h"




// the two keys that belong to this file
// E is the key the spec asks for amd L is an extra for lamps on/off (light changes on keypress)
namespace Keys{
    constexpr int INTERACT=GLFW_KEY_E;
    constexpr int LAMP_TOGGLE=GLFW_KEY_L;
}





//plays a sound only if its .wav file exists so a missing file does not spam errors
//files to add in the sounds/ folder:  interact.wav  horror.wav  lamp.wav (and the lamp is optional)

namespace Sfx{
    inline std::set<std::string>& loadedNames() { static std::set<std::string> s; return s; }
    inline void load(const std::string& name, const std::string& relativePath){
        std::string file=findAsset(relativePath);// searches the project folders
        std::error_code ec;
        if (!std::filesystem::exists(file, ec)){
            std::cout<<"[Sfx] missing "<<relativePath<<" (silent until you add it)\n";
            return;
        }
        Audio::loadSfx(name, file);
        loadedNames().insert(name);
    }
    inline void play(const std::string& name) { if (loadedNames().count(name)) Audio::play(name); }
}







//here is the extra animation settings, how should the object animate?
//rotate-> axis (what it spins around), amount (degrees per second)
//translate-> axis (direction it slides),  amount (how far in metres)
//scale-> amount (how much bigger, 0.5= 50% bigger)
//ColorChange-> color (the colour it fades to

struct AnimParams{
    glm::vec3 axis{ 0.0f, 1.0f, 0.0f };// (0,1,0) is up (1,0,0) is sideways along x
    float amount = 1.0f;// rotate: degrees/second, translate: metres,scale: +fraction (0.5 = +50 %)
    glm::vec3 color{ 1.0f, 0.2f, 0.2f };// ColorChange: colour the object fades to
};
//list that remembers each objects settings by its name
inline std::map<std::string, AnimParams>& animParamsOf() { static std::map<std::string, AnimParams> m; return m; }












//used to set up each objects camera pose
namespace InteractionUtil{
    // finds the center of an object in the world it takes the middle of the models bounding box and runs it through the objects model matrix
    // this is the point the player must look at and the point the camera frames
    inline glm::vec3 focusPoint(const SceneObject& o){
        glm::vec3 c(0.0f);// the placeholder cube is centred on the origin
        if (o.model && o.model->loaded && !o.usePlaceholder)
            c = 0.5f * (o.model->boundsMin + o.model->boundsMax);// center of the real model
        return glm::vec3(o.modelMatrix() * glm::vec4(c, 1.0f));
    }

    // biggest side of the object in world units (used to pick a camera distance that fills the view) 
    inline float extentOf(const SceneObject& o){
        float mesh= 1.0f;
        if (o.model && o.model->loaded && !o.usePlaceholder){
            glm::vec3 s= o.model->boundsMax - o.model->boundsMin;
            mesh = glm::max(s.x, glm::max(s.y, s.z));
        }
        float k  = glm::length(glm::vec3(o.fitMatrix[0]));// scale applied by addObject fitSize
        float sc = glm::max(o.base.scale.x, glm::max(o.base.scale.y, o.base.scale.z));
        return mesh * k * sc;
    }

    // given a camera position and a target it works out the yaw and pitch angles that make the camera look at the target
    //  atan2 gives the left/right angle and asin gives the up/down angle
    inline void yawPitchTowards(const glm::vec3& from, const glm::vec3& to, float& yaw, float& pitch){
        glm::vec3 d = glm::normalize(to - from);
        yaw   = glm::degrees(std::atan2(d.z, d.x));
        pitch = glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f)));
    }






    // fills the objects camera position and angle so the object occupies most of the view

    // it places the camera on a circle around the object the azimuth chooses the side (90 means from +z where the player starts), 
    // and the elevation chooses how high. if you don't give a distance it works one out from the objects size and the 45° field of view 
    // so the object fills the screen,finally it calls yawPitchTowards so the camera faces the object
    // This fills in the "camera position and angle" that the spec requires per object
    inline void frameObject(SceneObject& o, float azimuthDeg, float elevationDeg = 15.0f, float distance = -1.0f){
        glm::vec3 focus = focusPoint(o);
        if (distance<= 0.0f)
            distance=1.25f*0.5f*extentOf(o)/std::tan(glm::radians(22.5f))+0.3f;
        float az= glm::radians(azimuthDeg), el= glm::radians(elevationDeg);
        glm::vec3 pos= focus+distance*glm::vec3(std::cos(az)* std::cos(el), std::sin(el), std::sin(az)* std::cos(el));
        pos.y = glm::max(pos.y, 0.5f);// never underground
        o.interaction.cameraPos= pos;
        yawPitchTowards(pos, focus, o.interaction.cameraYaw, o.interaction.cameraPitch);
    }


    // sets the cameras position yaw and pitch and ProcessMouseMovement(0,0) is a trick that makes the camera recompute 
    // its front, right and up vectors from the new angles
    inline void setCameraPose(Camera& cam, const glm::vec3& pos, float yaw, float pitch){
        cam.Position= pos;
        cam.Yaw= yaw;
        cam.Pitch= pitch;
        cam.ProcessMouseMovement(0.0f, 0.0f);
    }
}



//the interaction system, this is like a state machine with four phases and we need it cause we need to remember where we are between frames
//idle: waiting, every frame it looks for an object that is in range and in view
//E pressed with a valid target means start, E pressed with no target means nothing happens
//MovingIn: camera glides from the players pose to objects predefined pose
//Playing: the object animates for interaction.duration seconds
//MovingOut: object is reset to its initial state, camera glides back to where the player was
//Idle: normal navigation again

// Everything uses dt so it behaves the same at any frame rate
// While busy() is true main.cpp must not process W/A/S/D/arrow keys 

class InteractionSystem{
public:
    enum class Phase { Idle, MovingIn, Playing, MovingOut };
    float cameraMoveTime = 0.9f;// seconds the camera takes to glide
    bool busy() const { return phase != Phase::Idle; }

    // Call once per frame after player has been moved
    // viewerPos / viewerDir = the players eyes and where he looks, so the distance and viewing angle
    // are measured from the PLAYER (not from the third person / top view camera that floats away from him)
    void update(GLFWwindow* window, KeyLatch& keys, Scene& scene, Camera& cam, float dt,
                const glm::vec3& viewerPos, const glm::vec3& viewerDir){
        bool ePressed = keys.pressed(window, Keys::INTERACT); // true only on the frame E goes down
        switch (phase){
        case Phase::Idle:{
            SceneObject* target= findTarget(scene, viewerPos, viewerDir);// distance+ viewing angle test
            printHint(target);
            if (ePressed && target) start(*target, cam);
            break;
        }
        case Phase::MovingIn:{
            t+=dt;
            float u= glm::clamp(t/cameraMoveTime, 0.0f, 1.0f);
            blendCamera(cam, savedPos, savedYaw, savedPitch, 
                active->interaction.cameraPos, active->interaction.cameraYaw, 
                active->interaction.cameraPitch, u);
            
            if (u >= 1.0f) {phase=Phase::Playing;t = 0.0f; }
            break;
        }
        case Phase::Playing:{
            t+=dt;
            InteractionUtil::setCameraPose(cam, active->interaction.cameraPos,
                 active->interaction.cameraYaw, active->interaction.cameraPitch);// holds the camera still while the object animates
            float u= glm::clamp(t/active->interaction.duration, 0.0f, 1.0f);
            animate(*active, u);
            if (u >= 1.0f){
                active->current = active->base;// reset position, rotation and size
                active->tint=savedTint;// reset color
                phase= Phase::MovingOut; t= 0.0f;
            }
            break;
        }
        case Phase::MovingOut:{
            t+=dt;
            float u= glm::clamp(t/cameraMoveTime, 0.0f, 1.0f);
            blendCamera(cam, active->interaction.cameraPos, active->interaction.cameraYaw, 
                active->interaction.cameraPitch,
                savedPos, savedYaw, savedPitch, u);
            if (u >=1.0f){
                InteractionUtil::setCameraPose(cam, savedPos, savedYaw, savedPitch);// where the player was
                active->interaction.active= false;
                active= nullptr;
                hinted= nullptr;// so the hint prints again if still in range
                phase= Phase::Idle;
            }
            break;
        }
        }
    }

    // where the camera glides back to after the interaction (used when E is pressed in top/front/side view,
    // then the camera comes back to normal navigation instead of the far away overview spot)
    void setReturnPose(const glm::vec3& pos, float yaw, float pitch){
        savedPos=pos; savedYaw=yaw; savedPitch=pitch;
    }

    // call when the scene is switched so nothing stays half animated
    void cancel(){
        if (active){
            active->current= active->base;
            active->tint= savedTint;
            active->interaction.active= false;
        }
        active= nullptr; phase= Phase::Idle; t= 0.0f; hinted= nullptr;
    }

private:
    Phase phase = Phase::Idle;
    SceneObject* active= nullptr;// object being interacted with
    SceneObject* hinted= nullptr;// last object we printed a hint for
    float t= 0.0f;// time inside the current phase
    glm::vec3 savedPos{0.0f};// players camera pose before the interaction
    float savedYaw= -90.0f, savedPitch= 0.0f;
    glm::vec3 savedTint{1.0f}; // objects color before the interaction

    // the nearest interactive object that passes both tests (its own range and its own view angle)
    SceneObject* findTarget(Scene& scene, const glm::vec3& viewerPos, const glm::vec3& viewerDir){
        SceneObject* best= nullptr;
        float bestDist= 1e9f;
        for (SceneObject& o:scene.objects){
            if (!o.interaction.interactive || o.interaction.anim==AnimType::None)continue;
            glm::vec3 toObj=InteractionUtil::focusPoint(o)-viewerPos;
            float dist = glm::length(toObj);
            if (dist>o.interaction.range||dist< 1e-4f) continue;// test 1: distance

            float cosA =glm::dot(glm::normalize(toObj), glm::normalize(viewerDir));
            float angle=glm::degrees(std::acos(glm::clamp(cosA, -1.0f, 1.0f)));// angle between where we look and the object
            if (angle > o.interaction.viewAngleDeg) continue;// test 2: viewing angle
            if (dist< bestDist) {bestDist=dist; best=&o;} // keep the nearest
        }
        return best;
    }

    //  hint: prints once when an object becomes available
    void printHint(SceneObject* target){
        if (target==hinted) return;
        hinted=target;
        if (target) std::cout<< "[Interact] press E:"<< target->name<< "\n";
    }

    // remember the players pose and object color then begin the camera glide
    void start(SceneObject& o, const Camera& cam){
        active=&o;
        savedPos=cam.Position; savedYaw=cam.Yaw; savedPitch=cam.Pitch;
        savedTint=o.tint;
        o.interaction.active= true;
        phase= Phase::MovingIn; t=0.0f;
        std::cout << "[Interact]"<< o.name<< "\n";
        Sfx::play("interact");// interaction sound
    }

    static float smooth(float u){return u*u*(3.0f-2.0f*u);} // ease in and out
    static float lerpAngle(float a, float b, float u){
        float d=std::fmod(b- a, 360.0f);
        if (d >180.0f) d -= 360.0f;
        if (d < -180.0f) d+=360.0f;
        return a+d*u;
    }


    static void blendCamera(Camera& cam, glm::vec3 p0, float y0, float pi0, glm::vec3 p1, float y1, float pi1, float u){
        float s=smooth(u);
        InteractionUtil::setCameraPose(cam, glm::mix(p0, p1, s), lerpAngle(y0, y1, s), pi0+(pi1-pi0)*s);
    }





    // four animation types, each one ends exactly at its start state
    void animate(SceneObject& o, float u){
        const float PI=3.14159265f;
        const AnimParams& P=animParamsOf()[o.name];
        switch (o.interaction.anim){
        case AnimType::Rotate:// continuous spin around p axis (amount x duration should be a multiple of 360)
            o.current.rotationDeg=o.base.rotationDeg+P.axis*(P.amount*u*o.interaction.duration);
            break;
        case AnimType::Translate:// slide out along p axis by p metres and back again
            o.current.position= o.base.position+P.axis*(P.amount*std::sin(PI * u));
            break;
        case AnimType::Scale:// pulse: grows by P.amount, shrinks, twice
            o.current.scale= o.base.scale*(1.0f+P.amount* 0.5f*(1.0f-std::cos(4.0f*PI*u)));
            break;
        case AnimType::ColorChange:// fade original colour -> P.color -> original, twice
            o.tint = glm::mix(savedTint, P.color, 0.5f * (1.0f - std::cos(4.0f * PI * u)));
            break;
        default: break;
        }
    }
};






inline const char* POINT_GLSL = R"(
#define MAX_POINT_LIGHTS 4
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir= normalize(light.position - fragPos); // fragment->lamp
    float diff= max(dot(normal, lightDir), 0.0); // diffuse
    vec3 reflectDir=reflect(-lightDir, normal);
    float spec= pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);// specular

    float distance=length(light.position-fragPos);
    float attenuation= 1.0/(light.constant+light.linear*distance+light.quadratic*(distance*distance));

    vec3 ambient= light.ambient*gDiffuse;
    vec3 diffuse= light.diffuse*diff*gDiffuse;
    vec3 specular= light.specular*spec*gSpecular;
    return (ambient+ diffuse+specular)*attenuation;// far away means darker
}
)";


inline const char* POINT_CALL_GLSL =
    "for (int i= 0; i< numPointLights; i++)\n"
    "result += CalcPointLight(pointLights[i], norm, FragPos, viewDir);\n";



// horror light flicker
// lamps are read from Scene::lampPositions 
//normal mode=soft flame flicker 
//horror mode= dims blacks out in bursts turns red 
// fades in and out 
// L key: all lamps on or off
class PointLights{
public:
    static constexpr int MAX=4;// shld match MAX_POINT_LIGHTS in shader
    bool on=true;

    // call at start and every time the scene changes copy lamp positions of that scene
    void applyScene(const Scene& scene){
        lamps.clear();
        for (size_t i=0; i< scene.lampPositions.size()&&(int)i< MAX; i++)
            lamps.push_back(Lamp{scene.lampPositions[i], baseColor(i), 1.0f, glm::vec3(0.0f), 1.0f });

        // bigger scene so longer reach 
        float width=scene.bounds.maxX-scene.bounds.minX;
        if (width >20.0f) {linear=0.09f; quadratic= 0.032f;} // forest
        else 
        {linear= 0.22f; quadratic= 0.20f;}// small room
    }





    // L key
    void handleInput(GLFWwindow* window, KeyLatch& keys){
        if (keys.pressed(window, Keys::LAMP_TOGGLE)){
            on= !on;
            std::cout << "[Lamps] " << (on ? "ON" : "OFF") << "\n";
            Sfx::play("lamp");
        }
    }




    // call every frame with game.time and game.horrorBlend
    void update(float time, float horror){
        for (size_t i = 0; i < lamps.size(); i++){
            Lamp& l = lamps[i];
            float ph = 1.7f * (float)i;// each lamp has its own phase

            // normal mode= gentle flame flicker (two sines at different speeds)
            float flicker= 1.0f+0.08f*std::sin(time*7.0f+ ph)+0.05f* std::sin(time* 13.3f+2.0f* ph);

            // horror mode= base dimming and random blackouts with fast jitter
            float cut= glm::smoothstep(0.55f, 0.90f, std::sin(time*2.3f+ 5.0f * ph)*std::sin(time*5.1f+ ph));
            float jitter=0.25f*std::sin(time * 41.0f + ph) * std::sin(time * 17.0f);
            float horrorFactor=glm::mix(1.0f, (0.45f + jitter) * (1.0f - 0.95f * cut), horror);

            l.intensity=on?flicker*horrorFactor:0.0f;
            l.color=glm::mix(baseColor(i), glm::vec3(1.0f, 0.15f, 0.08f), 0.7f * horror);   // turns blood red
            l.offset = horror * 0.25f * glm::vec3(std::sin(time * 1.3f + ph), 
                                                  0.3f * std::sin(time * 2.1f),
                                                  std::cos(time * 1.1f + ph));
        }
    }




    // sends the lamps to the shader 
    void upload(Shader& shader) const{
        shader.setInt("numPointLights", (int)lamps.size());
        for (size_t i = 0; i < lamps.size(); i++){
            const Lamp& l = lamps[i];
            std::string n = "pointLights[" + std::to_string(i) + "].";
            glm::vec3 c = l.color * glm::max(l.intensity, 0.0f) * l.strength;
            shader.setVec3 (n + "position",  l.pos + l.offset);
            shader.setVec3 (n + "ambient",   c * 0.05f);
            shader.setVec3 (n + "diffuse",   c * 0.9f);
            shader.setVec3 (n + "specular",  c * 0.8f);
            shader.setFloat(n + "constant",  1.0f);
            shader.setFloat(n + "linear",    linear);
            shader.setFloat(n + "quadratic", quadratic);
        }
    }

private:
    struct Lamp { glm::vec3 pos; glm::vec3 color; float strength; glm::vec3 offset; float intensity; };
    std::vector<Lamp> lamps;
    float linear = 0.09f, quadratic = 0.032f;

    static glm::vec3 baseColor(size_t i){      // lamp colours: oil-lamp orange, candle yellow, cold blue, warm orange
        static const glm::vec3 palette[MAX] = {
            glm::vec3(1.00f, 0.62f, 0.25f), glm::vec3(1.00f, 0.80f, 0.45f),
            glm::vec3(0.55f, 0.75f, 1.00f), glm::vec3(1.00f, 0.55f, 0.30f) };
        return palette[i % MAX];
    }
};



// the 8 interactive objects and the lamp positions 
// each object gets its own model and  model matrix (position/rotation/size) its own interaction
// range, its own viewing angle, its own camera pose, and its own animation type
// every scene uses all four animation types (Rotate, Translate, Scale, ColorChange)

// !!put each model in the folder written below (any .gltf/.glb/.fbx/.obj with textures)
// !!till a model is there a textured placeholder box is drawn so we can test everything now
// !!change the names/paths to what you actually download models must be different from nadas
// and youssefs (no repeated models)

// rotate objects= amount (degrees/second) x duration (seconds) should be a multiple of 360,
// otherwise the object ends mid-spin and snaps back when it resets with duration 5s
// 72 deg/s = one full turn, 144 deg/s = two full turns.

namespace Interactive{
    // adds one interactive object to a scene and fills all its interaction settings
    inline SceneObject& addInteractive(Scene& scene, const std::string& name, const std::string& modelPath,
        glm::vec3 pos, float rotY, float fitSize, // model matrix: translation, rotation, size
        AnimType anim, float duration, float range, float viewAngle, // animation + interaction range + viewing angle
        AnimParams params, float camAzimuth, float camElevation)// animation settings + where the camera looks from
{
        Transform t;
        t.position=pos;
        t.rotationDeg=glm::vec3(0.0f, rotY, 0.0f);
        SceneObject& o=scene.addObject(name, modelPath, t, fitSize);// loads the model, base=reset pose

        o.interaction.interactive= true;
        o.interaction.anim= anim;
        o.interaction.duration= duration;
        o.interaction.range= range;
        o.interaction.viewAngleDeg=viewAngle;
        animParamsOf()[name]= params;
        InteractionUtil::frameObject(o, camAzimuth, camElevation);// camera pose that fills the view
        return o;
    }

    // call once after scenes.load() for each scene (index 0 = forest, 1 = cabin).
    inline void addInteractiveObjects(Scene& s, int sceneIndex){
        if (sceneIndex == 0)
        {
            // scene 1: forest (bounds -20..20, player starts at z = 14) 
            // AnimParams = {axis, amount, colour}
            addInteractive(s, "lantern","models/scene1/interactive/lantern",glm::vec3( 5.3f, 0.0f, -9.8f), 0.0f, 1.2f, // youssef on the ground next to grogus chair
             AnimType::ColorChange, 5.0f, 4.0f, 35.0f, AnimParams{glm::vec3(0, 1, 0), 1.0f,  glm::vec3(0.2f, 1.0f, 0.3f)}, 90.0f, 15.0f);
            addInteractive(s, "stool", "models/scene1/interactive/stool", glm::vec3( 2.2f, 0.0f, -7.4f), 0.0f, 0.8f, // youssef in front of the hut next to the chair
             AnimType::Rotate,5.0f, 5.0f, 35.0f, AnimParams{glm::vec3(0, 1, 0), 72.0f, glm::vec3(1.0f)},90.0f, 10.0f);
           addInteractive(s, "chair","models/scene1/interactive/chair",glm::vec3( 3.8f, 0.0f, -8.6f), -25.0f, 1.2f, // youssef moved next to the hut, facing the clearing
             AnimType::Scale,5.0f, 5.0f, 35.0f, AnimParams{glm::vec3(0, 1, 0), 0.35f, glm::vec3(1.0f) }, 90.0f, 10.0f);
            addInteractive(s, "treasure_chest","models/scene1/interactive/treasure_chest", glm::vec3(-3.6f, 0.0f, -8.8f), 15.0f, 1.0f, // youssef moved next to the hut
             AnimType::Translate,   5.0f, 4.0f, 35.0f, AnimParams{glm::vec3(0, 1, 0), 0.8f,  glm::vec3(1.0f)},90.0f, 15.0f);

            // lamp positions for the point lights 
            s.lampPositions={glm::vec3(5.3f, 0.7f, -9.8f), /* youssef moved with the lantern */ glm::vec3(-3.0f, 1.5f, 10.0f), glm::vec3(8.0f, 1.5f, 0.0f)};
        }
        else{
            //scene 2: cabin (bounds -6..6, player starts at z = 4.5) -----
            // !!check these positions against youssef's cabin models so nothing overlaps
           SceneObject& bed = addInteractive(s, "bed","models/scene2/interactive/bed", glm::vec3(3.0f, 0.0f, -4.88f), 0.0f, 2.6f, // youssef headboard against the back wall, bigger
             AnimType::ColorChange, 5.0f, 3.0f, 40.0f, AnimParams{ glm::vec3(0, 1, 0), 1.0f,   glm::vec3(0.3f, 0.5f, 1.0f) }, 90.0f, 10.0f);
            SceneObject& rocking = addInteractive(s, "rocking_chair", "models/scene2/interactive/rocking_chair", glm::vec3(-5.0f, 0.0f, -5.0f), 45.0f, 1.6f, // youssef back left corner, turned to face the room
            AnimType::Rotate,5.0f, 3.0f, 40.0f, AnimParams{ glm::vec3(0, 1, 0), 144.0f, glm::vec3(1.0f) },90.0f, 20.0f);
           SceneObject& cabinet = addInteractive(s, "cabinet","models/scene2/interactive/cabinet",glm::vec3(-5.8f, 0.0f, -1.6f), 90.0f, 2.6f, // youssef back against the left wall facing the room, bigger
             AnimType::Translate, 5.0f, 3.5f, 40.0f, AnimParams{ glm::vec3(1, 0, 0), 0.7f,   glm::vec3(1.0f) },90.0f, 10.0f);
            SceneObject& bull = addInteractive(s, "bullhead","models/scene2/interactive/bullhead", glm::vec3(-1.2f, 2.3f, -5.94f), 0.0f, 1.0f, // youssef hung on the back wall
             AnimType::Scale, 5.0f, 4.0f, 50.0f, AnimParams{ glm::vec3(0, 1, 0), 0.8f,   glm::vec3(1.0f) },90.0f, 15.0f);

            // horror mode: the cabin furniture moves by itself too
            rocking.horror = HorrorInfo{ HorrorMotion::Sway, 1.6f, 8.0f, 0.0f };   // rocks on its own
            cabinet.horror = HorrorInfo{ HorrorMotion::Twitch, 0.5f, 3.0f, 1.5f };  // sudden shakes
            bull.horror    = HorrorInfo{ HorrorMotion::Twitch, 0.8f, 10.0f, 0.4f }; // head jerks
            bed.horror     = HorrorInfo{ HorrorMotion::Breathe, 0.7f, 0.03f, 2.0f }; // breathes

            s.lampPositions = { glm::vec3(4.6f, 1.45f, -5.8f), glm::vec3(-1.06f, 0.55f, 4.95f) };  // youssef first lamp on the bedside table, second = the fire inside the fireplace
        }
    }
}

#endif


