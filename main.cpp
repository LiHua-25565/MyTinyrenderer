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
constexpr vec3 light{1,1,1};
constexpr vec3    eye{-1,0,2}; // camera position
constexpr vec3 center{0,0,0};  // camera direction
constexpr vec3     up{0,1,0};  // camera up vector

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
        vec3 v = model.vert(model.face(face_idx)[vert_idx].v);                          // current vertex in object coordinates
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
    TGAColor color = {};
    vec3 tri[3];    // 三角形在眼坐标系下的顶点
    vec3 tri_normal[3]; // 三角形在眼坐标系下的法线
    vec3 l;
    mat<4,4> normal_matrix;
    double f = 0.;
    float k = 30;   // 高光指数
    float ambient = 0.1;

    PhongShader(const Model &m) : model(m) {
        normal_matrix = invert_transpose(ModelView);
        l = normalized(ModelView * vec4{light.x, light.y, light.z, 0.}).xyz();
        f = norm(eye-center);
    }

    virtual vec4 vertex(const int face_idx, const int vert_idx) {
        vec3 v = model.vert(model.face(face_idx)[vert_idx].v);                          // current vertex in object coordinates
        vec3 vn = model.norm(model.face(face_idx)[vert_idx].vn);
        vec4 gl_Position = ModelView * vec4{v.x, v.y, v.z, 1.};
        vec4 gl_Normal = normal_matrix * vec4{vn.x, vn.y, vn.z, 0.};
        tri[vert_idx] = gl_Position.xyz();                            // in eye coordinates
        tri_normal[vert_idx] = normalized(gl_Normal.xyz());                            // in eye coordinates
        return Perspective * gl_Position;                         // in clip coordinates
    }

    virtual std::pair<bool,TGAColor> fragment(const vec3 bar) const {
        vec3 n = normalized(tri_normal[0]*bar.x + tri_normal[1]*bar.y + tri_normal[2]*bar.z);   // 法线
        vec3 p = tri[0] * bar.x + tri[1] * bar.y + tri[2] * bar.z;  // 插值坐标
        vec3 v = normalized(vec3{0,0,f}-p);     // 视线方向
        
        double diffuse = std::max(0.0, dot(n, l));
        vec3 r = normalized(2.0 * dot(n, l) * n - l);
        double specular = (dot(n, l) > 0) ? pow(std::max(0.0, dot(r, v)), k) : 0.0; //防止对负数求 pow 产生 NaN
        double intensity = ambient + 0.5*diffuse + specular;
        int final_c = std::max(0, std::min(255, static_cast<int>(intensity * 255)));
        TGAColor final_color = {static_cast<unsigned char>(final_c), static_cast<unsigned char>(final_c), static_cast<unsigned char>(final_c), 255};
        
        return {false, final_color};
    }
};

int main(int argc, char** argv) {
    TGAImage framebuffer(width, height, TGAImage::RGB);
    TGAImage zbuffer_image(width, height, TGAImage::RGB);
    init_zbuffer(width, height);   // 初始化的是 our_gl.cpp 里那个全局 zbuffer，rasterize 用的就是它
    if(argc < 2) {
        std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
        return 1;
    }
    Model model(argv[1]);
    

    lookat(eye, center, up);                              
    perspective(norm(eye-center));                        
    viewport(width/16, height/16, width*7/8, height*7/8); 

    PhongShader shader(model);

    for (int i = 0; i < model.nfaces(); i++) {
        shader.color = { static_cast<unsigned char>(std::rand()%255), static_cast<unsigned char>(std::rand()%255), static_cast<unsigned char>(std::rand()%255), 255 };
            vec4 clip[3] = { shader.vertex(i, 0),  // assemble the primitive
                              shader.vertex(i, 1),
                              shader.vertex(i, 2) };
            rasterize(clip, shader, framebuffer);   // rasterize the primitive
    }

    // 找一下深度的最大/最小值，方便做归一化（可选）
    float min_z = std::numeric_limits<float>::infinity();
    float max_z = -std::numeric_limits<float>::infinity();
    for(float z : zbuffer) {
        if(z != -std::numeric_limits<float>::infinity()) {
            min_z = std::min(min_z, z);
            max_z = std::max(max_z, z);
        }
    }

    // 遍历每个像素，把 float 映射到 0~255 的灰度
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float z = zbuffer[x+y*width];
            unsigned char color = 0;
            
            if (z == -std::numeric_limits<float>::infinity()) {
                continue;
            } else {
                float normalized_z = (z - min_z) / (max_z - min_z);
                color = static_cast<unsigned char>(255 * normalized_z); 
            }
            zbuffer_image.set(x, y, {color, color, color, 255});
        }
    }

    // 保存这张专门用来可视化的图
    zbuffer_image.write_tga_file("zbuffer.tga");

    framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}