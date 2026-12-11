// youssef the 4 view buttons on the screen (top front side perspective)
// u press them with T F G V, the one thats on turns red
// no font library so the letters are drawn from a tiny 5x7 pixel font below
#ifndef VIEW_BUTTONS_H
#define VIEW_BUTTONS_H

#include <glad/glad.h>

#include <map>
#include <string>
#include <vector>

#include "Lab 4 code/shader.h"
#include "player_camera/camera_rig.h"

class ViewButtons
{
public:
    void init()
    {
        shader = new Shader(VERTEX, FRAGMENT);

        // one square from 0 to 1, gets stretched to each button in the shader
        float square[] = { 0, 0, 1, 0, 1, 1,   0, 0, 1, 1, 0, 1 };
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(square), square, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glBindVertexArray(0);

        // every button gets the same width = the longest text (15 letters)
        const char* texts[5] = { "TOP  [T]", "FRONT  [F]", "SIDE  [G]", "1ST PERSON  [V]", "3RD PERSON  [V]" };
        for (int i = 0; i < 5; i++)
        {
            off[i] = makeButton(texts[i], false);
            on[i] = makeButton(texts[i], true);
        }
    }

    // call after the 3d scene is drawn so the buttons are on top
    void draw(int screenW, int screenH, const CameraRig& rig)
    {
        // which button is lit
        bool lit[4] = { rig.mode == ViewMode::Top, rig.mode == ViewMode::Front, rig.mode == ViewMode::Side, !rig.isOverview() };
        // the 4th button says 1st or 3rd person depending on which one ur in
        int texture[4] = { 0, 1, 2, rig.normalMode == ViewMode::FirstPerson ? 3 : 4 };

        glDisable(GL_DEPTH_TEST);  // buttons always on top
        glEnable(GL_BLEND);        // see thru background
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        shader->use();
        glUniform2f(glGetUniformLocation(shader->ID, "screen"), (float)screenW, (float)screenH);
        glBindVertexArray(vao);
        glActiveTexture(GL_TEXTURE0);

        float y = 16.0f;  // start 16 pixels from the top and go down
        for (int b = 0; b < 4; b++)
        {
            unsigned int tex = lit[b] ? on[texture[b]] : off[texture[b]];
            glUniform4f(glGetUniformLocation(shader->ID, "rect"), 16.0f, y, (float)W, (float)H);  // x y width height in pixels
            glBindTexture(GL_TEXTURE_2D, tex);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            y += H + 8.0f;  // 8 pixel gap
        }

        glBindVertexArray(0);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

private:
    Shader* shader = nullptr;
    unsigned int vao = 0, vbo = 0;
    unsigned int off[5], on[5];  // button pictures normal and lit

    // button size in pixels, every font pixel is 3x3 screen pixels, 15 letters wide, 12 pixels padding
    static constexpr int S = 3;
    static constexpr int PAD = 12;
    static constexpr int W = 15 * 6 * S - S + 2 * PAD;
    static constexpr int H = 7 * S + 2 * PAD;

    // draws the button (border, background, text in the middle) into pixels and makes a texture
    static unsigned int makeButton(const std::string& text, bool lit)
    {
        std::vector<unsigned char> px(W * H * 4);
        auto paint = [&](int x, int y, unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
            unsigned char* p = &px[(y * W + x) * 4];
            p[0] = r; p[1] = g; p[2] = b; p[3] = a;
        };

        // background, grey border 2 pixels, dark inside (red if lit), a bit see thru
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                bool border = x < 2 || y < 2 || x >= W - 2 || y >= H - 2;
                if (border) paint(x, y, 200, 200, 200, 255);
                else if (lit) paint(x, y, 140, 30, 25, 220);
                else paint(x, y, 15, 15, 18, 185);
            }

        // text centered, each letter is 5 wide + 1 gap
        int textW = (int)text.size() * 6 * S - S;
        int left = (W - textW) / 2;
        for (int c = 0; c < (int)text.size(); c++)
        {
            auto it = font().find(text[c]);
            if (it == font().end()) continue;  // space or unknown letter
            for (int row = 0; row < 7; row++)
                for (int col = 0; col < 5; col++)
                    if (it->second[row][col] == '#')
                        for (int dy = 0; dy < S; dy++)
                            for (int dx = 0; dx < S; dx++)
                                paint(left + c * 6 * S + col * S + dx, PAD + row * S + dy, 235, 235, 235, 255);
        }

        unsigned int tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);  // nearest = sharp pixels not blurry
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        return tex;
    }

    // 5x7 letters, only the ones the buttons need
    static const std::map<char, std::vector<std::string>>& font()
    {
        static const std::map<char, std::vector<std::string>> f = {
            { 'T', { "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.." } },
            { 'O', { ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." } },
            { 'P', { "####.", "#...#", "#...#", "####.", "#....", "#....", "#...." } },
            { 'F', { "#####", "#....", "#....", "####.", "#....", "#....", "#...." } },
            { 'R', { "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#" } },
            { 'N', { "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#" } },
            { 'S', { ".####", "#....", "#....", ".###.", "....#", "....#", "####." } },
            { 'I', { "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####" } },
            { 'D', { "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." } },
            { 'E', { "#####", "#....", "#....", "####.", "#....", "#....", "#####" } },
            { 'G', { ".####", "#....", "#....", "#.###", "#...#", "#...#", ".###." } },
            { 'V', { "#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.." } },
            { '1', { "..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###." } },
            { '3', { "####.", "....#", "....#", ".###.", "....#", "....#", "####." } },
            { '[', { ".###.", ".#...", ".#...", ".#...", ".#...", ".#...", ".###." } },
            { ']', { ".###.", "...#.", "...#.", "...#.", "...#.", "...#.", ".###." } },
        };
        return f;
    }

    // turns pixel positions (from the top left) into opengl -1..1
    static constexpr const char* VERTEX = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
uniform vec4 rect;
uniform vec2 screen;
out vec2 uv;
void main()
{
    vec2 p = rect.xy + aPos * rect.zw;
    gl_Position = vec4(p.x / screen.x * 2.0 - 1.0, 1.0 - p.y / screen.y * 2.0, 0.0, 1.0);
    uv = aPos;
}
)";
    static constexpr const char* FRAGMENT = R"(
#version 330 core
in vec2 uv;
out vec4 FragColor;
uniform sampler2D button;
void main() { FragColor = texture(button, uv); }
)";
};

#endif
