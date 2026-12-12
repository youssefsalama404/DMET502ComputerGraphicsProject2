// youssef cameras
// normal = first person (bb8 eyes) or third person (behind him)
// T F G = top front side views, straight on (orthographic) and showing the whole scene, press again to go back
// V = switch first/third person, or go back to normal if ur in top front side
// u can still move bb8 in every view, and horror mode shakes the camera
// the camera cant leave the scene or go inside models, same rules as bb8
#ifndef CAMERA_RIG_H
#define CAMERA_RIG_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#include "nada/scene_common.h"
#include "Lab 4 code/camera.h"
#include "player_camera/player.h"

namespace Keys
{
    constexpr int VIEW_TOP = GLFW_KEY_T;
    constexpr int VIEW_FRONT = GLFW_KEY_F;
    constexpr int VIEW_SIDE = GLFW_KEY_G;
    constexpr int VIEW_PERSPECTIVE = GLFW_KEY_V;
}

enum class ViewMode { FirstPerson, ThirdPerson, Top, Front, Side };

class CameraRig
{
public:
    ViewMode mode = ViewMode::ThirdPerson;        // what the camera is doing now
    ViewMode normalMode = ViewMode::ThirdPerson;  // first or third person, we go back to this one

    float followDistance = 4.0f;  // third person how far behind him
    bool followCamera = false;    // true while an interaction moves the camera: use the lab camera even in top/front/side

    void handleInput(GLFWwindow* window, KeyLatch& keys)
    {
        if (keys.pressed(window, Keys::VIEW_TOP)) toggle(ViewMode::Top);
        if (keys.pressed(window, Keys::VIEW_FRONT)) toggle(ViewMode::Front);
        if (keys.pressed(window, Keys::VIEW_SIDE)) toggle(ViewMode::Side);

        if (keys.pressed(window, Keys::VIEW_PERSPECTIVE))
        {
            if (isOverview()) mode = normalMode;  // back to normal
            else
            {
                // swap first <-> third
                normalMode = (normalMode == ViewMode::FirstPerson) ? ViewMode::ThirdPerson : ViewMode::FirstPerson;
                mode = normalMode;
            }
        }
    }

    bool isOverview() const { return mode == ViewMode::Top || mode == ViewMode::Front || mode == ViewMode::Side; }
    bool playerVisible() const { return mode != ViewMode::FirstPerson; }  // in first person hes the camera so dont draw him

    // no fog in top front side, the camera is far away and the fog would hide everything
    float fogScale() const { return isOverview() ? 0.0f : 1.0f; }

    // moves the lab camera to where the current view wants it, call every frame after the player moved
    void apply(Camera& cam, const Player& player, const Scene& scene, float aspect, float time, float horror)
    {
        float dt = (lastTime < 0.0f) ? 0.0f : time - lastTime;  // time since last frame
        lastTime = time;

        // middle and half size of the scene area
        float cx = (scene.bounds.minX + scene.bounds.maxX) / 2.0f;
        float cz = (scene.bounds.minZ + scene.bounds.maxZ) / 2.0f;
        float halfX = (scene.bounds.maxX - scene.bounds.minX) / 2.0f;
        float halfZ = (scene.bounds.maxZ - scene.bounds.minZ) / 2.0f;

        if (mode == ViewMode::FirstPerson)
        {
            cam.Position = player.eyePosition();
            // keep the eye inside the scene (the eye is a bit in front of him so it could poke thru a wall)
            cam.Position.x = glm::clamp(cam.Position.x, scene.bounds.minX + 0.1f, scene.bounds.maxX - 0.1f);
            cam.Position.z = glm::clamp(cam.Position.z, scene.bounds.minZ + 0.1f, scene.bounds.maxZ - 0.1f);
            cam.Yaw = player.yaw;
            cam.Pitch = player.pitch;
        }
        else if (mode == ViewMode::ThirdPerson)
        {
            // the direction he looks (with up down), camera wants to be behind him along it
            float y = glm::radians(player.yaw), p = glm::radians(player.pitch);
            glm::vec3 look(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p));
            glm::vec3 aboveHead = player.position + glm::vec3(0.0f, player.height + 0.35f, 0.0f);
            glm::vec3 wanted = aboveHead - look * followDistance;
            wanted.y = glm::max(wanted.y, 0.3f);  // dont go under the ground

            // if that spot is outside the scene or inside a model, slide the camera closer to him until its free
            float t = 1.0f;  // 1 = all the way back, 0 = right above his head
            while (t > 0.0f && !Player::spotIsFree(scene, aboveHead + (wanted - aboveHead) * t, 0.3f)) t -= 0.05f;
            t = glm::max(t, 0.0f);

            // comes closer straight away (so it never goes thru stuff) but goes back out slowly (so it doesnt jump)
            if (t < pull) pull = t;
            else pull = glm::min(t, pull + dt * 1.5f);

            cam.Position = aboveHead + (wanted - aboveHead) * pull;
            // when a wall pushed the camera close to him (small room), lift it up and look down a bit
            // so the upper part of bb8 always stays in the picture
            float lift = 1.0f - pull;
            cam.Position.y += lift * 0.6f;
            cam.Yaw = player.yaw;
            cam.Pitch = glm::max(player.pitch - lift * 18.0f, -80.0f);
        }
        else
        {
            // top front side: straight on and flat (orthographic) so nothing is angled or smaller further away
            // the area shown = the whole scene + 2 units around it, keeping the screen shape
            float wide, high;
            if (mode == ViewMode::Top)
            {
                wide = glm::max(halfX + 2.0f, (halfZ + 2.0f) * aspect);
                high = wide / aspect;
                eye = glm::vec3(cx, 60.0f, cz);                       // high up in the middle
                dir = glm::vec3(0.0f, -1.0f, 0.0f);                   // looking straight down
                up = glm::vec3(0.0f, 0.0f, -1.0f);                    // top of the screen = the back of the scene
                cutNear = 1.0f;                                       // nothing to cut, theres no ceiling
                cutFar = 70.0f;
            }
            else
            {
                bool front = (mode == ViewMode::Front);
                wide = (front ? halfX : halfZ) + 2.0f;
                high = wide / aspect;
                float y = high - 1.0f;                                // ground 1 unit above the bottom of the screen
                float edge = front ? scene.bounds.maxZ : scene.bounds.maxX;
                eye = front ? glm::vec3(cx, y, edge + 50.0f)          // in front, looking towards -z
                            : glm::vec3(edge + 50.0f, y, cz);         // on the right side, looking towards -x
                dir = front ? glm::vec3(0.0f, 0.0f, -1.0f) : glm::vec3(-1.0f, 0.0f, 0.0f);
                up = glm::vec3(0.0f, 1.0f, 0.0f);
                // the near cut starts exactly at the edge of the scene, so the trees / wall between the
                // camera and the scene get cut away and u can see inside (like a cutaway drawing)
                cutNear = 50.0f;
                cutFar = 50.0f + 2.0f * (front ? halfZ : halfX) + 30.0f;
            }
            orthoW = wide;
            orthoH = high;
            cam.Position = eye;  // so the lighting knows where the camera is
        }

        // horror shake, horror goes 0 to 1 slowly so it fades in and out
        if (horror > 0.0f)
        {
            glm::vec3 shake = horror * 0.04f * glm::vec3(std::sin(time * 31.0f), std::sin(time * 27.0f), std::sin(time * 19.0f));
            cam.Position += shake;
            eye += shake;
            cam.Yaw += horror * 1.2f * std::sin(time * 23.0f);
            cam.Pitch += horror * 0.9f * std::sin(time * 29.0f);
        }

        cam.ProcessMouseMovement(0.0f, 0.0f);  // trick to make the lab camera update its front vector from yaw pitch
    }

    // the view and projection to give the shader, use these instead of the lab cameras own ones
    glm::mat4 view(const Camera& cam) const
    {
        if (isOverview() && !followCamera) return glm::lookAt(eye, eye + dir, up);
        return cam.GetViewMatrix();
    }
    glm::mat4 projection(const Camera& cam, float aspect) const
    {
        if (isOverview() && !followCamera) return glm::ortho(-orthoW, orthoW, -orthoH, orthoH, cutNear, cutFar);
        return glm::perspective(glm::radians(cam.Zoom), aspect, 0.1f, 150.0f);
    }

private:
    float lastTime = -1.0f;
    float pull = 1.0f;  // third person, how far back the camera is right now (0..1)

    // top front side camera
    glm::vec3 eye{ 0.0f }, dir{ 0.0f, 0.0f, -1.0f }, up{ 0.0f, 1.0f, 0.0f };
    float orthoW = 10.0f, orthoH = 10.0f, cutNear = 1.0f, cutFar = 100.0f;

    // same button again = back to normal
    void toggle(ViewMode view) { mode = (mode == view) ? normalMode : view; }
};

#endif
