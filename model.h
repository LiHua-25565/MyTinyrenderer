#pragma once

#include <vector>
#include <iostream>

#include "vec.h"
#include "tgaimage.h"

class Model {
    private:
        std::vector<vec3> verts_;
        std::vector<std::vector<int>> faces_;
    public:
        Model(const char* filename);
        ~Model();
        int nverts();
        int nfaces();
        std::vector<int> face(int idx);
        vec3 vert(int i);
};