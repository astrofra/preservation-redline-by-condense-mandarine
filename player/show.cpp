// SPDX-License-Identifier: GPL-3.0-or-later
// Engine callbacks adapted from Flower's GPL-2.0-or-later Windows player.
#include "redline.h"
#include <windows.h>
#include <gl/GL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

extern "C" {
#include <config.h>
#include "system/file.h"
#include "system/mem.h"
#include "platform/os/console.h"
#include "platform/os/timer.h"
#include "texture/tex.h"
#include "lightwave/lwo/lwo.h"
#include "lightwave/lws/lwsinterp.h"
#include "platform/renderer/lwsdrawlight.h"
#include "platform/renderer/lwsdrawcam.h"
#include "lightwave/lws/lws.h"
#include "platform/renderer/lwsdraw.h"
}

struct Asset {
    const char *name;
    int id;
    GLuint image = 0;
    int width = 0, height = 0;
};

static Asset assets[] = {
#include "index.inc"
};
static const char *const playlist[] = {
#include "playlist.inc"
};
static_assert(ARRAYSIZE(playlist) == 58, "Check the recovered playlist");

static HANDLE arena;

void *MemAlloc(int size) {
    return HeapAlloc(arena, HEAP_ZERO_MEMORY | HEAP_GENERATE_EXCEPTIONS, size);
}

void MemFree(void *p) {
    if (p) HeapFree(arena, 0, p);
}

int TimerGetTime() { return static_cast<int>(GetTickCount()); }

RESULT ConsoleAdd(const char *msg, ...) {
    char text[1024];
    va_list args;
    va_start(args, msg);
    vsnprintf(text, sizeof text, msg, args);
    va_end(args);
    OutputDebugStringA(text);
    OutputDebugStringA("\n");
    return OK;
}

static Asset *lookup(const char *path) {
    const char *name = path;
    for (auto s = path; *s; ++s)
        if (*s == '/' || *s == '\\') name = s + 1;
    for (auto& asset : assets)
        if (!_stricmp(name, asset.name)) return &asset;
    return nullptr;
}

RESULT FileLoad(File *file, char *path) {
    auto asset = lookup(path);
    if (!asset) return ERR_OPEN_FILE;
    DWORD size;
    auto data = resource(asset->id, &size);
    if (!data) return ERR_OPEN_FILE;
    // jfyeNG reorders the PTAG/POLS chunks in memory.
    file->size = static_cast<int>(size);
    file->buffer = static_cast<char *>(MemAlloc(file->size + 1));
    strcpy_s(file->fileName, path);
    memcpy(file->buffer, data, size);
    return OK;
}

RESULT FileFree(File *file) {
    SAFE_FREE(file->buffer);
    return OK;
}

static GLuint image(const char *path) {
    auto asset = lookup(path);
    if (!asset) return 0;
    if (!asset->image)
        asset->image = texture(asset->id, &asset->width, &asset->height);
    return asset->image;
}

RESULT TexAdd(Tex *tex) {
    tex->id = image(tex->fileName);
    if (!tex->id) return ERR_LWO_TEXTURE;
    auto asset = lookup(tex->fileName);
    tex->width = asset->width;
    tex->height = asset->height;
    return OK;
}

struct Cue {
    Lws *scene;
    unsigned first;
};

static Cue cues[ARRAYSIZE(playlist)];
static GLuint noise[2];
struct Grain { unsigned texture, mode; };
static Grain pattern[frame_count];

// A non-null callback enables jfyeNG's scale and grid prepass.
static void progress(int) {}

bool load_show() {
    arena = HeapCreate(0, 0, 0);
    if (!arena) return false;
    unsigned first = 0;
    for (unsigned i = 0; i < ARRAYSIZE(playlist); ++i) {
        auto name = playlist[i];
        loading(name, i, ARRAYSIZE(playlist));
        Lws *scene = nullptr;
        for (unsigned j = 0; j < i; ++j)
            if (!strcmp(playlist[j], name)) scene = cues[j].scene;
        if (!scene) {
            scene = static_cast<Lws *>(MemAlloc(sizeof(Lws)));
            char path[STR_DEFAULT_SIZE];
            strcpy_s(path, name);
            if (LwsLoad(scene, path, progress) != OK || !scene->blockCam ||
                scene->firstFrame != 0 || scene->frameStep != 1 ||
                scene->framesPerSecond != fps || scene->lastFrame <= 0 ||
                scene->sizeCoef <= 0) return false;
        }
        cues[i] = {scene, first};
        first += static_cast<unsigned>(scene->lastFrame) + 1;
    }
    noise[0] = image("noise2.jpg");
    noise[1] = image("noise.jpg");
    // Two calls to the 2003 Win32 C runtime's rand() per displayed frame.
    // Precompute them so seeking, pausing and refresh rates cannot alter the pattern.
    unsigned seed = 1;
    auto next = [&seed]() {
        seed = seed * 214013u + 2531011u;
        return (seed >> 16) & 32767u;
    };
    for (unsigned i = 1; i < frame_count; ++i)
        pattern[i] = {next() % 2, next() % 5};
    return first == frame_count && noise[0] && noise[1];
}

void close_show() {
    for (auto& asset : assets)
        if (asset.image) glDeleteTextures(1, &asset.image);
    if (arena) HeapDestroy(arena);
}

// The noise pass at 0x417990 selects one of three texture orientations
// or skips the full-screen triangles entirely on two of five outcomes.
static void grain(unsigned frame) {
    auto sample = pattern[frame];
    if (sample.mode < 2) return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_SRC_ALPHA);
    glColor3f(1, 1, 1);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, noise[sample.texture]);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; ++i) {
        float u = (i == 1 || i == 2) ? 1.f : 0.f;
        // The two black bars hid one eighth of each end of the image.
        float v = i >= 2 ? .875f : .125f;
        if (sample.mode == 2) glTexCoord2f(1 - v, 1 - u);
        else if (sample.mode == 3) glTexCoord2f(v, u);
        else glTexCoord2f(u, v);
        glVertex2f(2 * u - 1, i >= 2 ? 1.f : -1.f);
    }
    glEnd();
    glPopAttrib();
}

void draw_show(double frame) {
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (frame < 1) return;
    auto cue = &cues[0];
    for (auto& next : cues) {
        if (frame < next.first) break;
        cue = &next;
    }
    auto& scene = *cue->scene;
    // The timer is reset on the first draw of each cue. Preserve the
    // repeated initial sample independently of the monitor refresh rate.
    scene.time = static_cast<float>(std::max(0., frame - cue->first - 1.) / fps);
    scene.offsetUV = std::fmod(1.f - scene.time / 2.f, 1.f);
    LwsEnable(&scene);
    grain(static_cast<unsigned>(frame));
}
