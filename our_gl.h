#pragma once
#include "vec.h"

struct IShader {
    virtual std::pair<bool, TGAColor> fragment(const vec3 bar) const = 0;
};

typedef vec4 Triangle[3];

void lookat(const vec4 eye, const vec4 center, const vec4 up);
void perspective(const double f);
void viewport(const int x, const int y, const int w, const int h);
void init_zbuffer(int width, int height);
void rasterize(const Triangle &clip, const IShader& shader, TGAImage &framebuffer);
