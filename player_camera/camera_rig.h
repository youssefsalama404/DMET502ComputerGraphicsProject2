// youssef cameras
// normal = first person (bb8 eyes) or third person (behind him)
// T F G = top front side views that show the whole scene, press again to go back
// V = switch first/third person, or go back to normal if ur in top front side
// u can still move bb8 in every view, and horror mode shakes the camera
#ifndef CAMERA_RIG_H
#define CAMERA_RIG_H

#include <glm/glm.hpp>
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

    // top front side are far away so less fog and see further or the fog hides everything
    float fogScale() const { return isOverview() ? 0.15f : 1.0f; }
    float farPlane() const { return isOverview() ? 400.0f : 150.0f; }

    // moves the lab camera to where the current view wants it, call every frame after the player moved
    void apply(Camera& cam, const Player& player, const Scene& scene, float aspect, float time, float horror)
    {
        // middle and half size of the scene area
        float cx = (scene.bounds.minX + scene.bounds.maxX) / 2.0f;
        float cz = (scene.bounds.minZ + scene.bounds.maxZ) / 2.0f;
        float halfX = (scene.bounds.maxX - scene.bounds.minX) / 2.0f;
        float halfZ = (scene.bounds.maxZ - scene.bounds.minZ) / 2.0f;
        float tanHalfFov = std::tan(glm::radians(cam.Zoom / 2.0f));  // used to work out how far to go so it all fits

        if (mode == ViewMode::FirstPerson)
        {
            cam.Position = player.eyePosition();
            cam.Yaw = player.yaw;
            cam.Pitch = player.pitch;
        }
        else if (mode == ViewMode::ThirdPerson)
        {
            // the direction he looks (with up down), camera goes backwards along it
            float y = glm::radians(player.yaw), p = glm::radians(player.pitch);
            glm::vec3 look(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p));
            glm::vec3 aboveHead = player.position + glm::vec3(0.0f, player.height + 0.35f, 0.0f);

            cam.Position = aboveHead - look * followDistance;
            cam.Position.y = glm::max(cam.Position.y, 0.3f);  // dont go under the ground
            cam.Yaw = player.yaw;
            cam.Pitch = player.pitch;
        }
        else if (mode == ViewMode::Top)
        {
            // straight down from high enough that the whole area fits on screen
            float h = glm::max(halfZ / tanHalfFov, halfX / (tanHalfFov * aspect)) * 1.1f;
            cam.Position = glm::vec3(cx, h, cz);
            cam.Yaw = -90.0f;
            cam.Pitch = -89.0f;  // 90 would break the lab camera
        }
        else  // front or side, from 30 degrees above
        {
            float r = std::sqrt(halfX * halfX + halfZ * halfZ);       // circle around the whole area
            float d = r / (tanHalfFov * glm::min(1.0f, aspect)) * 1.1f;  // far enough for that circle to fit
            float up = d * std::sin(glm::radians(30.0f));
            float back = d * std::cos(glm::radians(30.0f));

            if (mode == ViewMode::Front) { cam.Position = glm::vec3(cx, 1.0f + up, cz + back); cam.Yaw = -90.0f; }  // from +z lookin at -z
            else                         { cam.Position = glm::vec3(cx + back, 1.0f + up, cz); cam.Yaw = 180.0f; }  // from +x lookin at -x
            cam.Pitch = -30.0f;
        }

        // horror shake, horror goes 0 to 1 slowly so it fades in and out
        if (horror > 0.0f)
        {
            cam.Position += horror * 0.04f * glm::vec3(std::sin(time * 31.0f), std::sin(time * 27.0f), std::sin(time * 19.0f));
            cam.Yaw += horror * 1.2f * std::sin(time * 23.0f);
            cam.Pitch += horror * 0.9f * std::sin(time * 29.0f);
        }

        cam.ProcessMouseMovement(0.0f, 0.0f);  // trick to make the lab camera update its front vector from yaw pitch
    }

private:
    // same button again = back to normal
    void toggle(ViewMode view) { mode = (mode == view) ? normalMode : view; }
};

#endif
