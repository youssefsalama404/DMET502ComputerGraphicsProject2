// youssef player = bb8
// the ball rolls when he moves and the head stays on top lookin where we look
#ifndef PLAYER_H
#define PLAYER_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "nada/scene_common.h"

class Player
{
public:
    glm::vec3 position{ 0.0f };  // where he is on the ground
    float yaw = -90.0f;          // where hes facing left right (-90 means lookin at -z same as the lab camera)
    float pitch = 0.0f;          // looking up down only the camera uses it

    float height = 1.0f;         // how tall bb8 is in the world
    float moveSpeed = 3.0f;      // units per second
    float turnSpeed = 100.0f;    // degrees per second for left right arrows
    float pitchSpeed = 60.0f;    // degrees per second for up down arrows
    bool moving = false;         // true while hes rolling, the sounds use it

    // loads the model and splits it into body and head
    void load(const std::string& path)
    {
        model = std::make_unique<Model>(findAsset(path));
        if (!model->loaded) { std::cout << "[WARNING] cant find the player model " << path << "\n"; return; }
        splitParts();
    }

    // put him at the start point of the scene
    void reset(const Scene& scene)
    {
        position = glm::vec3(scene.playerStart.x, 0.0f, scene.playerStart.z);
        yaw = scene.playerStartYaw;
        pitch = 0.0f;
        lean = 0.0f;
        sideLean = 0.0f;
    }

    // wasd moves arrows turn everything times dt so its the same speed on any pc
    void update(GLFWwindow* window, const Scene& scene, float dt, bool canMove)
    {
        glm::vec3 moved(0.0f);  // how much he actualy moved this frame

        if (canMove)
        {
            // turning
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  yaw -= turnSpeed * dt;
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) yaw += turnSpeed * dt;
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    pitch += pitchSpeed * dt;
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  pitch -= pitchSpeed * dt;
            pitch = glm::clamp(pitch, -60.0f, 45.0f);  // dont let the camera flip

            // which way to go
            glm::vec3 dir(0.0f);
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) dir += forward();
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) dir -= forward();
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) dir += right();
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) dir -= right();

            if (glm::length(dir) > 0.0f)
            {
                glm::vec3 old = position;
                position += glm::normalize(dir) * moveSpeed * dt;  // normalize so diagonal isnt faster

                pushOutOfObjects(scene);  // dont roll thru the models

                // boundries, minus the radius so the ball doesnt go half thru the edge
                float r = radius();
                position.x = glm::clamp(position.x, scene.bounds.minX + r, scene.bounds.maxX - r);
                position.z = glm::clamp(position.z, scene.bounds.minZ + r, scene.bounds.maxZ - r);

                moved = position - old;  // 0 if hes pushing into a wall so he wont roll there
            }
        }

        // rolling the ball, it spins around the axis sideways to where it moves
        // angle = distance / radius thats what makes it roll and not slide
        float dist = glm::length(moved);
        moving = dist > 0.00001f;
        if (moving)
        {
            glm::vec3 axis = glm::normalize(glm::cross(glm::vec3(0, 1, 0), moved / dist));
            roll = glm::normalize(glm::angleAxis(dist / radius(), axis) * roll);
        }

        // head leans forward or sideways depending on speed then goes back slowly when he stops
        float forwardSpeed = 0.0f, sideSpeed = 0.0f;
        if (dt > 0.0f)
        {
            forwardSpeed = glm::dot(moved / dt, forward()) / moveSpeed;  // 1 = full speed forward
            sideSpeed = glm::dot(moved / dt, right()) / moveSpeed;
        }
        float smooth = glm::min(1.0f, dt * 6.0f);  // how fast the lean catches up
        lean += (forwardSpeed * 14.0f - lean) * smooth;     // max 14 degrees forward
        sideLean += (sideSpeed * 10.0f - sideLean) * smooth; // max 10 degrees to the side
    }

    void draw(Shader& shader) const
    {
        if (!model || !model->loaded) return;

        // moves the model so the ball center is at 0 and makes it the right size
        glm::mat4 fit = glm::scale(glm::mat4(1.0f), glm::vec3(scale)) * glm::translate(glm::mat4(1.0f), -ballCenter) * upright;
        // puts the ball center where the player is
        glm::mat4 place = glm::translate(glm::mat4(1.0f), position + glm::vec3(0.0f, scale * ballCenter.y, 0.0f));

        // body = place + rolling
        glm::mat4 body = place * glm::mat4_cast(roll) * fit;

        // head = place + turn to where we look + lean
        glm::mat4 head = place;
        head = glm::rotate(head, glm::radians(90.0f - yaw), glm::vec3(0, 1, 0));
        head = glm::rotate(head, glm::radians(lean), glm::vec3(1, 0, 0));
        head = glm::rotate(head, glm::radians(sideLean), glm::vec3(0, 0, 1));
        head = head * fit;

        shader.setVec3("objectTint", 1.0f, 1.0f, 1.0f);  // no color change on him
        shader.setFloat("material.shininess", 64.0f);    // hes kinda shiny

        shader.setMat4("model", body);
        for (int i : bodyParts) model->meshes[i].Draw(shader);

        shader.setMat4("model", head);
        for (int i : headParts) model->meshes[i].Draw(shader);
    }

    // forward and right on the ground (no up down)
    glm::vec3 forward() const { return glm::vec3(std::cos(glm::radians(yaw)), 0.0f, std::sin(glm::radians(yaw))); }
    glm::vec3 right() const { return glm::normalize(glm::cross(forward(), glm::vec3(0, 1, 0))); }

    // where his eyes are for first person
    glm::vec3 eyePosition() const { return position + glm::vec3(0.0f, scale * eyeHeight, 0.0f) + forward() * 0.15f; }

    // ball radius in the world
    float radius() const { return scale * ballRadius; }

private:
    std::unique_ptr<Model> model;
    std::vector<int> bodyParts, headParts;  // which meshes of the model are body and which are head

    glm::mat4 upright{ 1.0f };    // the file has him lying z up and a bit tilted this stands him up
    glm::vec3 ballCenter{ 0.0f }; // center of the ball in model units
    float ballRadius = 1.0f;
    float eyeHeight = 1.0f;
    float scale = 1.0f;           // model units to world units

    glm::quat roll{ 1.0f, 0.0f, 0.0f, 0.0f };  // how much the ball rolled so far
    float lean = 0.0f, sideLean = 0.0f;

    // the bottom part of a model (lowest 15% of its height) = what bb8 can actually bump into
    // for a tree thats the trunk not the leaves. worked out once per model then remembered
    static void footprint(const Model* m, glm::vec3& lo, glm::vec3& hi)
    {
        static std::map<const Model*, std::pair<glm::vec3, glm::vec3>> saved;
        auto it = saved.find(m);
        if (it == saved.end())
        {
            float cut = m->boundsMin.y + 0.15f * (m->boundsMax.y - m->boundsMin.y);
            glm::vec3 a(1e9f), b(-1e9f);
            for (const Mesh& mesh : m->meshes)
                for (const Vertex& v : mesh.vertices)
                    if (v.Position.y <= cut) { a = glm::min(a, v.Position); b = glm::max(b, v.Position); }
            if (a.x > b.x) { a = m->boundsMin; b = m->boundsMax; }  // nothing down there, use the whole thing
            it = saved.emplace(m, std::make_pair(a, b)).first;
        }
        lo = it->second.first;
        hi = it->second.second;
    }

public:
    // the box a model takes up on the ground (its bottom part, turned and scaled the same as the model)
    // works in the models own space so a long bed or a wide wardrobe gets a long box not a round circle
    // false for walls, theyre flat and the scene boundry already stops things there
    static bool objectBox(const SceneObject& o, glm::mat4& m, glm::vec3& lo, glm::vec3& hi, float& top)
    {
        if (o.name.rfind("wall_", 0) == 0) return false;

        bool real = o.model && o.model->loaded;
        lo = glm::vec3(-0.5f);  // placeholder box if the model isnt downloaded yet
        hi = glm::vec3(0.5f);
        if (real) footprint(o.model, lo, hi);
        m = o.modelMatrix();

        // top of the whole model in the world (the camera can go over low things)
        float fullTop = real ? o.model->boundsMax.y : 0.5f;
        top = -1e9f;
        for (int c = 0; c < 4; c++)
        {
            glm::vec3 corner((c & 1) ? hi.x : lo.x, fullTop, (c & 2) ? hi.z : lo.z);
            top = glm::max(top, (m * glm::vec4(corner, 1.0f)).y);
        }
        return true;
    }

    // if point p (on the ground) is inside the models box grown by margin, returns true and
    // gives back the closest spot just outside it
    static bool insideBox(const glm::mat4& m, glm::vec3 lo, glm::vec3 hi, glm::vec3 p, float margin, glm::vec3& outside)
    {
        glm::vec3 local = glm::vec3(glm::inverse(m) * glm::vec4(p, 1.0f));  // the point in the models own space
        float s = glm::length(glm::vec3(m[0]));                              // how much the model is scaled
        float g = margin / s;                                                // margin in the models own size

        float left = local.x - (lo.x - g), right = (hi.x + g) - local.x;    // how deep inside from each side
        float back = local.z - (lo.z - g), front = (hi.z + g) - local.z;
        if (left <= 0 || right <= 0 || back <= 0 || front <= 0) return false;  // not inside

        // push out thru the closest side
        float least = glm::min(glm::min(left, right), glm::min(back, front));
        if (least == left) local.x = lo.x - g;
        else if (least == right) local.x = hi.x + g;
        else if (least == back) local.z = lo.z - g;
        else local.z = hi.z + g;

        outside = glm::vec3(m * glm::vec4(local, 1.0f));
        return true;
    }

    // true if a point (the camera) is inside the scene and not inside a model, margin = how much space around it
    static bool spotIsFree(const Scene& scene, glm::vec3 p, float margin)
    {
        if (p.x < scene.bounds.minX + margin || p.x > scene.bounds.maxX - margin) return false;
        if (p.z < scene.bounds.minZ + margin || p.z > scene.bounds.maxZ - margin) return false;

        for (const SceneObject& o : scene.objects)
        {
            glm::mat4 m; glm::vec3 lo, hi, unused; float top;
            if (!objectBox(o, m, lo, hi, top)) continue;
            if (p.y < top + margin && insideBox(m, lo, hi, p, margin, unused)) return false;
        }
        return true;
    }

private:
    // collision with the scene models: if bb8 ends up inside a models box he gets pushed
    // back out of its closest side (so he slides along it)
    void pushOutOfObjects(const Scene& scene)
    {
        for (const SceneObject& o : scene.objects)
        {
            glm::mat4 m; glm::vec3 lo, hi, outside; float top;
            if (!objectBox(o, m, lo, hi, top)) continue;
            if (insideBox(m, lo, hi, position, radius(), outside))
            {
                position.x = outside.x;
                position.z = outside.z;
            }
        }
    }

    void splitParts()
    {
        // these 3 are the models own axes from inside the glb file
        // x stays x, its z is up, and its -y is the front (where the eyes are)
        glm::vec3 x = glm::normalize(glm::vec3(2.8005f, 0.5629f, 0.0602f));
        glm::vec3 y = glm::normalize(glm::vec3(0.0772f, -0.0787f, -2.8550f));
        glm::vec3 z = glm::normalize(glm::vec3(-0.5608f, 2.8000f, -0.0924f));
        upright = glm::mat4(glm::transpose(glm::mat3(x, z, -y)));

        glm::vec3 ballMin(1e9f), ballMax(-1e9f), headMin(1e9f), headMax(-1e9f);

        for (int i = 0; i < (int)model->meshes.size(); i++)
        {
            // box around this mesh after standing it up
            glm::vec3 mn(1e9f), mx(-1e9f);
            for (const Vertex& v : model->meshes[i].vertices)
            {
                glm::vec3 p = glm::vec3(upright * glm::vec4(v.Position, 1.0f));
                mn = glm::min(mn, p);
                mx = glm::max(mx, p);
            }
            glm::vec3 size = mx - mn;

            // the sketchfab file also has a floor a shadow and a big smoke thing, skip them
            if (size.y < 0.01f) continue;                    // flat = floor or shadow
            if (glm::max(size.x, size.z) > 5.0f) continue;   // way too wide = smoke

            if (mn.y < 0.1f)  // touches the ground = the ball
            {
                bodyParts.push_back(i);
                ballMin = glm::min(ballMin, mn);
                ballMax = glm::max(ballMax, mx);
            }
            else              // everything above = the head
            {
                headParts.push_back(i);
                headMin = glm::min(headMin, mn);
                headMax = glm::max(headMax, mx);
            }
        }

        ballCenter = 0.5f * (ballMin + ballMax);
        ballRadius = 0.5f * (ballMax.y - ballMin.y);
        eyeHeight = 0.5f * (headMin.y + headMax.y);  // middle of the head
        scale = height / headMax.y;                  // top of the head = height
    }
};

#endif
