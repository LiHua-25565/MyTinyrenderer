#pragma once
#include <limits>
#include <algorithm>
#include "tgaimage.h"
#include "our_gl.h"

mat<4,4> ModelView, Viewport, Perspective;  // 模型视图矩阵、视口矩阵、透视矩阵
std::vector<float> zbuffer;

void lookat(const vec4 eye, const vec4 center, const vec4 up) {
    vec3 diff = eye.xyz() - center.xyz();
    // 如果两个点重合，让相机稍微往后退一点点，默认看向 -Z 轴
    if (norm(diff) < 1e-6) {
        diff.z = 1e-5; 
    }
    
    vec3 n = normalized(diff);
    vec3 l = normalized(cross(up.xyz(), n));
    vec3 m = normalized(cross(n, l));
    ModelView = mat<4,4>{{{l.x,l.y,l.z,0}, {m.x,m.y,m.z,0}, {n.x,n.y,n.z,0}, {0,0,0,1}}} *
                mat<4,4>{{{1,0,0,-center.x}, {0,1,0,-center.y}, {0,0,1,-center.z}, {0,0,0,1}}};
}

void perspective(const double f) {
    Perspective = {{{1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0, -1/f,1}}};
}

void viewport(const int x, const int y, const int w, const int h) {
        Viewport = {{{w/2., 0, 0, x+w/2.}, {0, h/2., 0, y+h/2.}, {0,0,1,0}, {0,0,0,1}}};
}

void init_zbuffer(int width, int height) {
    zbuffer = std::vector<float>(width*height, -std::numeric_limits<float>::infinity());
}

void rasterize(const Triangle &clip, const IShader &shader, TGAImage &framebuffer) {
    vec4 ndc[3]    = { clip[0]/clip[0].w, clip[1]/clip[1].w, clip[2]/clip[2].w };                
    vec2 screen[3] = { (Viewport*ndc[0]).xy(), (Viewport*ndc[1]).xy(), (Viewport*ndc[2]).xy() }; 

    mat<3,3> ABC = {{ {screen[0].x, screen[1].x, screen[2].x}, 
                      {screen[0].y, screen[1].y, screen[2].y}, 
                      {1,           1,           1           } }};
    if (ABC.det() < 1) return; 

    // 注意：不能用 std::minmax(initializer_list)，它返回的是临时数组里的引用，出了表达式就是悬垂引用
    const double bbminx = std::min({screen[0].x, screen[1].x, screen[2].x});
    const double bbmaxx = std::max({screen[0].x, screen[1].x, screen[2].x});
    const double bbminy = std::min({screen[0].y, screen[1].y, screen[2].y});
    const double bbmaxy = std::max({screen[0].y, screen[1].y, screen[2].y});
    
    for (int x = std::max<int>(bbminx, 0); x <= std::min<int>(bbmaxx, framebuffer.width()-1); x++) {         
        for (int y = std::max<int>(bbminy, 0); y <= std::min<int>(bbmaxy, framebuffer.height()-1); y++) {
            
            vec3 bc = inverse(ABC) * vec3{static_cast<double>(x), static_cast<double>(y), 1.}; 
            
            // 剔除三角形外部的点
            if (bc.x < 0 || bc.y < 0 || bc.z < 0) continue; 
            double z = bc * vec3{ ndc[0].z, ndc[1].z, ndc[2].z };  
            if (z <= zbuffer[x + y * framebuffer.width()]) continue;   
            auto [discard, color] = shader.fragment(bc);
            if (discard) continue;                                 
            zbuffer[x + y * framebuffer.width()] = z;                  
            framebuffer.set(x, y, color);                          
        }
    }
}