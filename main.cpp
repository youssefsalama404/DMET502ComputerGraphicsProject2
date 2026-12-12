// Theme: haunted forest + cabin
//     Nada: loader, scenes, sun, sounds, horror toggle
//     Youssef: player, cameras, bounds, flashlight         
//     Mariam: interactions, point lights, horror flicker  
//
//  model.h mesh.h stb_image.h  (Lab 4 loader)  Nada
//   scene_common.h   Nada but used by all scene_manager.h scene1_forest.h sun_light.h audio.h world_shader.h   Nada
//   scene2_cabin.h  Youssef      camera.h / shader.h (from the labs)
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <iostream>

#include "Lab 4 code/shader.h"
#include "Lab 4 code/camera.h"
#include "nada/scene_common.h"     
#include "nada/world_shader.h"     
#include "nada/scene_manager.h"    
#include "player_camera/player.h"
#include "player_camera/camera_rig.h"
#include "player_camera/view_buttons.h"
#include "player_camera/player_sounds.h"
#include "mariam/interactions.h"
#include "scenery/youssef_models.h"

#include "Lab 4 code/model.h"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

void framebuffer_size_callback(GLFWwindow*, int width, int height) { glViewport(0, 0, width, height); }

Camera camera(glm::vec3(0.0f, 1.6f, 14.0f));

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
    Interactive::addInteractiveObjects(scenes.scenes[0], 0);
    Interactive::addInteractiveObjects(scenes.scenes[1], 1);
    YoussefModels::add(scenes.scenes[0], 0);  // youssef hut + my other scenery models
    YoussefModels::add(scenes.scenes[1], 1);     

    SunLight sun;
    sun.applyScene(scenes.active());

    KeyLatch keys;
    InteractionSystem interactions;
    PointLights lamps;
    lamps.applyScene(scenes.active());

    Audio::init();
    Audio::loadSfx("scene_switch", findAsset("sounds/scene_switch.wav"));
    Sfx::load("interact", "sounds/interact.wav");
    Sfx::load("horror",   "sounds/horror.wav");
    Sfx::load("lamp",     "sounds/lamp.wav");
    Audio::playMusic(findAsset("sounds/forest_ambience.wav"), 100);   // volume 0 to 1000, i (youssef lol) lowered it from 450 so bb8 can be heard
    

    // youssef bb8 + cameras + the buttons on screen
    Player player;
    player.load("models/player/bb-8_droid_star_wars_the_force_awakens.glb");
    player.reset(scenes.active());  // put him at the start of the first scene
    Flashlight flashlight;          // spot light from his eye, K on off
    PlayerSounds bb8Sounds;
    bb8Sounds.load();               // turn on / roll / turn off sounds
    CameraRig rig;
    ViewButtons buttons;
    buttons.init();

    scenes.onSceneChanged.push_back([&](Scene& s) {
        interactions.cancel();
        lamps.applyScene(s);
        sun.applyScene(s);                                           
        player.reset(s);                  // youssef bb8 goes to the start of the new scene
    });

    std::cout << "\n=== Haunted Forest Cabin ===\n"
              << "  1 / 2        switch scene              H   horror effect on/off\n"
              << "  U            sun colour animated/fixed  I   next sun colour\n"
              << "  [ / ]        sun darker / brighter      M   music on/off\n"
              << "  W A S D      move BB-8                  arrows  turn / look up-down\n"
              << "  T F G        top / front / side view    V   1st <-> 3rd person\n"
              << "  K            bb8 flashlight on/off      L   lamps on/off\n"
              << "  E            interact with the object in front of bb8 (when close + looking at it)\n"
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
            if (game.horrorOn) Sfx::play("horror");
            
        }

        Scene& scene = scenes.active();

        int fbw, fbh;
        glfwGetFramebufferSize(window, &fbw, &fbh);
        float aspect = (fbh > 0) ? (float)fbw / (float)fbh : 1.0f;

        rig.handleInput(window, keys);                           // youssef T F G V view keys
        flashlight.handleInput(window, keys);                    // youssef K flashlight on off
        player.update(window, scene, game.dt, !interactions.busy());             // youssef wasd arrows + boundries (true = he can move)
        bb8Sounds.update(player.moving, game.dt);                // youssef bb8 sounds when he starts stops rolls
        rig.apply(camera, player, scene, aspect, game.time, game.horrorBlend);   // youssef put the camera where the view wants + horror shake
        // mariam handle E key + animate the object + move the camera
        // distance + viewing angle are measured from bb8s eyes and the direction he looks
        float lookYaw = glm::radians(player.yaw), lookPitch = glm::radians(player.pitch);
        glm::vec3 lookDir(std::cos(lookYaw) * std::cos(lookPitch), std::sin(lookPitch), std::sin(lookYaw) * std::cos(lookPitch));
        bool wasBusy = interactions.busy();
        interactions.update(window, keys, scene, camera, game.dt, player.eyePosition(), lookDir);
        if (!wasBusy && interactions.busy() && rig.isOverview())
        {
            // E pressed in top / front / side view: go back to normal navigation and come back there after the interaction
            rig.mode = rig.normalMode;
            Camera normalCam = camera;
            rig.apply(normalCam, player, scene, aspect, game.time, game.horrorBlend);
            interactions.setReturnPose(normalCam.Position, normalCam.Yaw, normalCam.Pitch);
        }
        rig.followCamera = interactions.busy();
        lamps.handleInput(window, keys);//mariam L key
        lamps.update(game.time, game.horrorBlend);//mariam flicker the lamps + horror effect
        scenes.update(game.dt);              // Nada horror object motion
        sun.update(game.time);          // nada automatic sun colour
        Audio::update(game.dt);               // Nada loop the music

        glClearColor(scene.fogColor.r, scene.fogColor.g, scene.fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        worldShader.use();
        glm::mat4 projection = rig.projection(camera, aspect);   // youssef normal perspective, or flat (orthographic) in top front side
        glm::mat4 view = rig.view(camera);                       // youssef
        worldShader.setMat4("projection", projection);
        worldShader.setMat4("view", view);
        worldShader.setVec3("viewPos", camera.Position);
        worldShader.setVec3("fogColor", scene.fogColor);
        worldShader.setFloat("fogDensity", scene.fogDensity * rig.fogScale());

        sun.upload(worldShader);              // nada directional light uniforms
        lamps.upload(worldShader);// mariam point light uniforms
        flashlight.upload(worldShader, player.eyePosition(), player.yaw, player.pitch, game.time, game.horrorBlend);  // youssef spot light from bb8s eye

        scenes.draw(worldShader);       // Nada ground + all objects

        if (rig.playerVisible()) player.draw(worldShader);     // youssef bb8 (not in first person)

        buttons.draw(fbw, fbh, rig);                          // youssef buttons last so theyre on top

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    Audio::shutdown();
    glfwTerminate();
    return 0;
}
