#pragma once
#include "model.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

Model::Model(const char* filename) : verts_(), faces_() {
    std::ifstream in;
    in.open(filename, std::ifstream::in);
    if (in.fail()) return;
    std::string line;
    while (!in.eof()) {
        std::getline(in, line);
        std::istringstream iss(line.c_str());
        char trash;
        if (!line.compare(0, 2, "v ")) {
            iss >> trash;
            vec3 v;
            for (int i=0; i<3; i++) iss >> v[i];
            verts_.push_back(v);
        }
        else if (!line.compare(0, 2, "vt ")) {
            iss >> trash;
            vec2 t;
            iss >> t[0] >> trash >> t[1];
            texs_.push_back(t);
        }
        else if (!line.compare(0, 2, "vn ")) {
            iss >> trash;
            vec3 n;
            iss >> n[0] >> trash >> n[1] >> trash >> n[2];
            normals_.push_back(n);
        }
        else if (!line.compare(0, 2, "f ")) {
            std::vector<VertexIndex> f;
            VertexIndex vidx;
            iss >> trash;
            while (iss >> vidx.v >> trash >> vidx.vt >> trash >> vidx.vn) {
                vidx.v--, vidx.vt--, vidx.vn--; // in wavefront obj all indices start at 1, not zero
                f.push_back(vidx);
            }
            faces_.push_back(f);
        }
    }
    std::cout << "# v# " << verts_.size() << " f# "  << faces_.size() << "\n";
}

Model::~Model() = default;

int Model::nverts() {
    return (int)verts_.size();
}

int Model::nfaces() {
    return (int)faces_.size();
}

std::vector<VertexIndex> Model::face(int idx) {
    return faces_[idx];
}

const std::vector<VertexIndex>& Model::face(int idx) const {
    return faces_[idx];
}

vec3 Model::vert(int i) {
    return vec3(verts_[i]);
}

const vec3& Model::vert(int i) const {
    return verts_[i];
}

vec2 Model::tex(int i) {
    return vec2(texs_[i]);
}
const vec2& Model::tex(int i) const {
    return texs_[i];
}

vec3 Model::norm(int i) {
    return vec3(normals_[i]);
}
const vec3& Model::norm(int i) const {
    return normals_[i];
}
