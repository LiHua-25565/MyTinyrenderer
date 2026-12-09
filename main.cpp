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

mat<4,4> ModelView, Viewport, Perspective;

void lookat(const vec3 eye, const vec3 center, const vec3 up) {
    vec3 diff = eye - center;
    // 如果两个点重合，让相机稍微往后退一点点，默认看向 -Z 轴
    if (norm(diff) < 1e-6) {
        diff.z = 1e-5; 
    }
    
    vec3 n = normalized(diff);
    vec3 l = normalized(cross(up,n));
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



vec3 rot(vec3 v) {
    constexpr double a = M_PI/6;
    mat<3,3> Ry = {{{std::cos(a), 0, std::sin(a)}, {0,1,0}, {-std::sin(a), 0, std::cos(a)}}};
    return Ry*v;
}

vec3 persp(vec3 v) {
    constexpr double c = 5.;
    return v / (1-v.z/c);
}

int compute_signed_area(int ax, int ay, int bx, int by, int cx, int cy) {
    return 0.5*((ax - bx) * (ay + by) + (bx - cx) * (by + cy) + (cx - ax) * (cy + ay));
}

void draw_triangle_filled(int ax, int ay, int az, int bx, int by, int bz, int cx, int cy, int cz, std::vector<float> &zbuffer, TGAImage &framebuffer, TGAColor color) {
    int min_x = std::min({ax, bx, cx});
    int max_x = std::max({ax, bx, cx});
    int min_y = std::min({ay, by, cy});
    int max_y = std::max({ay, by, cy});

    float total_area = compute_signed_area(ax, ay, bx, by, cx, cy);
    if(total_area < 1) return;

    for (int x = min_x; x <= max_x; ++x) {
        for (int y = min_y; y <= max_y; ++y) {
            float alpha = compute_signed_area(x, y, bx, by, cx, cy)/total_area;
            float beta  = compute_signed_area(ax, ay, x, y, cx, cy)/total_area;
            float gamma  = compute_signed_area(ax, ay, bx, by, x, y)/total_area;

            if (alpha >= 0 && beta >= 0 && gamma >= 0) {
                float z = alpha * az + beta * bz + gamma * cz;
                if(z <= zbuffer[x*height+y]) continue;
                zbuffer[x*height+y] = z;
                framebuffer.set(x, y, color);
            }
        }
    }
}

void rasterize(const vec4 clip[3], std::vector<float> &zbuffer, TGAImage &framebuffer, const TGAColor color) {
    vec4 ndc[3]    = { clip[0]/clip[0].w, clip[1]/clip[1].w, clip[2]/clip[2].w };                // normalized device coordinates
    vec2 screen[3] = { (Viewport*ndc[0]).xy(), (Viewport*ndc[1]).xy(), (Viewport*ndc[2]).xy() }; // screen coordinates

    mat<3,3> ABC = {{ {screen[0].x, screen[1].x, screen[2].x}, {screen[0].y, screen[1].y, screen[2].y}, {1, 1, 1} }};
    if (ABC.det()<1) return; // backface culling + discarding triangles that cover less than a pixel

    auto [bbminx,bbmaxx] = std::minmax({screen[0].x, screen[1].x, screen[2].x}); // bounding box for the triangle
    auto [bbminy,bbmaxy] = std::minmax({screen[0].y, screen[1].y, screen[2].y}); // defined by its top left and bottom right corners
    for (int x=std::max<int>(bbminx, 0); x<=std::min<int>(bbmaxx, framebuffer.width()-1); x++) { // clip the bounding box by the screen
        for (int y=std::max<int>(bbminy, 0); y<=std::min<int>(bbmaxy, framebuffer.height()-1); y++) {
            vec3 bc = inverse(ABC) * vec3{static_cast<float>(x), static_cast<float>(y), 1.}; // barycentric coordinates of {x,y} w.r.t the triangle
            if (bc.x<0 || bc.y<0 || bc.z<0) continue;                                                    // negative barycentric coordinate => the pixel is outside the triangle
            float z = bc * vec3{ ndc[0].z, ndc[1].z, ndc[2].z };
            if (z <= zbuffer[x+y*framebuffer.width()]) continue;
            zbuffer[x+y*framebuffer.width()] = z;
            framebuffer.set(x, y, color);
        }
    }
}

int main(int argc, char** argv) {
    TGAImage framebuffer(width, height, TGAImage::RGB);
    TGAImage zbuffer_image(width, height, TGAImage::RGB);
    std::vector<float> zbuffer(width*height, -std::numeric_limits<float>::infinity());
    if(argc < 2) {
        std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
        return 1;
    }
    Model model(argv[1]);

    constexpr vec3    eye{-1,0,-2}; // camera position
    constexpr vec3 center{0,0,0};  // camera direction
    constexpr vec3     up{0,1,0};  // camera up vector
    lookat(eye, center, up);                              
    perspective(norm(eye-center));                        
    viewport(width/16, height/16, width*7/8, height*7/8); 

    for (int i = 0; i < model.nfaces(); i++) {
        vec4 clip[3];
            for (int d : {0,1,2}) {            // assemble the primitive
                vec3 v = model.vert(model.face(i)[d]);
                clip[d] = Perspective * ModelView * vec4{v.x, v.y, v.z, 1.};
            }
            TGAColor rnd;
            for (int c=0; c<3; c++) rnd[c] = std::rand()%255;
            rasterize(clip, zbuffer, framebuffer, rnd);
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

