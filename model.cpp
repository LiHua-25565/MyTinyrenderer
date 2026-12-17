#pragma once
#include "model.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

Model::Model(const std::string filename) : verts_(), faces_() {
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
            verts_.push_back(vec4{v.x, v.y, v.z, 1.});
        }
        else if (!line.compare(0, 3, "vt ")) {
            iss >> trash >> trash;
            vec2 t;
            iss >> t[0] >> t[1];
            texs_.push_back(t);
        }
        else if (!line.compare(0, 3, "vn ")) {
            iss >> trash >> trash;
            vec3 n;
            iss >> n[0] >> n[1] >> n[2];
            normals_.push_back(vec4{n.x, n.y, n.z, 0.});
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

    auto load_texture = [&filename](const std::string suffix, TGAImage &img){
        size_t dot = filename.find_last_of('.');
        if (dot == std::string::npos) return;
        std::string texname = filename.substr(0, dot) + suffix;
        img.read_tga_file(texname.c_str());
    };
    
    load_texture("_nm_tangent.tga", normalmap_);
    load_texture("_diffuse.tga", texmap_);
    // load_texture("_glow.tga",    texmap_);
    load_texture("_spec.tga", specularmap_);

    std::cout << "# v# " << verts_.size() << " f# "  << faces_.size() << "\n";
}

Model::~Model() = default;

int Model::nverts() {
    return (int)verts_.size();
}

int Model::nfaces() {
    return (int)faces_.size();
}

const std::vector<VertexIndex>& Model::face(int idx) const {
    return faces_[idx];
}

vec4 Model::vert(int i) const {
    return verts_[i];
}

vec2 Model::uv(int i) const {
    return texs_[i];
}

vec4 Model::norm(int i) const {
    return normals_[i];
}

vec4 Model::norm(const vec2& uv) const {
    TGAColor c = normalmap_.get(uv[0]*normalmap_.width(), uv[1]*normalmap_.height());
    return normalized(vec4(c[2]/127.5-1, c[1]/127.5-1, c[0]/127.5-1, 0.));
}

TGAColor Model::tex(const vec2& uv) const {
    return texmap_.get(uv[0]*texmap_.width(), uv[1]*texmap_.height());
}

double Model::specular(const vec2& uv) const {
    TGAColor c = specularmap_.get(uv[0]*specularmap_.width(), uv[1]*specularmap_.height());
    return c[0];
}


