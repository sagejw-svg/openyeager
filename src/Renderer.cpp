// SPDX-License-Identifier: GPL-3.0-or-later
#include "Renderer.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>

namespace yeager
{
namespace
{

#if defined(_WIN32)
#define YEAGER_GLAPI __stdcall
#else
#define YEAGER_GLAPI
#endif

using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLint = int;
using GLuint = unsigned int;
using GLsizei = int;
using GLsizeiptr = std::ptrdiff_t;
using GLfloat = float;
using GLchar = char;

constexpr GLenum GL_DEPTH_BUFFER_BIT = 0x00000100;
constexpr GLenum GL_COLOR_BUFFER_BIT = 0x00004000;
constexpr GLenum GL_TRIANGLES = 0x0004;
constexpr GLenum GL_DEPTH_TEST = 0x0B71;
constexpr GLenum GL_CULL_FACE = 0x0B44;
constexpr GLenum GL_BLEND = 0x0BE2;
constexpr GLenum GL_SRC_ALPHA = 0x0302;
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
constexpr GLenum GL_LESS = 0x0201;
constexpr GLenum GL_BACK = 0x0405;
constexpr GLenum GL_CCW = 0x0901;
constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
constexpr GLenum GL_STATIC_DRAW = 0x88E4;
constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8;
constexpr GLenum GL_FLOAT = 0x1406;
constexpr GLenum GL_VENDOR = 0x1F00;
constexpr GLenum GL_RENDERER = 0x1F01;
constexpr GLenum GL_VERSION = 0x1F02;
constexpr GLenum GL_RGB = 0x1907;
constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
constexpr GLenum GL_PACK_ALIGNMENT = 0x0D05;
constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
constexpr GLenum GL_LINK_STATUS = 0x8B82;
constexpr GLboolean GL_FALSE = 0;
constexpr GLboolean GL_TRUE = 1;

const char* kVertexShader = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aColor;
uniform mat4 uMvp;
uniform mat4 uModel;
out vec4 vColor;
out vec3 vNormalW;
out vec3 vWorld;
void main() {
    vec4 world = uModel * vec4(aPos, 1.0);
    vWorld = world.xyz;
    vNormalW = mat3(uModel) * aNormal;
    vColor = aColor;
    gl_Position = uMvp * world;
}
)GLSL";

const char* kFragmentShader = R"GLSL(
#version 330 core
in vec4 vColor;
in vec3 vNormalW;
in vec3 vWorld;
uniform int uLit;
uniform vec3 uCamera;
uniform vec3 uFogColor;
uniform vec3 uSunDir;
uniform float uFogStart;
uniform float uFogEnd;
out vec4 fragColor;
void main() {
    vec3 color = vColor.rgb;
    if (uLit != 0) {
        vec3 normal = normalize(vNormalW);
        vec3 lightDir = normalize(uSunDir);
        float daylight = 0.10 + 0.90 * smoothstep(-0.25, 0.45, uSunDir.y);
        float diffuse = max(dot(normal, lightDir), 0.0);
        float hemi = 0.34 + 0.22 * clamp(normal.y, -1.0, 1.0);
        color *= daylight * (hemi + diffuse);
        float dist = length(vWorld - uCamera);
        float span = max(uFogEnd - uFogStart, 1.0);
        float fog = clamp((dist - uFogStart) / span, 0.0, 1.0);
        color = mix(color, uFogColor, fog);
    }
    fragColor = vec4(color, vColor.a);
}
)GLSL";

float clipX(float pixel, int width)
{
    return (pixel / static_cast<float>(width)) * 2.f - 1.f;
}

float clipY(float pixel, int height)
{
    return 1.f - (pixel / static_cast<float>(height)) * 2.f;
}

void addClipQuad(Mesh& mesh, const GlyphQuad& quad, int width, int height, Vec3 color)
{
    Vec3 a(clipX(quad.x0, width), clipY(quad.y0, height), 0.f);
    Vec3 b(clipX(quad.x1, width), clipY(quad.y1, height), 0.f);
    Vec3 c(clipX(quad.x2, width), clipY(quad.y2, height), 0.f);
    Vec3 d(clipX(quad.x3, width), clipY(quad.y3, height), 0.f);
    mesh.triangle(a, b, c, color);
    mesh.triangle(a, c, d, color);
}

Mesh makeSky()
{
    Mesh mesh;
    Vec3 zenith(0.11f, 0.20f, 0.46f);
    Vec3 high(0.30f, 0.48f, 0.74f);
    Vec3 horizon(0.73f, 0.79f, 0.83f);
    mesh.triangleColors(Vec3(-1.f, -1.f, 0.f), Vec3(1.f, -1.f, 0.f), Vec3(1.f, 0.02f, 0.f), horizon, horizon, high);
    mesh.triangleColors(Vec3(-1.f, -1.f, 0.f), Vec3(1.f, 0.02f, 0.f), Vec3(-1.f, 0.02f, 0.f), horizon, high, high);
    mesh.triangleColors(Vec3(-1.f, 0.02f, 0.f), Vec3(1.f, 0.02f, 0.f), Vec3(1.f, 1.f, 0.f), high, high, zenith);
    mesh.triangleColors(Vec3(-1.f, 0.02f, 0.f), Vec3(1.f, 1.f, 0.f), Vec3(-1.f, 1.f, 0.f), high, zenith, zenith);
    return mesh;
}

Mesh makeTracer(Vec3 start, Vec3 end, bool glow)
{
    Mesh mesh;
    Vec3 delta = end - start;
    Vec3 dir = normalize(delta);
    if (length(dir) < 0.5f)
    {
        return mesh;
    }
    Vec3 side = normalize(cross(dir, Vec3(0.f, 1.f, 0.f)));
    if (length(side) < 0.2f)
    {
        side = Vec3(0.f, 0.f, 1.f);
    }
    Vec3 lift = normalize(cross(side, dir));
    Vec3 color(1.0f, 0.92f, 0.35f);
    if (glow)
    {
        Vec3 halo(1.0f, 0.48f, 0.10f);
        Vec3 core(1.0f, 0.94f, 0.48f);
        Vec3 haloSide = side * 0.62f;
        Vec3 haloLift = lift * 0.62f;
        Vec3 coreSide = side * 0.18f;
        Vec3 coreLift = lift * 0.18f;
        mesh.quad(start - haloSide, end - haloSide, end + haloSide, start + haloSide, halo, lift, 0.52f);
        mesh.quad(start - haloLift, end - haloLift, end + haloLift, start + haloLift, halo, side, 0.42f);
        mesh.quad(start - coreSide, end - coreSide, end + coreSide, start + coreSide, core, lift, 0.98f);
        mesh.quad(start - coreLift, end - coreLift, end + coreLift, start + coreLift, core, side, 0.94f);
        return mesh;
    }
    side = side * 0.28f;
    lift = lift * 0.28f;
    mesh.quad(start - side, end - side, end + side, start + side, color, lift, 0.9f);
    mesh.quad(start - lift, end - lift, end + lift, start + lift, color, side, 0.9f);
    return mesh;
}

Mesh makeHud(const DrawFrame& frame)
{
    Mesh mesh;
    for (const HudLine& line : frame.hud)
    {
        std::vector<GlyphQuad> quads;
        layoutGlyphQuads(line.text, line.x, line.y, 2.4f, quads);
        Vec3 color(line.r, line.g, line.b);
        for (const GlyphQuad& quad : quads)
        {
            GlyphQuad shadow = quad;
            shadow.x0 += 1.5f;
            shadow.y0 += 1.5f;
            shadow.x1 += 1.5f;
            shadow.y1 += 1.5f;
            shadow.x2 += 1.5f;
            shadow.y2 += 1.5f;
            shadow.x3 += 1.5f;
            shadow.y3 += 1.5f;
            addClipQuad(mesh, shadow, frame.width, frame.height, Vec3(0.02f, 0.03f, 0.04f));
            addClipQuad(mesh, quad, frame.width, frame.height, color);
        }
    }

    float cx = static_cast<float>(frame.width) * 0.5f;
    float cy = static_cast<float>(frame.height) * 0.5f;
    Vec3 color = frame.stalled ? Vec3(0.95f, 0.25f, 0.18f) : Vec3(0.75f, 0.92f, 0.72f);
    const float gap = 10.f;
    const float arm = 22.f;
    const float thick = 1.6f;
    GlyphQuad horizontal{cx + gap, cy - thick, cx + gap + arm, cy - thick, cx + gap + arm, cy + thick, cx + gap, cy + thick};
    GlyphQuad horizontalLeft{cx - gap - arm, cy - thick, cx - gap, cy - thick, cx - gap, cy + thick, cx - gap - arm, cy + thick};
    GlyphQuad vertical{cx - thick, cy - gap - arm, cx + thick, cy - gap - arm, cx + thick, cy - gap, cx - thick, cy - gap};
    GlyphQuad verticalDown{cx - thick, cy + gap, cx + thick, cy + gap, cx + thick, cy + gap + arm, cx - thick, cy + gap + arm};
    addClipQuad(mesh, horizontal, frame.width, frame.height, color);
    addClipQuad(mesh, horizontalLeft, frame.width, frame.height, color);
    addClipQuad(mesh, vertical, frame.width, frame.height, color);
    addClipQuad(mesh, verticalDown, frame.width, frame.height, color);
    return mesh;
}

} // namespace

struct Renderer::Gl
{
    void (YEAGER_GLAPI* Viewport)(GLint, GLint, GLsizei, GLsizei);
    void (YEAGER_GLAPI* Clear)(GLbitfield);
    void (YEAGER_GLAPI* ClearColor)(GLfloat, GLfloat, GLfloat, GLfloat);
    void (YEAGER_GLAPI* Enable)(GLenum);
    void (YEAGER_GLAPI* Disable)(GLenum);
    void (YEAGER_GLAPI* BlendFunc)(GLenum, GLenum);
    void (YEAGER_GLAPI* DepthFunc)(GLenum);
    void (YEAGER_GLAPI* DepthMask)(GLboolean);
    void (YEAGER_GLAPI* CullFace)(GLenum);
    void (YEAGER_GLAPI* FrontFace)(GLenum);
    void (YEAGER_GLAPI* GenVertexArrays)(GLsizei, GLuint*);
    void (YEAGER_GLAPI* BindVertexArray)(GLuint);
    void (YEAGER_GLAPI* DeleteVertexArrays)(GLsizei, const GLuint*);
    void (YEAGER_GLAPI* GenBuffers)(GLsizei, GLuint*);
    void (YEAGER_GLAPI* BindBuffer)(GLenum, GLuint);
    void (YEAGER_GLAPI* BufferData)(GLenum, GLsizeiptr, const void*, GLenum);
    void (YEAGER_GLAPI* DeleteBuffers)(GLsizei, const GLuint*);
    void (YEAGER_GLAPI* EnableVertexAttribArray)(GLuint);
    void (YEAGER_GLAPI* VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
    GLuint (YEAGER_GLAPI* CreateShader)(GLenum);
    void (YEAGER_GLAPI* ShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*);
    void (YEAGER_GLAPI* CompileShader)(GLuint);
    void (YEAGER_GLAPI* GetShaderiv)(GLuint, GLenum, GLint*);
    void (YEAGER_GLAPI* GetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*);
    void (YEAGER_GLAPI* DeleteShader)(GLuint);
    GLuint (YEAGER_GLAPI* CreateProgram)();
    void (YEAGER_GLAPI* AttachShader)(GLuint, GLuint);
    void (YEAGER_GLAPI* LinkProgram)(GLuint);
    void (YEAGER_GLAPI* GetProgramiv)(GLuint, GLenum, GLint*);
    void (YEAGER_GLAPI* GetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*);
    void (YEAGER_GLAPI* UseProgram)(GLuint);
    void (YEAGER_GLAPI* DeleteProgram)(GLuint);
    GLint (YEAGER_GLAPI* GetUniformLocation)(GLuint, const GLchar*);
    void (YEAGER_GLAPI* UniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*);
    void (YEAGER_GLAPI* Uniform1i)(GLint, GLint);
    void (YEAGER_GLAPI* Uniform3f)(GLint, GLfloat, GLfloat, GLfloat);
    void (YEAGER_GLAPI* Uniform1f)(GLint, GLfloat);
    void (YEAGER_GLAPI* DrawArrays)(GLenum, GLint, GLsizei);
    const unsigned char* (YEAGER_GLAPI* GetString)(GLenum);
    void (YEAGER_GLAPI* ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
    void (YEAGER_GLAPI* PixelStorei)(GLenum, GLint);
    GpuMesh sky;
};

Renderer::Renderer()
    : m_gl(nullptr)
    , m_window(nullptr)
    , m_context(nullptr)
    , m_program(0)
    , m_uMvp(-1)
    , m_uModel(-1)
    , m_uLit(-1)
    , m_uCamera(-1)
    , m_uFog(-1)
    , m_uSun(-1)
    , m_uFogStart(-1)
    , m_uFogEnd(-1)
    , m_banditStamp(nullptr)
    , m_aircraftStamp(nullptr)
    , m_sceneryStamp(nullptr)
    , m_ready(false)
{
    m_scenery = {};
    m_aircraft = {};
    m_shadow = {};
    m_dynamic = {};
    m_bandit = {};
}

Renderer::~Renderer()
{
    shutdown();
}

bool Renderer::loadFunctions(std::string& error)
{
    m_gl = std::make_unique<Gl>();
#define LOAD(field, name)                                                                                              \
    m_gl->field = reinterpret_cast<decltype(m_gl->field)>(SDL_GL_GetProcAddress(name));                                \
    if (!m_gl->field)                                                                                                  \
    {                                                                                                                  \
        error = std::string("OpenGL entry point missing: ") + name;                                                   \
        return false;                                                                                                  \
    }
    LOAD(Viewport, "glViewport");
    LOAD(Clear, "glClear");
    LOAD(ClearColor, "glClearColor");
    LOAD(Enable, "glEnable");
    LOAD(Disable, "glDisable");
    LOAD(BlendFunc, "glBlendFunc");
    LOAD(DepthFunc, "glDepthFunc");
    LOAD(DepthMask, "glDepthMask");
    LOAD(CullFace, "glCullFace");
    LOAD(FrontFace, "glFrontFace");
    LOAD(GenVertexArrays, "glGenVertexArrays");
    LOAD(BindVertexArray, "glBindVertexArray");
    LOAD(DeleteVertexArrays, "glDeleteVertexArrays");
    LOAD(GenBuffers, "glGenBuffers");
    LOAD(BindBuffer, "glBindBuffer");
    LOAD(BufferData, "glBufferData");
    LOAD(DeleteBuffers, "glDeleteBuffers");
    LOAD(EnableVertexAttribArray, "glEnableVertexAttribArray");
    LOAD(VertexAttribPointer, "glVertexAttribPointer");
    LOAD(CreateShader, "glCreateShader");
    LOAD(ShaderSource, "glShaderSource");
    LOAD(CompileShader, "glCompileShader");
    LOAD(GetShaderiv, "glGetShaderiv");
    LOAD(GetShaderInfoLog, "glGetShaderInfoLog");
    LOAD(DeleteShader, "glDeleteShader");
    LOAD(CreateProgram, "glCreateProgram");
    LOAD(AttachShader, "glAttachShader");
    LOAD(LinkProgram, "glLinkProgram");
    LOAD(GetProgramiv, "glGetProgramiv");
    LOAD(GetProgramInfoLog, "glGetProgramInfoLog");
    LOAD(UseProgram, "glUseProgram");
    LOAD(DeleteProgram, "glDeleteProgram");
    LOAD(GetUniformLocation, "glGetUniformLocation");
    LOAD(UniformMatrix4fv, "glUniformMatrix4fv");
    LOAD(Uniform1i, "glUniform1i");
    LOAD(Uniform3f, "glUniform3f");
    LOAD(Uniform1f, "glUniform1f");
    LOAD(DrawArrays, "glDrawArrays");
    LOAD(GetString, "glGetString");
    LOAD(ReadPixels, "glReadPixels");
    LOAD(PixelStorei, "glPixelStorei");
#undef LOAD
    return true;
}

bool Renderer::buildProgram(std::string& error)
{
    auto compile = [this, &error](GLenum type, const char* source) -> GLuint
    {
        GLuint shader = m_gl->CreateShader(type);
        const GLchar* texts[] = {source};
        m_gl->ShaderSource(shader, 1, texts, nullptr);
        m_gl->CompileShader(shader);
        GLint ok = 0;
        m_gl->GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            m_gl->GetShaderInfoLog(shader, 1024, nullptr, log);
            error = log;
            m_gl->DeleteShader(shader);
            return 0;
        }
        return shader;
    };

    GLuint vertex = compile(GL_VERTEX_SHADER, kVertexShader);
    if (!vertex)
    {
        return false;
    }
    GLuint fragment = compile(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!fragment)
    {
        m_gl->DeleteShader(vertex);
        return false;
    }
    m_program = m_gl->CreateProgram();
    m_gl->AttachShader(m_program, vertex);
    m_gl->AttachShader(m_program, fragment);
    m_gl->LinkProgram(m_program);
    m_gl->DeleteShader(vertex);
    m_gl->DeleteShader(fragment);
    GLint linked = 0;
    m_gl->GetProgramiv(m_program, GL_LINK_STATUS, &linked);
    if (!linked)
    {
        char log[1024];
        m_gl->GetProgramInfoLog(m_program, 1024, nullptr, log);
        error = log;
        return false;
    }
    m_uMvp = m_gl->GetUniformLocation(m_program, "uMvp");
    m_uModel = m_gl->GetUniformLocation(m_program, "uModel");
    m_uLit = m_gl->GetUniformLocation(m_program, "uLit");
    m_uCamera = m_gl->GetUniformLocation(m_program, "uCamera");
    m_uFog = m_gl->GetUniformLocation(m_program, "uFogColor");
    m_uSun = m_gl->GetUniformLocation(m_program, "uSunDir");
    m_uFogStart = m_gl->GetUniformLocation(m_program, "uFogStart");
    m_uFogEnd = m_gl->GetUniformLocation(m_program, "uFogEnd");
    return true;
}

Renderer::GpuMesh Renderer::upload(const Mesh& mesh, bool dynamic)
{
    GpuMesh gpu{};
    m_gl->GenVertexArrays(1, &gpu.vao);
    m_gl->GenBuffers(1, &gpu.vbo);
    uploadData(gpu, mesh, dynamic);
    return gpu;
}

void Renderer::uploadData(GpuMesh& gpu, const Mesh& mesh, bool dynamic)
{
    m_gl->BindVertexArray(gpu.vao);
    m_gl->BindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
    const void* data = mesh.vertices.empty() ? nullptr : mesh.vertices.data();
    GLsizeiptr bytes = static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(Vertex));
    if (bytes == 0)
    {
        bytes = static_cast<GLsizeiptr>(sizeof(Vertex));
        data = nullptr;
    }
    m_gl->BufferData(GL_ARRAY_BUFFER, bytes, data, dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
    const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
    m_gl->EnableVertexAttribArray(0);
    m_gl->EnableVertexAttribArray(1);
    m_gl->EnableVertexAttribArray(2);
    m_gl->VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
    m_gl->VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(12));
    m_gl->VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(24));
    gpu.count = static_cast<int>(mesh.vertices.size());
}

void Renderer::destroyMesh(GpuMesh& gpu)
{
    if (!m_gl)
    {
        return;
    }
    if (gpu.vbo)
    {
        m_gl->DeleteBuffers(1, &gpu.vbo);
        gpu.vbo = 0;
    }
    if (gpu.vao)
    {
        m_gl->DeleteVertexArrays(1, &gpu.vao);
        gpu.vao = 0;
    }
    gpu.count = 0;
}

bool Renderer::init(SDL_Window* window, std::string& error)
{
    m_window = window;
    m_context = SDL_GL_CreateContext(window);
    if (!m_context)
    {
        error = SDL_GetError();
        return false;
    }
    if (!SDL_GL_MakeCurrent(window, m_context))
    {
        error = SDL_GetError();
        return false;
    }
    if (!loadFunctions(error))
    {
        return false;
    }
    if (!buildProgram(error))
    {
        return false;
    }

    const unsigned char* vendor = m_gl->GetString(GL_VENDOR);
    const unsigned char* renderer = m_gl->GetString(GL_RENDERER);
    const unsigned char* version = m_gl->GetString(GL_VERSION);
    std::cout << "OpenGL vendor: " << (vendor ? reinterpret_cast<const char*>(vendor) : "?") << "\n";
    std::cout << "OpenGL renderer: " << (renderer ? reinterpret_cast<const char*>(renderer) : "?") << "\n";
    std::cout << "OpenGL version: " << (version ? reinterpret_cast<const char*>(version) : "?") << "\n";

    m_gl->Enable(GL_DEPTH_TEST);
    m_gl->DepthFunc(GL_LESS);
    m_gl->Enable(GL_CULL_FACE);
    m_gl->CullFace(GL_BACK);
    m_gl->FrontFace(GL_CCW);
    m_gl->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_gl->ClearColor(0.55f, 0.68f, 0.78f, 1.f);

    Mesh sky = makeSky();
    m_gl->sky = upload(sky, false);
    Mesh seed;
    seed.triangle(Vec3(0.f, 0.f, 0.f), Vec3(0.f, 0.f, 0.f), Vec3(0.f, 0.f, 0.f), Vec3(0.f, 0.f, 0.f));
    m_dynamic = upload(seed, true);
    m_dynamic.count = 0;
    m_ready = true;
    return true;
}

void Renderer::shutdown()
{
    if (m_gl)
    {
        destroyMesh(m_scenery);
        destroyMesh(m_aircraft);
        destroyMesh(m_shadow);
        destroyMesh(m_dynamic);
        destroyMesh(m_bandit);
        m_banditStamp = nullptr;
        m_aircraftStamp = nullptr;
        m_sceneryStamp = nullptr;
        destroyMesh(m_gl->sky);
        if (m_program)
        {
            m_gl->DeleteProgram(m_program);
            m_program = 0;
        }
    }
    if (m_context)
    {
        SDL_GL_DestroyContext(m_context);
        m_context = nullptr;
    }
    m_gl.reset();
    m_ready = false;
}

void Renderer::drawMesh(const GpuMesh& gpu, const Mat4& mvp, const Mat4& model, bool lit)
{
    if (gpu.count <= 0)
    {
        return;
    }
    m_gl->UniformMatrix4fv(m_uMvp, 1, GL_FALSE, mvp.m);
    m_gl->UniformMatrix4fv(m_uModel, 1, GL_FALSE, model.m);
    m_gl->Uniform1i(m_uLit, lit ? 1 : 0);
    m_gl->BindVertexArray(gpu.vao);
    m_gl->DrawArrays(GL_TRIANGLES, 0, gpu.count);
}

void Renderer::draw(const DrawFrame& frame)
{
    if (!m_ready || !frame.scenery || !frame.aircraft || !frame.shadow)
    {
        return;
    }
    if (m_shadow.vao == 0)
    {
        m_shadow = upload(*frame.shadow, false);
    }
    if (m_sceneryStamp != frame.scenery)
    {
        destroyMesh(m_scenery);
        m_scenery = upload(*frame.scenery, false);
        m_sceneryStamp = frame.scenery;
    }
    if (m_aircraftStamp != frame.aircraft)
    {
        destroyMesh(m_aircraft);
        m_aircraft = upload(*frame.aircraft, false);
        m_aircraftStamp = frame.aircraft;
    }

    m_gl->Viewport(0, 0, frame.width, frame.height);
    m_gl->ClearColor(frame.fogColor.x, frame.fogColor.y, frame.fogColor.z, 1.f);
    m_gl->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_gl->UseProgram(m_program);
    m_gl->Uniform3f(m_uCamera, frame.cameraPosition.x, frame.cameraPosition.y, frame.cameraPosition.z);
    m_gl->Uniform3f(m_uFog, frame.fogColor.x, frame.fogColor.y, frame.fogColor.z);
    m_gl->Uniform3f(m_uSun, frame.sunDir.x, frame.sunDir.y, frame.sunDir.z);
    m_gl->Uniform1f(m_uFogStart, frame.fogStart);
    m_gl->Uniform1f(m_uFogEnd, frame.fogEnd);

    Mat4 identity = Mat4::identity();
    float aspect = frame.height > 0 ? static_cast<float>(frame.width) / static_cast<float>(frame.height) : 1.f;
    Mat4 projection = Mat4::perspective(60.f * kPi / 180.f, aspect, 0.2f, 40000.f);
    Mat4 view = Mat4::lookAt(frame.eye, frame.target, frame.up);
    Mat4 viewProjection = Mat4::multiply(projection, view);
    m_gl->Disable(GL_DEPTH_TEST);
    m_gl->DepthMask(GL_FALSE);
    m_gl->Disable(GL_CULL_FACE);
    if (!frame.classicLook && frame.sky != nullptr && !frame.sky->vertices.empty())
    {
        m_gl->Uniform1f(m_uFogStart, 60000.f);
        m_gl->Uniform1f(m_uFogEnd, 90000.f);
        uploadData(m_dynamic, *frame.sky, true);
        m_gl->Enable(GL_BLEND);
        drawMesh(m_dynamic, viewProjection, identity, false);
        m_gl->Disable(GL_BLEND);
        if (frame.clouds != nullptr && !frame.clouds->vertices.empty())
        {
            m_gl->Uniform1f(m_uFogStart, 6000.f);
            m_gl->Uniform1f(m_uFogEnd, 22000.f);
            uploadData(m_dynamic, *frame.clouds, true);
            m_gl->Enable(GL_BLEND);
            drawMesh(m_dynamic, viewProjection, identity, false);
            m_gl->Disable(GL_BLEND);
        }
        m_gl->Uniform1f(m_uFogStart, frame.fogStart);
        m_gl->Uniform1f(m_uFogEnd, frame.fogEnd);
    }
    else
    {
        drawMesh(m_gl->sky, identity, identity, false);
    }
    m_gl->DepthMask(GL_TRUE);

    m_gl->Enable(GL_DEPTH_TEST);
    m_gl->Enable(GL_CULL_FACE);
    drawMesh(m_scenery, viewProjection, identity, true);

    m_gl->Enable(GL_BLEND);
    m_gl->DepthMask(GL_FALSE);
    m_gl->Disable(GL_CULL_FACE);
    drawMesh(m_shadow, viewProjection, frame.shadowModel, false);
    m_gl->DepthMask(GL_TRUE);
    m_gl->Disable(GL_BLEND);

    m_gl->Enable(GL_CULL_FACE);
    drawMesh(m_aircraft, viewProjection, frame.aircraftModel, true);

    if (frame.bandit != nullptr && !frame.bandit->vertices.empty())
    {
        if (m_bandit.vao == 0 || m_banditStamp != frame.bandit)
        {
            destroyMesh(m_bandit);
            m_bandit = upload(*frame.bandit, false);
            m_banditStamp = frame.bandit;
        }
        drawMesh(m_bandit, viewProjection, frame.banditModel, true);
    }
    for (const DrawFrame::ExtraDraw& extra : frame.formation)
    {
        if (extra.mesh == nullptr || extra.mesh->vertices.empty())
        {
            continue;
        }
        uploadData(m_dynamic, *extra.mesh, true);
        m_gl->Enable(GL_CULL_FACE);
        drawMesh(m_dynamic, viewProjection, extra.model, true);
    }
    if (frame.props != nullptr && frame.propAt != nullptr)
    {
        std::size_t count = frame.props->size();
        if (count > frame.propAt->size())
        {
            count = frame.propAt->size();
        }
        for (std::size_t i = 0; i < count; ++i)
        {
            const Mesh& prop = (*frame.props)[i];
            if (prop.vertices.empty())
            {
                continue;
            }
            uploadData(m_dynamic, prop, true);
            Mat4 placed = Mat4::translation((*frame.propAt)[i]);
            m_gl->Disable(GL_CULL_FACE);
            drawMesh(m_dynamic, viewProjection, placed, true);
        }
    }
    if (frame.showTracer)
    {
        Mesh tracer = makeTracer(frame.tracerA, frame.tracerB, !frame.classicLook);
        uploadData(m_dynamic, tracer, true);
        m_gl->Enable(GL_BLEND);
        m_gl->Disable(GL_CULL_FACE);
        drawMesh(m_dynamic, viewProjection, identity, false);
        m_gl->Disable(GL_BLEND);
    }
    if (frame.effects != nullptr && !frame.effects->vertices.empty())
    {
        uploadData(m_dynamic, *frame.effects, true);
        m_gl->Enable(GL_BLEND);
        m_gl->Disable(GL_CULL_FACE);
        m_gl->DepthMask(GL_FALSE);
        drawMesh(m_dynamic, viewProjection, identity, false);
        m_gl->DepthMask(GL_TRUE);
        m_gl->Disable(GL_BLEND);
    }
    m_gl->Disable(GL_DEPTH_TEST);
    if (frame.cockpit != nullptr && !frame.cockpit->vertices.empty())
    {
        uploadData(m_dynamic, *frame.cockpit, true);
        m_gl->Disable(GL_CULL_FACE);
        drawMesh(m_dynamic, viewProjection, frame.aircraftModel, false);
    }
    if (frame.needles != nullptr && !frame.needles->vertices.empty())
    {
        uploadData(m_dynamic, *frame.needles, true);
        m_gl->Disable(GL_CULL_FACE);
        drawMesh(m_dynamic, viewProjection, frame.aircraftModel, false);
    }
    if (frame.gauges != nullptr && !frame.gauges->vertices.empty())
    {
        uploadData(m_dynamic, *frame.gauges, true);
        m_gl->Enable(GL_BLEND);
        m_gl->Disable(GL_CULL_FACE);
        drawMesh(m_dynamic, identity, identity, false);
        m_gl->Disable(GL_BLEND);
    }

    Mesh hud = makeHud(frame);
    uploadData(m_dynamic, hud, true);
    m_gl->Disable(GL_DEPTH_TEST);
    m_gl->Disable(GL_CULL_FACE);
    drawMesh(m_dynamic, identity, identity, false);

    SDL_GL_SwapWindow(m_window);
}

bool Renderer::readPixels(std::vector<std::uint8_t>& rgb, int& width, int& height, std::string& error)
{
    if (!m_window)
    {
        error = "no window";
        return false;
    }
    SDL_GetWindowSizeInPixels(m_window, &width, &height);
    if (width <= 0 || height <= 0)
    {
        error = "window has no pixels";
        return false;
    }
    rgb.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3u);
    m_gl->PixelStorei(GL_PACK_ALIGNMENT, 1);
    m_gl->ReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    return true;
}

bool writePpm(const std::string& path, const std::vector<std::uint8_t>& rgb, int width, int height, std::string& error)
{
    std::ofstream out(pathFromUtf8(path), std::ios::binary);
    if (!out)
    {
        error = "could not write " + path;
        return false;
    }
    out << "P6\n" << width << " " << height << "\n255\n";
    const int row = width * 3;
    for (int y = height - 1; y >= 0; --y)
    {
        out.write(reinterpret_cast<const char*>(rgb.data() + static_cast<std::size_t>(y * row)), row);
    }
    return true;
}

} // namespace yeager
