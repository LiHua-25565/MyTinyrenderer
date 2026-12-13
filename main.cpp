#include <cmath>
#include <algorithm>
#include "tgaimage.h"
#include "model.h"
#include "our_gl.h"
#include "vec.h"

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

constexpr int width  = 800;
constexpr int height = 800;

constexpr double M_PI = 3.14159265358979323846;
constexpr vec4 light{1,1,1,0.};
constexpr vec4    eye{-1,0,2,1.}; // camera position
constexpr vec4 center{0,0,0,1.};  // camera direction
constexpr vec4     up{0,1,0,0.};  // camera up vector

extern mat<4,4> ModelView, Viewport, Perspective;   // 模型视图矩阵、视口矩阵、透视矩阵
extern std::vector<float> zbuffer;

vec3 rot(vec3 v) {
    constexpr double a = M_PI/6;
    mat<3,3> Ry = {{{std::cos(a), 0, std::sin(a)}, {0,1,0}, {-std::sin(a), 0, std::cos(a)}}};
    return Ry*v;
}

vec3 persp(vec3 v) {
    constexpr double c = 5.;
    return v / (1-v.z/c);
}

struct RandomShader : IShader {
    const Model &model;
    TGAColor color = {};
    vec3 tri[3];    // 三角形在眼坐标系下的顶点

    RandomShader(const Model &m) : model(m) {
    }

    virtual vec4 vertex(const int face_idx, const int vert_idx) {
        vec4 v = model.vert(model.face(face_idx)[vert_idx].v);                          // current vertex in object coordinates
        vec4 gl_Position = ModelView * vec4{v.x, v.y, v.z, 1.};
        tri[vert_idx] = gl_Position.xyz();                            // in eye coordinates
        return Perspective * gl_Position;                         // in clip coordinates
    }

    virtual std::pair<bool,TGAColor> fragment(const vec3 bar) const {
        return {false, color};                                    // do not discard the pixel
    }

};

struct PhongShader : IShader {
    const Model &model;
    mat<4,4> normal_matrix; // 法线矩阵
    vec4 l;
    vec2 tri_uv[3];
    vec4 tri_norm[3];
    vec4 tri[3];

    PhongShader(const Model &m) : model(m) {
        normal_matrix = invert_transpose(ModelView);
        l = normalized(ModelView * vec4{light.x, light.y, light.z, 0.});
    }

    virtual vec4 vertex(const int face_idx, const int vert_idx) {
        tri_uv[vert_idx] = model.uv(model.face(face_idx)[vert_idx].vt);
        tri_norm[vert_idx] = ModelView *model.norm(model.face(face_idx)[vert_idx].vn);
        vec4 gl_Position = ModelView * model.vert(model.face(face_idx)[vert_idx].v);
        tri[vert_idx] = gl_Position;

        return Perspective * gl_Position;                         // 透视坐标
    }

    virtual std::pair<bool,TGAColor> fragment(const vec3 bar) const {
        vec2 uv = tri_uv[0] * bar.x + tri_uv[1] * bar.y + tri_uv[2] * bar.z;
        uv.y = 1 - uv.y;
        TGAColor gl_FragColor = model.tex(uv);
        double k = std::max(1.0, model.specular(uv));
        vec4 n = normalized(tri_norm[0] * bar.x + tri_norm[1] * bar.y + tri_norm[2] * bar.z);

        vec3 p0 = tri[0].xyz();
        vec3 p1 = tri[1].xyz();
        vec3 p2 = tri[2].xyz();
        vec2 uv0 = tri_uv[0];
        vec2 uv1 = tri_uv[1];
        vec2 uv2 = tri_uv[2];

        // 计算 3D 边向量和 UV 差值
        vec3 E1 = p1 - p0;
        vec3 E2 = p2 - p0;
        double du1 = uv1.x - uv0.x;
        double dv1 = uv1.y - uv0.y;
        double du2 = uv2.x - uv0.x;
        double dv2 = uv2.y - uv0.y;

        // 算行列式 (如果等于0说明UV退化了，直接跳过)
        double det = du1 * dv2 - du2 * dv1;
        if (std::abs(det) > 1e-8){
        // 直接代入公式算出 T 和 B
        vec3 T = normalized((E1 * dv2 - E2 * dv1) * 1.0 / det);
        vec3 B = normalized((E2 * du1 - E1 * du2) * 1.0 / det);
        mat<3,3> TBN = {{{T.x,B.x,n.x},
                          {T.y,B.y,n.y},
                          {T.z,B.z,n.z}}};
        vec3 n_tbn = normalized(TBN * model.norm(uv).xyz());
        n = {n_tbn.x, n_tbn.y, n_tbn.z, 0.};
        }
        
        vec4 r = (2.0 * dot(n, l) * n - l);
        double ambient = 0.3;
        double diff = std::max(0.0, dot(n,l));
        double spec = std::pow(std::max(0.0, r.z), k);       // specular intensity, note that the camera lies on the z-axis (in eye coordinates), therefore simple r.z, since (0,0,1)*(r.x, r.y, r.z) = r.z
        double intensity = ambient + diff + spec;
        for (int channel : {0,1,2}) {
            gl_FragColor[channel] = std::min(255., gl_FragColor[channel] * (intensity));
        }
        double c = std::min(1., intensity) * 255;
        TGAColor gl_Color = {c,c,c,255};

        return {false, gl_FragColor};
    }
};

int main(int argc, char** argv) {
    TGAImage framebuffer(width, height, TGAImage::RGB);
    init_zbuffer(width, height);   // 初始化的是 our_gl.cpp 里那个全局 zbuffer，rasterize 用的就是它
    if(argc < 2) {
        std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
        return 1;
    }
    

    lookat(eye, center, up);                              
    perspective(norm(eye-center));                        
    viewport(width/16, height/16, width*7/8, height*7/8); 

    for(int m = 1; m < argc; ++m)
    {
        Model model(argv[m]);
        PhongShader shader(model);
        for (int i = 0; i < model.nfaces(); i++) {
                vec4 clip[3] = { shader.vertex(i, 0),  // assemble the primitive
                                shader.vertex(i, 1),
                                shader.vertex(i, 2) };
                rasterize(clip, shader, framebuffer);   // rasterize the primitive
        }
    }

    framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}