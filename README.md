<div align="center">

# MyTinyRenderer

**一个从零实现的纯 CPU 软件渲染器** · 不依赖任何图形 API

![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat&logo=cplusplus&logoColor=white)
![No GPU](https://img.shields.io/badge/GPU-not%20required-brightgreen)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)

</div>

---

## 🖼️ 渲染效果

<table>
<tr>
<td align="center" width="50%">
<img src="docs/framebuffer.png" alt="Phong shading + normal map + shadow" width="100%" />
<br />
<b>Phong 着色 · 法线贴图 · 阴影映射</b><br />
<sub><code>framebuffer.tga</code></sub>
</td>
<td align="center" width="50%">
<img src="docs/cartoon.png" alt="Toon shading + outline" width="100%" />
<br />
<b>卡通着色 · Sobel 描边</b><br />
<sub><code>cartoon_buffer.tga</code></sub>
</td>
</tr>
</table>

> 同一套光栅化管线，两种着色器：左边是带法线贴图与 PCF 软阴影的 Phong 着色，右边是三段色阶的卡通着色加深度描边。

---

## ✨ 特性

| | |
|---|---|
| 🧮 **自研数学库** | `vec.h` 里的模板向量 `vec2/3/4`、矩阵 `mat`、行列式、高斯消元求逆，不依赖 glm |
| 📐 **完整光栅管线** | 模型/视图/投影变换 → 视口变换 → 背面剔除 → 包围盒扫描 → 重心坐标 → 深度缓冲 |
| 🎯 **透视校正插值** | UV / 法线 / 位置按 `1/w` 加权，大三角形不再扭曲 |
| 💡 **Phong 光照** | 环境光 + 漫反射 + 高光，逐像素采样高光指数贴图 `_spec.tga` |
| 🗺️ **切线空间法线贴图** | 由 UV 微分求切/副切线构造 TBN，采样 `_nm_tangent.tga` |
| 🌑 **阴影映射** | 光源视角深度图 + 5×5 PCF 软阴影 + 斜率自适应 bias |
| 🎨 **卡通着色** | 光照量化为三段色阶 + 基于深度 Sobel 算子的轮廓描边 |
| 📦 **资源加载** | 手写 OBJ 解析（`v` / `vt` / `vn`）与 TGA 编解码（含 RLE） |

---

## 🚀 快速开始

### 构建

```bash
cmake -S . -B build
cmake --build build --config Release
```

> Windows 上也可直接用 Visual Studio 打开本文件夹（CMake 工程），或使用 `cmake --build build --config Debug`。

### 运行

```bash
# 头像模型
build/Release/tinyrenderer obj/african_head/african_head.obj

# 截图中的场景：带棋盘地板的角色
build/Release/tinyrenderer obj/diablo3_pose/diablo3_pose.obj obj/floor.obj
```

（Linux/macOS 下可执行文件在 `build/tinyrenderer`，Windows 下为 `build\Release\tinyrenderer.exe`）

结果输出到当前目录：

| 输出文件 | 说明 |
|---|---|
| `cartoon_buffer.tga` | 当前版本的卡通着色结果（三段色阶 + 描边） |
| `framebuffer.tga` | Phong 着色分支的输出（含法线贴图与阴影） |

---

## 🧩 渲染管线

```
obj + 贴图
   │  Model：v / vt / vn 索引、diffuse / nm / spec
   ▼
顶点着色 vertex()
   │  ModelView → Perspective → clip → NDC → Viewport
   ▼
光栅化 rasterize()
   │  背面剔除 → 包围盒 → 重心坐标 → 透视校正 → 深度测试
   ▼
片元着色 fragment()
   │  纹理采样 → 法线映射 → 光照 → 卡通量化 / PCF 阴影
   ▼
framebuffer.tga  /  cartoon_buffer.tga
   │
   └─ sobel_outline()：深度边缘 → 黑色描边
```

---

## 📁 目录结构

```
.
├── main.cpp          # 场景搭建、Phong / 卡通着色器、Sobel 描边
├── our_gl.cpp/.h     # 变换矩阵、视口、光栅化、深度缓冲、阴影 pass
├── model.cpp/.h      # OBJ 解析与贴图加载
├── tgaimage.cpp/.h   # TGA 读写（RLE）
├── vec.h             # 模板向量 / 矩阵数学
├── docs/             # README 预览图
└── obj/              # 示例模型与贴图（african_head / diablo3_pose / floor ...）
```

---

## 🙏 致谢

本项目基于 [ssloy/tinyrenderer](https://github.com/ssloy/tinyrenderer)（© Dmitry V. Sokolov）的教程与基础框架进行学习实现，并在此基础上重写并扩展了数学库、法线贴图、阴影映射与卡通着色等部分。原仓库的 `obj/` 资源与 `LICENSE.txt` 予以保留。
