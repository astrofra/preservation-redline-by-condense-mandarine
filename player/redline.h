// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

constexpr unsigned fps = 30;
constexpr unsigned frame_count = 3516;

bool load_show();
void draw_show(double frame);
void close_show();

bool setup(bool& fullscreen);
void loading(const char *scene, unsigned index, unsigned count);
void close_setup();

const void *resource(int id, unsigned long *size);
unsigned int texture(int id, int *width, int *height);
bool decode_music();
bool start_music();
void pause_music(bool paused);
void close_music();
