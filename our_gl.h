#pragma once
#include "vec.h"

struct IShader {
    virtual std::pair<bool, TGAColor> fragment(const vec3 bar) const = 0;
};

typedef vec4 Triangle[3];

void lookat(const vec4 eye, const vec4 center, const vec4 up);
void lightlookat(const vec4 light, const vec4 center);
void lightperspective(const double f);
void perspective(const double f);
void viewport(const int x, const int y, const int w, const int h);
void init_zbuffer(int width, int height);
void init_shadow_zbuffer(int width, int height);

void shadow_rasterize(const Triangle &clip, const IShader& shader, TGAImage &framebuffer);
void rasterize(const Triangle &clip, const IShader& shader, TGAImage &framebuffer);
