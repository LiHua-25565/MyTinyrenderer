#pragma once

#include <vector>
#include <iostream>

#include "vec.h"
#include "tgaimage.h"

struct VertexIndex{
    int v = 0;
    int vt = 0;
    int vn = 0;
};

class Model {
    private:
        std::vector<vec3> verts_;
        std::vector<vec2> texs_;
        std::vector<vec3> normals_;
        std::vector<std::vector<VertexIndex>> faces_;
    public:
        Model(const char* filename);
        ~Model();
        int nverts();
        int nfaces();
        std::vector<VertexIndex> face(int idx);
        const std::vector<VertexIndex>& face(int idx) const;
        vec3 vert(int i);
        const vec3& vert(int i) const;
        vec2 tex(int i);
        const vec2& tex(int i) const;
        vec3 norm(int i);
        const vec3& norm(int i) const;
};