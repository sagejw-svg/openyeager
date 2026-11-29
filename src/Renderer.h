// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "HudFont.h"
#include "Mesh.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace yeager
{

struct HudLine
{
    float x;
    float y;
    std::string text;
    float r;
    float g;
    float b;
};

struct DrawFrame
{
    int width;
    int height;
    Vec3 eye;
    Vec3 target;
    Vec3 up;
    Vec3 cameraPosition;
    Mat4 aircraftModel;
    Mat4 shadowModel;
    float shadowAlpha;
    bool showTracer;
    Vec3 tracerA;
    Vec3 tracerB;
    bool stalled;
    const Mesh* scenery;
    const Mesh* aircraft;
    const Mesh* shadow;
    const Mesh* bandit;
    Mat4 banditModel;
    struct ExtraDraw
    {
        const Mesh* mesh;
        Mat4 model;
    };
    std::vector<ExtraDraw> formation;
    const Mesh* effects;
    const std::vector<Mesh>* props;
    const std::vector<Vec3>* propAt;
    const Mesh* sky;
    const Mesh* clouds;
    const Mesh* cockpit;
    const Mesh* needles;
    const Mesh* gauges;
    bool classicLook;
    Vec3 fogColor;
    float fogStart;
    float fogEnd;
    Vec3 sunDir;
    std::vector<HudLine> hud;
};

class Renderer
{
public:
    Renderer();
    ~Renderer();

    bool init(SDL_Window* window, std::string& error);
    void shutdown();
    void draw(const DrawFrame& frame);
    bool readPixels(std::vector<std::uint8_t>& rgb, int& width, int& height, std::string& error);

private:
    struct GpuMesh
    {
        unsigned vao;
        unsigned vbo;
        int count;
    };

    bool loadFunctions(std::string& error);
    bool buildProgram(std::string& error);
    GpuMesh upload(const Mesh& mesh, bool dynamic);
    void uploadData(GpuMesh& gpu, const Mesh& mesh, bool dynamic);
    void drawMesh(const GpuMesh& gpu, const Mat4& mvp, const Mat4& model, bool lit);
    void destroyMesh(GpuMesh& gpu);

    struct Gl;
    std::unique_ptr<Gl> m_gl;
    SDL_Window* m_window;
    SDL_GLContext m_context;
    unsigned m_program;
    int m_uMvp;
    int m_uModel;
    int m_uLit;
    int m_uCamera;
    int m_uFog;
    int m_uSun;
    int m_uFogStart;
    int m_uFogEnd;
    GpuMesh m_scenery;
    GpuMesh m_aircraft;
    GpuMesh m_shadow;
    GpuMesh m_dynamic;
    GpuMesh m_bandit;
    const Mesh* m_banditStamp;
    const Mesh* m_aircraftStamp;
    const Mesh* m_sceneryStamp;
    bool m_ready;
};

bool writePpm(const std::string& path, const std::vector<std::uint8_t>& rgb, int width, int height, std::string& error);

} // namespace yeager
