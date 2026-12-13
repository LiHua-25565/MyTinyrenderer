#pragma once
#include <cmath>
#include <cassert>
#include <iostream>

// ==========================================
// 1. 向量类 (vec)
// ==========================================
template<int n> struct vec {
    double data[n] = {0};
    
    // 数组访问
    double& operator[](const int i)       { assert(i>=0 && i<n); return data[i]; }
    double  operator[](const int i) const { assert(i>=0 && i<n); return data[i]; }

    // 向量加减
    vec<n> operator+(const vec<n>& v) const {
        vec<n> ret;
        for (int i = 0; i < n; i++) ret[i] = data[i] + v[i];
        return ret;
    }
    vec<n> operator-(const vec<n>& v) const {
        vec<n> ret;
        for (int i = 0; i < n; i++) ret[i] = data[i] - v[i];
        return ret;
    }
    vec<n> operator-() const { // 取负
        vec<n> ret;
        for (int i = 0; i < n; i++) ret[i] = -data[i];
        return ret;
    }

    // 标量乘除法
    vec<n> operator*(const double s) const {
        vec<n> ret;
        for (int i = 0; i < n; i++) ret[i] = data[i] * s;
        return ret;
    }
    vec<n> operator/(const double s) const {
        assert(s != 0);
        vec<n> ret;
        for (int i = 0; i < n; i++) ret[i] = data[i] / s;
        return ret;
    }
    
    // 复合赋值
    vec<n>& operator+=(const vec<n>& v) { for (int i = 0; i < n; i++) data[i] += v[i]; return *this; }
    vec<n>& operator-=(const vec<n>& v) { for (int i = 0; i < n; i++) data[i] -= v[i]; return *this; }
};

// 标量 * 向量 (例如 2.0 * v)
template<int n> vec<n> operator*(const double s, const vec<n>& v) { return v * s; }

// 向量点乘 (内积)
template<int n> double dot(const vec<n>& a, const vec<n>& b) {
    double ret = 0;
    for (int i = 0; i < n; i++) ret += a[i] * b[i];
    return ret;
}

// 向量求模 (长度)
template<int n> double norm(const vec<n>& v) { return std::sqrt(dot(v, v)); }

// 向量归一化
template<int n> vec<n> normalized(const vec<n>& v) { return v / norm(v); }

// 输出重载
template<int n> std::ostream& operator<<(std::ostream& out, const vec<n>& v) {
    for (int i=0; i<n; i++) out << v[i] << " ";
    return out;
}

// ----------------------------------------------------
// 2. 模板特化：支持 .x .y .z .w 的具名访问
// ----------------------------------------------------
template<> struct vec<2> {
    double x = 0, y = 0;
    
    double& operator[](const int i)       { assert(i>=0 && i<2); return i==0 ? x : y; }
    double  operator[](const int i) const { assert(i>=0 && i<2); return i==0 ? x : y; }

    vec<2> operator+(const vec<2>& v) const { return {x + v.x, y + v.y}; }
    vec<2> operator-(const vec<2>& v) const { return {x - v.x, y - v.y}; }
    vec<2> operator*(const double s)  const { return {x * s, y * s}; }
    double operator*(const vec<2>& v) const { return x*v.x + y*v.y; } // 点乘
    vec<2> operator/(const double s)  const { assert(s!=0); return {x / s, y / s}; }
    vec<2> operator-()                const { return {-x, -y}; } // 取负
    vec<2>& operator+=(const vec<2>& v) { x += v.x; y += v.y; return *this; }
    vec<2>& operator-=(const vec<2>& v) { x -= v.x; y -= v.y; return *this; }   
};

template<> struct vec<3> {
    double x = 0, y = 0, z = 0;
    
    double& operator[](const int i)       { assert(i>=0 && i<3); return i==0 ? x : (i==1 ? y : z); }
    double  operator[](const int i) const { assert(i>=0 && i<3); return i==0 ? x : (i==1 ? y : z); }

    vec<3> operator+(const vec<3>& v) const { return {x + v.x, y + v.y, z + v.z}; }
    vec<3> operator-(const vec<3>& v) const { return {x - v.x, y - v.y, z - v.z}; }
    vec<3> operator*(const double s)  const { return {x * s, y * s, z * s}; }
    double operator*(const vec<3>& v) const { return x*v.x + y*v.y + z*v.z; } // 点乘
    vec<3> operator/(const double s)  const { assert(s!=0); return {x / s, y / s, z / s}; }
    vec<3> operator-()                const { return {-x, -y, -z}; }
    vec<3>& operator+=(const vec<3>& v) { x += v.x; y += v.y; z += v.z; return *this; }
    vec<3>& operator-=(const vec<3>& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
};

template<> struct vec<4> {
    double x = 0, y = 0, z = 0, w = 0;
    
    double& operator[](const int i)       { assert(i>=0 && i<4); return i==0 ? x : (i==1 ? y : (i==2 ? z : w)); }
    double  operator[](const int i) const { assert(i>=0 && i<4); return i==0 ? x : (i==1 ? y : (i==2 ? z : w)); }

    vec<4> operator+(const vec<4>& v) const { return {x + v.x, y + v.y, z + v.z, w + v.w}; }
    vec<4> operator-(const vec<4>& v) const { return {x - v.x, y - v.y, z - v.z, w - v.w}; }
    vec<4> operator*(const double s)  const { return {x * s, y * s, z * s, w * s}; }
    double operator*(const vec<4>& v) const { return x*v.x + y*v.y + z*v.z + w*v.w; } // 点乘
    vec<4> operator/(const double s)  const { assert(s!=0); return {x / s, y / s, z / s, w / s}; }
    vec<4> operator-()                const { return {-x, -y, -z, -w}; }
    vec<4>& operator+=(const vec<4>& v) { x += v.x; y += v.y; z += v.z; w += v.w; return *this; }
    vec<4>& operator-=(const vec<4>& v) { x -= v.x; y -= v.y; z -= v.z; w -= v.w; return *this; }
    vec<2> xy() const { return {x, y}; }
    vec<3> xyz() const { return {x, y, z}; }
};

// 向量叉乘 (仅限 3D)
inline vec<3> cross(const vec<3>& a, const vec<3>& b) {
    return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}

typedef vec<2> vec2;
typedef vec<3> vec3;
typedef vec<4> vec4;

// ==========================================
// 3. 矩阵类 (mat)
// ==========================================
template<int rows, int cols> struct mat {
    // 按行存储，每行是一个向量。这样访问 m[row][col] 非常自然
    vec<cols> data[rows]; 

    // 访问器
    vec<cols>& operator[](const int i)       { assert(i>=0 && i<rows); return data[i]; }
    const vec<cols>& operator[](const int i) const { assert(i>=0 && i<rows); return data[i]; }

    // 矩阵转置
    mat<cols, rows> transpose() const {
        mat<cols, rows> ret;
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < cols; j++)
                ret[j][i] = data[i][j];
        return ret;
    }

    // 行列式det
    double det() const {
        static_assert(rows == cols, "Determinant is only defined for square matrices.");
        if constexpr (rows == 2) {
            return data[0][0] * data[1][1] - data[0][1] * data[1][0];
        } else if constexpr (rows == 3) {
            return data[0][0] * (data[1][1] * data[2][2] - data[1][2] * data[2][1]) -
                   data[0][1] * (data[1][0] * data[2][2] - data[1][2] * data[2][0]) +
                   data[0][2] * (data[1][0] * data[2][1] - data[1][1] * data[2][0]);
        } else {
            throw std::runtime_error("Determinant not implemented for matrices larger than 3x3.");
        }
    }
};

// 单位矩阵 (方阵)
template<int n> 
mat<n, n> identity() {
    mat<n, n> ret;
    for (int i = 0; i < n; i++) ret[i][i] = 1.0;
    return ret;
}

// 矩阵乘法
template<int r1, int c1, int c2> 
mat<r1, c2> operator*(const mat<r1, c1>& a, const mat<c1, c2>& b) {
    mat<r1, c2> ret;
    for (int i = 0; i < r1; i++) {
        for (int j = 0; j < c2; j++) {
            for (int k = 0; k < c1; k++) {
                ret[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    return ret;
}

// 矩阵乘以向量
template<int r, int c> 
vec<r> operator*(const mat<r, c>& m, const vec<c>& v) {
    vec<r> ret;
    for (int i = 0; i < r; i++) {
        for (int j = 0; j < c; j++) {
            ret[i] += m[i][j] * v[j];
        }
    }
    return ret;
}

// 矩阵求逆 (方阵，通用伴随矩阵法，支持 3x3 和 4x4)
template<int n> mat<n, n> inverse(const mat<n, n>& m) {
    mat<n, n> ret;
    // 计算行列式 (这里用高斯消元法来求逆，比伴随矩阵法代码更短且不易写错)
    mat<n, n> a = m;
    for (int i = 0; i < n; i++) ret[i][i] = 1.0;

    for (int i = 0; i < n; i++) {
        // 寻找主元
        int pivot = i;
        for (int j = i + 1; j < n; j++) {
            if (std::abs(a[j][i]) > std::abs(a[pivot][i])) pivot = j;
        }
        if (std::abs(a[pivot][i]) < 1e-8) {
            throw std::runtime_error("Matrix is singular and cannot be inverted.");
        }
        std::swap(a[i], a[pivot]);
        std::swap(ret[i], ret[pivot]);

        double div = a[i][i];
        for (int j = 0; j < n; j++) {
            a[i][j] /= div;
            ret[i][j] /= div;
        }

        for (int j = 0; j < n; j++) {
            if (i != j) {
                double factor = a[j][i];
                for (int k = 0; k < n; k++) {
                    a[j][k] -= factor * a[i][k];
                    ret[j][k] -= factor * ret[i][k];
                }
            }
        }
    }
    return ret;
}

// 二阶矩阵求逆
template<> inline mat<2,2> inverse(const mat<2,2>& m) {
    double det = m.det();
    if (std::abs(det) < 1e-8) {
        throw std::runtime_error("Matrix is singular and cannot be inverted.");
    }
    mat<2,2> ret;
    ret[0][0] = m[1][1] / det;
    ret[0][1] = -m[0][1] / det;
    ret[1][0] = -m[1][0] / det;
    ret[1][1] = m[0][0] / det;
    return ret;
}

// 矩阵求逆并转置 (方阵)
template<int n> mat<n, n> invert_transpose(const mat<n, n>& m) {
    return inverse(m).transpose();
}

typedef mat<3,3> mat3;
typedef mat<4,4> mat4;

// 矩阵