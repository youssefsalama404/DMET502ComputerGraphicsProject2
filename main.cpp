// Theme: haunted forest + cabin
//     Nada: loader, scenes, sun, sounds, horror toggle
//     Youssef: player, cameras, bounds, flashlight         
//     Mariam: interactions, point lights, horror flicker  
//
//  model.h mesh.h stb_image.h  (Lab 4 loader)  Nada
//   scene_common.h   Nada but used by all scene_manager.h scene1_forest.h sun_light.h audio.h world_shader.h   Nada
//   scene2_cabin.h  Youssef      camera.h / shader.h (from the labs)
#include "Lab 4 code/shader.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>

#include "Lab 4 code/shader.h"
#include "Lab 4 code/camera.h"
#include "nada/scene_common.h"     
#include "nada/world_shader.h"     
#include "nada/scene_manager.h"    

#include "Lab 4 code/model.h"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

void framebuffer_size_callback(GLFWwindow*, int width, int height) { glViewport(0, 0, width, height); }

Camera camera(glm::vec3(0.0f, 1.6f, 14.0f));
void placeholderPlayer(GLFWwindow* window, const Scene& scene, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, dt);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, dt);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, dt);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, dt);
    float turn = 90.0f * dt / camera.MouseSensitivity;      // 90 degrees per second
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  camera.ProcessMouseMovement(-turn, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camera.ProcessMouseMovement(turn, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    camera.ProcessMouseMovement(0.0f, turn);
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  camera.ProcessMouseMovement(0.0f, -turn);
    camera.Position.y = 1.6f;                                // walk on the ground
    camera.Position.x = glm::clamp(camera.Position.x, scene.bounds.minX, scene.bounds.maxX);   // boundaries
    camera.Position.z = glm::clamp(camera.Position.z, scene.bounds.minZ, scene.bounds.maxZ);
}

int main()
{
    // ---------------- window + OpenGL ----------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Haunted Forest Cabin", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    glEnable(GL_DEPTH_TEST);

    // Nada shader, scenes, sun, sound 
    std::string fragmentSource = buildWorldFragmentShader();
    Shader worldShader(WORLD_VERTEX_SHADER, fragmentSource.c_str());

    SceneManager scenes;
    scenes.load();       

    SunLight sun;
    sun.applyScene(scenes.active());

    KeyLatch keys;

    Audio::init();
    Audio::loadSfx("scene_switch", findAsset("sounds/scene_switch.wav"));
    Audio::playMusic(findAsset("sounds/forest_ambience.wav"));
    

    scenes.onSceneChanged.push_back([&](Scene& s) {
        sun.applyScene(s);                                           
        camera.Position = glm::vec3(s.playerStart.x, 1.6f, s.playerStart.z);  
        camera.Yaw = s.playerStartYaw; camera.Pitch = 0.0f;
        camera.ProcessMouseMovement(0.0f, 0.0f);              

    });
    {   
        Scene& s = scenes.active();
        camera.Position = glm::vec3(s.playerStart.x, 1.6f, s.playerStart.z);
    }

    std::cout << "\n=== Haunted Forest Cabin ===\n"
              << "  1 / 2        switch scene              H   horror effect on/off\n"
              << "  U            sun colour animated/fixed  I   next sun colour\n"
              << "  [ / ]        sun darker / brighter      M   music on/off\n"
              << "  W A S D      move (placeholder)         arrows  turn (placeholder)\n"
              << "  Esc          quit\n\n";

    
    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window))
    {
        
        float now = static_cast<float>(glfwGetTime());
        game.dt = glm::min(now - lastFrame, 0.1f);
        lastFrame = now;
        game.time = now;

        if (glfwGetKey(window, Keys::QUIT) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

        scenes.handleInput(window, keys);                 // naad keys 1 / 2
        sun.handleInput(window, keys);                          
        if (keys.pressed(window, Keys::MUSIC_TOGGLE)) Audio::toggleMusic();   // Nada
        if (keys.pressed(window, Keys::HORROR_TOGGLE))            // Nada
        {
            game.horrorOn = !game.horrorOn;
            std::cout << "[Horror] " << (game.horrorOn ? "ON" : "OFF") << "\n";
            
        }

        Scene& scene = scenes.active();
        placeholderPlayer(window, scene, game.dt);               
        // Mariam interactions update here (E key, animations, camera move/reset)
        // youssef camera shake while game.horrorBlend > 0
        // mariam horror light flicker while game.horrorBlend > 0
        scenes.update(game.dt);              // Nada horror object motion
        sun.update(game.time);          // nada automatic sun colour
        Audio::update(game.dt);               // Nada loop the music

        glClearColor(scene.fogColor.r, scene.fogColor.g, scene.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int fbw, fbh;
        glfwGetFramebufferSize(window, &fbw, &fbh);
        float aspect = (fbh > 0) ? (float)fbw / (float)fbh : 1.0f;

        worldShader.use();
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 150.0f);   
        glm::mat4 view = camera.GetViewMatrix();                                                      
        worldShader.setMat4("projection", projection);
        worldShader.setMat4("view", view);
        worldShader.setVec3("viewPos", camera.Position);
        worldShader.setVec3("fogColor", scene.fogColor);
        worldShader.setFloat("fogDensity", scene.fogDensity);

        sun.upload(worldShader);              // nada directional light uniforms
        // Mariam upload the point lights here
        // Youssef upload the flashlight here

        scenes.draw(worldShader);       // Nada ground + all objects

        // youssef draw the player model here

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    Audio::shutdown();
    glfwTerminate();
    return 0;
}
