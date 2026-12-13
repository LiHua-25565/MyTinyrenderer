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
        std::vector<vec4> verts_;
        std::vector<vec2> texs_;
        std::vector<vec4> normals_;
        std::vector<std::vector<VertexIndex>> faces_;
        TGAImage normalmap_ = {};
        TGAImage texmap_ = {};
        TGAImage specularmap_ = {};
    public:
        Model(const std::string filename);
        ~Model();
        int nverts();
        int nfaces();
        std::vector<VertexIndex> face(int idx);
        const std::vector<VertexIndex>& face(int idx) const;
        vec4 vert(int i) const;
        vec2 uv(int i) const;
        vec4 norm(int i) const;
        vec4 norm(const vec2& uv) const;
        TGAColor tex(const vec2& uv) const;
        double specular(const vec2& uv) const;
};