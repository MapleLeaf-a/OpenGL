# OpenGL 手动搭建渲染引擎

一个基于 **OpenGL 4.2 Core** 手写实现的轻量级 3D 渲染引擎项目（不使用现成引擎，纯手动管理 OpenGL 状态与资源），使用 **C++20** 编写。项目采用类似 Unity 的 **GameObject-Component（ECS 变体）** 架构，支持场景管理、多种材质、多光源（UBO 批量上传）、assimp 模型加载、Shadow Mapping（3×3 PCF），以及基于 ImGui Docking 的**编辑器界面**（Hierarchy / Inspector / Scene 视图 / Stats / 后处理调试面板）。后处理 Pass（SSAO、SSDO 及其模糊 + 合成，以及**SSR**屏幕空间反射）使用 **Compute Shader**（需 OpenGL 4.3+）实现。

- 总体效果(SSR)
![运行示例](./ReadmeImages/Result.png "运行示例")
![运行示例](./ReadmeImages/SSR2.png "运行示例")
- SSAO效果
![运行示例](./ReadmeImages/SSAO.png "SSAO效果示例")
(SSAO详见docs/关于SSAO/关于SSAO.md)
- SSDO效果
![SSDO运行实例](./ReadmeImages/SSDO.png "SSDO效果示例")
(SSDO详见docs/关于SSDO/关于SSDO.md)
- SSR
![SSR运行实例](./ReadmeImages/SSR.png "SSR效果示例")
(SSR详见docs/关于SSR/关于SSR.md)

---

## 功能特性

- 1. **GameObject-Component 架构**
  - `GameObject` 支持父子层级、Transform（位置 / 旋转 / 缩放）
  - 基于模板 + `std::derived_from` 约束的组件添加 / 查询（`AddComponent<T>` / `GetComponent<T>`）
  - `Component` 生命周期钩子：`OnAttach`、`OnUpdate`、`OnRender`
- 2. **场景管理（Scene）**
  - 创建 / 销毁 / 按名称查找 GameObject
  - 快捷创建相机、立方体、平面、球体、方向光、点光源
  - 支持 `assimp` 加载外部模型（如 FBX）
- 3. **材质系统（Material）**
  - 抽象基类 `Material`，派生 `BlinnPhongMaterial`（Blinn-Phong 光照）、`PBRMaterial`（PBR 光照）
  - 材质模板方法可传入任意参数组合
- 4. **多光源系统（Light）**
  - 方向光（Directional Light）、点光源（Point Light）
  - 通过 **UBO（Uniform Buffer Object）** 批量上传最多 `MAXLIGHTS = 16` 个光源，单次 `glBufferSubData` 高效更新
- 5. **编辑器界面（ImGui Docking）+ Scene 视图**
  - 使用 ImGui **docking 分支**，`DockSpace` 固定停靠布局（见 `EditorPanel/DefaultDockLayout.h`，用 `DockBuilder` 代码化预设）：左 Hierarchy / 中 Scene / 右上 Inspector / 右下 Stats
  - **Hierarchy**：按 Transform 父子层级递归展示场景物体，点击选中、右键 Delete（走延迟销毁队列，不会在遍历中 erase）
  - **Inspector**：物体改名、Transform（位置 / 欧拉角 / 缩放）编辑；各 Component 通过虚函数 `DrawInspectorGUI()` 自绘制参数
  - **Scene 视图**：场景先渲染到离屏 `FrameBuffer`，再用 `ImGui::Image` 显示到面板；面板缩放时同步 `glViewport`、FBO `Resize` 与相机宽高比
  - **Stats**：FPS / 每帧耗时 / MeshRenderer 数量
  - **后处理调试面板**：SSAO / SSDO 各自可调采样半径 / 深度偏移 / 采样数 / 模糊半径，SSR 可调步长 / 步数 / 厚度 / 强度，并统一切换 8 种调试视图（法线 / SSAO 贴图 / 原场景 / 原场景 + SSAO / SSDO 贴图 / 原场景 + SSDO / SSR 贴图 / 原场景 + SSR）
  - stats 菜单里的按钮后处理调试控制面板显隐，关闭后可从 Stats 面板重新打开
- 6. **调试友好**
  - `GLCall` / `GLClearError` / `GLPrintError` + `ASSERT` 宏，OpenGL 错误自动定位到文件与行号并触发断点
- 7. **纯手写资源管线**：`VertexBuffer` / `IndexBuffer` / `VertexArray` / `Shader` / `Texture` 封装
- 8. **模型加载（assimp）**：加载 FBX 等外部模型，支持多子网格拆分与贴图自动加载（拼接模型相对路径解决 assimp 相对路径问题）
- 9. **光源图标 Billboard（公告牌）**：光源标记图标四边形始终面向相机，区分方向光 / 点光源，视觉上直观定位光源
- 10. **阴影（Shadow Mapping）**：方向光深度 Pass 生成阴影贴图（复用通用 `FrameBuffer`，深度专用），主 Pass 将片元世界坐标变换到光源空间（`u_LightVP`）采样，并做 3×3 **PCF** 软化边缘
- 11. **Compute Shader 与 SSAO（屏幕空间环境光遮蔽）**
  - 着色器统一抽象为 `ShaderBase`（编译 / 链接 / Uniform），派生 `Shader`（VS+FS）与 `ComputeShader`（CS + `Dispatch`），消除重复代码
  - SSAO 走 **Compute Shader**：`glBindImageTexture` 写 AO 纹理、`glDispatchCompute` 按 16×16 工作组派发、`glMemoryBarrier` 保证时序正确
  - 仅用**深度重建**：`u_InvProj` 反投影得到视空间位置 → 相邻像素差分得到法线 → 以 `dx` 为切线构造 TBN → 半球采样
  - 采样方向由 **PCG 哈希**逐像素生成，配 `rangeCheck` 距离衰减与 `bias` 抑制自遮挡
  - **盒式模糊 Pass**（Compute Shader）：对 AO 纹理做 `(2r+1)²` 的盒状卷积，模糊后再乘到场景颜色上；`BlurRadius = 0` 时退化为恒等卷积，便于对比
  - 用 `u_DebugMode` 切换 Normal / AO / 原场景 / 原场景 + AO 四种调试视图
  - **性能取舍**：用采样数压噪不如用模糊压噪（实测见「核心要点」）
- 12. **SSDO（屏幕空间定向遮蔽 —— 屏幕空间近似全局光照的最简实现）**
  - 与 SSAO **共用同一套骨架**：反投影 → 邻居差分重建法线 → 构造 TBN → 半球采样 → `rangeCheck` / `bias`，只在采样循环里多累加一路 `indirect`
  - **被遮挡的方向取色**：`sampleZ < sceneZ - bias` 说明采样点钻进了几何内部，而采样点紧贴在那个面的背面、两者在相机射线上几乎重合 → **该像素的颜色就是沿该方向射入的辐射度(Radiance)**，于是得到局部的**彩色溢色（color bleeding）**
  - **两路结果打包进一张纹理**：`GL_RGBA16F` 的 `rgb = 间接光`、`a = AO`；模糊 Pass 一次盒式卷积同时平滑两个通道。这里必须用 `rgba16f` 而不是 `rgba8`（`layout` 的格式限定符要和 `glBindImageTexture` 传入的内部格式一致），所以 SSDO 的模糊着色器目前与 SSAO 的分开写
  - **合成**：`scene * ao + indirect`（`u_DebugMode` 决定输出原始数据还是合成结果）
  - —— 详见 `docs/关于SSDO/关于SSDO.md`
- 13. **SSR（屏幕空间反射，固定步长 Ray Marching）**
  - **只用「深度 + 颜色」两张屏幕纹理**：`u_InvProj` 反投影得到视空间位置、邻居差分重建法线（与 SSAO 同一套），再 `R = reflect(normalize(P), N)` 得到反射方向（视空间里相机就在原点，`normalize(P)` 是「相机 → 表面」的入射方向）
  - **固定步长前进**：`pos += R * u_Step`，每步把 `pos` 用 `u_Proj` 投回屏幕，取该像素的视空间深度 `sceneZ`，用 `penetration = sceneZ - pos.z` 判断是否穿到表面背后
  - **厚度阈值**：深度缓冲只存最靠前的表面（相当于无限薄的纸片），所以假定表面向后再延伸 `u_Thickness` 厚；`0 < penetration < u_Thickness` 才算命中。否则会把「从物体背后的空气中飞过」误判成命中
  - **Fresnel（Schlick 近似）**：`F = 0.04 + 0.96 * (1 - N·V)^5`（非金属 F0 = 4%）。正对相机几乎不反射、掠射角才变亮 —— **加了这一项之后画面提升巨大**（对比图见 `docs/关于SSR/SSR.md`）
  - **输出**：一张 `GL_RGBA16F`；`u_DebugMode == 6` 只输出反射色，`== 7` 输出 `scene + refl * fresnel * u_Strength`
  - 目前是**最简版**：没有材质 mask（全屏像素被当成同一种镜面，靠 Fresnel 压住）、固定步长的命中位置有量化台阶、没有二分细化 / 边缘衰减 / 粗糙度

---

## 技术栈与依赖

| 依赖 | 用途 | 说明 |
| --- | --- | --- |
| [GLFW](https://www.glfw.org/) | 窗口与输入 | `Dependencies/GLFW` |
| [GLEW](https://glew.sourceforge.net/) | OpenGL 扩展加载 | 静态链接（`GLEW_STATIC`），需最先 `#include` |
| [assimp](https://github.com/assimp/assimp) | 模型加载 | `Dependencies/assimp` |
| [glm](https://github.com/g-truc/glm) | 数学库（矩阵 / 向量） | `Scripts/vendor/glm`（头文件库） |
| [ImGui](https://github.com/ocornut/imgui) | 编辑器 UI | `Scripts/vendor/imgui`（**docking 分支** v1.93.1 WIP，提供停靠布局） |
| [stb_image](https://github.com/nothings/stb) | 纹理加载 | `Scripts/vendor/stb_image` |

- **语言 / 标准**：C++20
- **图形 API**：OpenGL 4.2 Core（顶点着色器 `#version 330`，片元着色器 `#version 420`）；Compute Shader 需 **OpenGL 4.3+**（`#version 430`）
- **构建系统**：CMake（三平台通用）或 Visual Studio `.sln`
- **编译器**：MSVC（Windows）/ GCC / Clang（Linux / macOS）

---

## 项目结构

```
OpenGL(Manually)/
├── .github/workflows/doxygen.yml  # GitHub Actions：自动生成 Doxygen 文档并发布到 GitHub Pages
├── CMakeLists.txt                 # CMake 构建脚本（三平台通用）
├── OpenGL.sln                     # VS 解决方案（Windows 直接打开用）
├── Doxyfile                       # Doxygen 配置（生成 API 文档）
├── Dependencies/                  # 第三方库（GLFW / GLEW / assimp 的头文件与 Windows 预编译 .lib）
├── docs/                          # 技术笔记（Transform / 万向锁 / ShadowMap / ComputeShader / ImGui-Docking / SSAO / SSDO / SSR 等）
│   └── doxygen/                   # Doxygen 生成的 HTML（本地生成，不入版本控制）
├── OpenGL/
│   ├── OpenGL.sln / OpenGL.vcxproj # VS 工程文件
│   ├── build/                      # VS 构建输出
│   ├── Resources/
│   │   ├── Models/                 # 模型资源（Firefly / Kazuha / Sponza 等）
│   │   ├── Textures/               # 纹理资源
│   │   └── Fonts/                  # 编辑器字体（Droid Sans Fallback，提供 CJK 字形）
│   └── Scripts/
│       ├── Main.cpp                # 程序入口：窗口、场景搭建、主循环
│       ├── Render/                 # 渲染层
│       │   ├── Renderer.h / Renderer.cpp   # 各渲染 Pass 的编排 + GLCall 调试宏
│       │   ├── FrameBuffer.h       # 通用离屏帧缓冲（颜色/深度附件、Bind/Unbind、Resize）
│       │   ├── Texture.h / Texture.cpp     # 纹理封装
│       │   └── VertexBuffer / IndexBuffer / VertexArray / VertexBufferLayout  # 缓冲区与 VAO
│       ├── Shaders/                # 着色器
│       │   ├── ShaderBase.h / .cpp  # 编译 / 链接 / Uniform 设置的公共基类
│       │   ├── Shader.h / .cpp      # 图形程序（VS + FS）
│       │   ├── ComputeShader.h / .cpp # 计算程序（CS + Dispatch）
│       │   ├── BlinnPhongShaders/  # 主渲染着色器（Blinn-Phong + 多光源 UBO + 阴影采样）
│       │   ├── GizmoShaders/       # 光源图标（Billboard）着色器
│       │   ├── ShadowShaders/      # 阴影深度 Pass 着色器
│       │   └── PostProcessing/     # 后处理计算着色器（#version 430 core）
│       │       ├── SSAOShaders/    # ssao_comp.shader / ssao_blur_comp.shader
│       │       ├── SSDOShaders/    # ssdo_comp.shader / ssdo_blur_comp.shader
│       │       └── SSRShaders/     # ssr_comp.shader
│       ├── PostProcessing/
│       │   ├── PostProcessingDebugModeEnum.h # 后处理调试视图枚举（8 种）
│       │   ├── SSAO.h              # SSAO 资源（AO 纹理 + Blur 纹理 + 可调参数），渲染逻辑统一在 Renderer
│       │   ├── SSDO.h              # SSDO 资源（RGBA16F：AO+间接光纹理 + Blur 纹理 + 可调参数），渲染逻辑统一在 Renderer
│       │   └── SSR.h               # SSR 资源（RGBA16F 输出纹理 + Step / StepCount / Thickness / Strength），渲染逻辑统一在 Renderer
│       ├── EditorPanel/
│       │   ├── EditorPanel.h       # Hierarchy / Inspector / Stats / 后处理调试面板
│       │   └── DefaultDockLayout.h # DockSpace 默认布局预设（DockBuilder）
│       ├── Components/             # 组件系统
│       │   ├── Component.h / Component.cpp # 组件基类（生命周期钩子）
│       │   ├── Transform.h         # 变换（位置 / 欧拉角 / 缩放）
│       │   ├── CameraComponent.h   # 相机（透视投影 / 视图矩阵）
│       │   ├── LightComponent.h    # 光源组件
│       │   ├── Mesh.h / Mesh.cpp   # 网格（立方体 / 平面 / 球体程序化生成）
│       │   ├── MeshRenderer.h      # 网格渲染组件
│       │   └── Materials/          # 材质系统
│       │       ├── Material.h          # 材质基类
│       │       ├── BlinnPhongMaterial.h # Blinn-Phong 材质
│       │       └── PBRMaterial.h       # PBR 材质
│       ├── GameObjects/
│       │   ├── GameObject.h        # 游戏物体（父子层级 + 组件管理）
│       │   └── Model/              # Model.h / Model.cpp（assimp 模型加载）
│       ├── Light/
│       │   ├── LightData.h         # 光源数据结构
│       │   └── LightUBO.h          # 光源 UBO（std140 布局批量上传）
│       ├── Scene/
│       │   └── Scene.h             # 场景（物体管理 + 快捷创建）
│       ├── Shadow/
│       │   └── ShadowMap.h         # 阴影贴图（FBO + 深度纹理，保存/恢复视口）
│       └── vendor/                 # 第三方源码（glm / imgui / stb_image）
└── build/                          # CMake 构建输出目录（本地生成，不入版本控制）
```

---

## 环境要求

- 支持 OpenGL 4.2 的显卡驱动
- CMake ≥ 3.20（推荐；也可直接用 Visual Studio 打开 `.sln`）
- 平台与编译器：
  - **Windows**：Visual Studio 2022（含 **C++ 桌面开发** 工作负载，提供 `cl.exe`）
  - **Linux**：GCC ≥ 11 或 Clang ≥ 13，并通过包管理器安装 glfw / glew / assimp 开发包

---

## 构建

推荐使用 **CMake**，一次性 CMakeLists 可在 Windows / Linux / macOS 上通用；Windows 下也可以用 Visual Studio 直接打开 `.sln` 或在 VS Code 里按 `Ctrl+Shift+B` 跑任务。
**在终端中执行winget install Kitware.CMake获取CMake**

### 方式一：CMake（推荐，三平台通用）

#### Windows

```powershell
# 项目根目录 D:\OpenGL
cmake -S . -B build                       # ① 配置：生成 build\OpenGL.sln
cmake --build build --config Release      # ② 编译 Release
.\build\Release\OpenGL.exe                # ③ 运行（从任意目录都行）
```

- Debug：把 `--config Release` 换成 `--config Debug`，产物在 `build\Debug\`。
- 并行编译：`cmake --build build --config Release -j 8`。
- CMake 不在 PATH 里的话：`winget install Kitware.CMake` 或 `choco install cmake -y --installargs 'ADD_CMAKE_TO_PATH=System'`。

#### Linux

```bash
# Debian / Ubuntu：装依赖
sudo apt install -y build-essential cmake libglfw3-dev libglew-dev libassimp-dev

mkdir build && cd build
cmake ..
make -j$(nproc)
./OpenGL
```

> **WSL 2 下的常见问题**（真实 Linux 一般不会遇到）：
> - **GLEW + Wayland 不兼容**：WSLg 默认同时暴露 Wayland 和 X11；GLFW 会优先选 Wayland+EGL，而 GLEW 只支持 GLX，于是 `glewInit()` 返回 `GLEW_ERROR_NO_GLX_DISPLAY`。本项目在 Main.cpp 里已通过 `glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11)` 显式走 X11，需要 GLFW ≥ 3.4（Ubuntu 24.04 及以上默认满足）。

> **CMakeLists 的几个特性，减少后续维护负担**
> - 自动递归扫描 `OpenGL/Scripts/` 下所有 `.cpp` / `.h` / `.hpp`，**新增文件/文件夹无需修改 CMakeLists**；配合 `CONFIGURE_DEPENDS`，CMake 会在下次 build 时自动重扫文件树
> - **启动时自动 `chdir`**：生成一个 bootstrap 源文件在静态初始化期切 CWD 到 `OpenGL/Scripts/`，使 `../Resources/...` 这类相对路径生效；因此可从任意目录运行可执行文件
> - 平台适配：Windows 使用仓库内自带的预编译 `.lib`（MSVC `lib-vc2022`）；Linux / macOS 走 `find_package` 使用系统包管理器安装的库

### 方式二：Visual Studio（Windows）

1. 打开根目录 `OpenGL.sln`（或 `OpenGL/OpenGL.sln`）；
2. 选择 `x64` 平台，构建并运行。
3. 注意必须要使用 **Release** 而不是 Debug 进行编译（如图）![](./ReadmeImages/Release.png)

### 方式三：VS Code 一键构建（Windows，`Ctrl+Shift+B`）

项目在 `.vscode/tasks.json` 中配置了 MSVC 手动构建任务：

1. 打开工作区 `OpenGL`；（注意**一定**要进入 OpenGL 这个文件夹，保证工作区在正确的位置否则会编译失败）
2. 按 `Ctrl+Shift+B` 执行 **`C/C++: cl.exe 生成 OpenGL.exe`** 任务；
3. 任务通过 `cmd.exe /c` 先调用 `vcvarsall.bat x64` 再执行 `cl.exe`，不依赖终端持久环境；
4. 输出：`OpenGL/build/OpenGL.exe`。

> 注意：
> - **VS 安装路径自动探测**：任务不再硬编码 `vcvarsall.bat` 的绝对路径，而是通过 `vswhere`（`%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe`）定位本机最新安装且带有 C++ 工具的 VS，再调用其 `vcvarsall.bat`。因此**换机器 / 换 VS 版本 / 换安装盘符都不需要改 `tasks.json`**，只要机器装有 VS 的 C++ 桌面开发工作负载即可。
> - 修改 `tasks.json` 后需 **重载窗口**（`Ctrl+Shift+P` → Reload Window），否则会复用已损坏的任务终端。

---

## 使用说明

启动后程序会：

1. 创建 2560×1600 窗口并初始化 OpenGL 4.x 上下文；
2. 搭建场景：主相机 + 平面（Blinn-Phong）+ 通过 assimp 加载的 `KAZUHA.fbx` / `firefly.fbx` / `StarRail.obj` 模型 + 球和立方体 + 方向光 / 点光源；
3. 进入渲染主循环：每帧先执行阴影深度 Pass，随后把主渲染 Pass 渲染到 Scene 的离屏 FBO（采样阴影贴图、绘制光源 Billboard 图标），接着按 `EditorPanel::debugMode` 选择后处理分支 —— SSAO 走「计算 AO → 盒式模糊 + 合成 `scene * ao`」，SSDO 走「计算 AO + 间接光 → 盒式模糊 + 合成 `scene * ao + indirect`」，SSR 走「固定步长光线步进 → Fresnel 加权叠回场景」—— 最后用 `ImGui::Image` 显示到 Scene 面板，并叠加 Hierarchy / Inspector / Stats / 后处理调试面板。

**编辑器面板**

| 面板 | 内容 |
| --- | --- |
| Hierarchy | 树形展示所有根物体及其子物体；左键选中、右键 Delete |
| Inspector | 选中物体的 Name、Transform，以及各 Component 的可编辑参数 |
| Scene | 场景实时渲染结果（FBO 纹理），随面板大小自适应 |
| Stats | FPS、每帧耗时、MeshRenderer 数量 |
| PastProcessingDebugPanel | 调试视图切换（法线 / SSAO / 原场景 / 原场景+SSAO / SSDO / 原场景+SSDO / SSR / 原场景+SSR），以及 SSAO、SSDO 各自的半径 / 深度偏移 / 采样数 / 模糊半径与 SSR 的步长 / 步数 / 厚度 / 强度调节；右上角可关闭，可从 `Stats` 里的按钮重新打开 |

**相机操作**：按住鼠标右键进入自由视角（WASD 移动 + 鼠标转向），松开恢复。

**界面字体**：ImGui 默认字体（ProggyClean）不含 CJK 字形，因此在 `Main.cpp` 中用 `MergeMode` 合并了 `../Resources/Fonts/DROID SANS FALLBACK.TTF`，否则 Hierarchy 里的中文名会退化成 `???`（缺字形时 ImGui 会回退到 `'?'`）。

**默认场景参数**（可在 `Main.cpp` 中修改 / 取消注释）

- 相机：位置 `(0, 5, -7)`，旋转 `(-20°, 180°, 0°)`（朝 +Z 看向场景）
- 平面：`CreatePlane<BlinnPhongMaterial>("Plane", 20.0f, ...)`，位于原点
- 立方体：`CreateCube<BlinnPhongMaterial>("Cube", ...)`，位置 `(1, 2, 5)`，并每帧 `LookAt` 相机
- 球体：`CreateSphere<BlinnPhongMaterial>("Sphere", 48, ...)`，位置 `(-4, 2, 0)`
- 模型：`KazuhaRoot` `(0, 1, 3)` → `Kazuha`（`-90°, 180°, 0°` 资产轴向修正，每帧 `LookAt` 相机）；`FireflyRoot` `(2, 2, 0)` → `firefly`（`-90°, 180°, 0°`，缩放 0.1）；`StarRail`（缩放 0.1）; 
- 方向光：`CreateDirectionalLight(...)`，位置 `(-1, 5, -2)`，旋转 `(-120°, 0°, 0°)`
- 点光源：`CreatePointLight(...)`，位置 `(0, 5, 0)`

---

## 架构设计

```mermaid
graph TD
    Main[Main.cpp 入口] --> Scene[Scene 场景]
    Scene --> GO[GameObject]
    GO --> Transform[Transform 变换]
    GO --> Components[Component 组件列表]
    Components --> Camera[CameraComponent]
    Components --> MeshRenderer[MeshRenderer]
    Components --> LightComp[LightComponent]
    MeshRenderer --> Mesh[网格]
    MeshRenderer --> Material[材质: Blinn-Phong / PBR]
    Scene --> Renderer[Renderer 渲染器]
    Renderer --> Shader[Shader 着色器]
    Renderer --> VAO[VertexArray / VBO / IBO]
    LightComp --> LightUBO[LightUBO 光源 UBO]
    LightUBO --> Frag[片元着色器 LightBlock]
    Shader --> Frag
    Editor[EditorPanel 面板] --> Scene
    Editor --> Renderer
    Renderer --> FBO[FrameBuffer 离屏渲染]
    Renderer --> SSAO[SSAO / SSDO / SSR · Compute Shader]
    SSAO --> FBO
    FBO --> Image[ImGui::Image 显示到 Scene 面板]

    subgraph 着色器程序
        ShaderBase[ShaderBase 编译/链接/Uniform]
        ShaderBase --> GfxShader[Shader: VS+FS]
        ShaderBase --> CompShader[ComputeShader: CS + Dispatch]
    end
    Renderer -.-> GfxShader
    Renderer -.-> CompShader
```

### 核心要点

- **GameObject-Component**：`GameObject` 持有 `Transform` 与 `Component` 列表；`Component` 是抽象基类，通过 `OnAttach / OnUpdate / OnRender` 生命周期钩子与引擎交互；`AddComponent<T>` 使用 C++20 concept 约束确保 `T` 派生自 `Component`。
- **场景（Scene）**：以 `std::unique_ptr<GameObject>` 统一管理生命周期，通过原始指针暴露接口（注意在 `std::move` 前获取指针）。
- **材质与网格分离**：`MeshRenderer` 组合 `Mesh` + `Material`；`Mesh::CreateCube/Plane/Sphere` 程序化生成顶点数据。
- **多光源 UBO**：`LightUBO` 按 `std140` 布局分配 GPU 显存并绑定到 binding point 0；片元着色器 `LightBlock` 中 `Light lights[MAXLIGHTS]` 批量读取，支持方向光 / 点光源（点光源按距离平方衰减）。
- **Transform.h（旋转）**：底层用**四元数**存储；欧拉角只作为编辑层表示，构造顺序为 **ZXY**（与 Unity 一致），因此固有奇点落在 pitch（X）= ±90°。`GetEulerAngles()` 带 **Euler Hint** 缓存：四元数 → 欧拉角有多组等价解（周期解 ±360°k、翻转解 `(180−x, y+180, z+180)`），反解时挑选与上次编辑值最接近的一组，消除拖拽跨越 ±180° / 奇异点时的数值跳变。
- **FrameBuffer**：通用离屏帧缓冲（颜色 + 深度附件）。`Bind/Unbind` 会保存并恢复**此前绑定的 FBO 与视口**，因此阴影 Pass 嵌套在 Scene FBO 内也不会把渲染目标弄丢；`Resize` 按面板尺寸重建附件。Scene 面板与阴影贴图共用这套实现。
- **EditorPanel**：Header-only 的编辑器面板集合。Hierarchy 依据 `Transform::GetChildren()` 递归，只有根节点作为入口（避免重复绘制）；Inspector 用 `PushID(组件指针)` 保证同类型多组件不串 ID；选中指针失效时通过 `Scene::Contains()` 校验，避免悬空引用。
- **Billboard（公告牌）**：光源图标使用一个共用四边形 Mesh，通过 `lookDir`（相机 `-forward`）、`right`、`up` 叉乘构造始终朝向相机的旋转矩阵，实现贴图永远面对相机
- **阴影（Shadow Mapping + PCF）**：第一趟用 `shadowShader` 从光源视角把场景深度渲染到 `ShadowMap`（FBO + 深度纹理），主渲染时把片元世界坐标变换到光源空间（`u_LightVP`）采样阴影贴图并做 3×3 PCF；`currentDepth - bias > closestDepth` 即判定为阴影
- **着色器分层（ShaderBase / Shader / ComputeShader）**：`ShaderBase` 只负责编译、链接、`Bind` 与 `SetUniform*`；`Shader` 额外提供 VS+FS 两阶段链接，`ComputeShader` 额外提供 `Dispatch`。这样图形程序与计算程序共享一套 uniform 代码，又不会相互误用（compute program 不能 draw，图形 program 不能 dispatch）
- **SSAO（Compute Shader，仅用深度）**：
  - **重建位置**：像素 → uv → NDC → 乘 `u_InvProj` 后**除以 w** 得到视空间坐标（齐次坐标的尺度不变性：`v = v'/v'_w`），对透视 / 正交相机通用
  - **重建法线**：取上下左右四个邻居的视空间位置做差分，`N = normalize(cross(dx, dy))`；取邻居时优先选择深度差更小的一侧，避免把背景点拉进切向量
  - **构造 TBN**：`dx` 已由 `N = cross(dx,dy)` 保证位于切平面内，直接 `T = normalize(dx)`、`B = cross(N, T)`；因 AO 半球绕 N 旋转对称，`T` 的选取是任意的
  - **半球采样**：单位半球上**让 z 均匀分布**（阿基米德球带面积定理），`r = √(1-z²)`、方位角由 PCG 哈希逐像素随机；再经 TBN 变换到视空间
  - **遮挡判定**：采样点投回屏幕取该像素真实视空间深度，`rangeCheck` 按深度差衰减（避免采到另一个物体），`bias` 抑制自遮挡
  - **资源与职责分离**：`SSAO` 类只持有 AO / Blur 两张纹理与可调参数，所有 GL 调用（image 绑定 / dispatch / barrier）都在 `Renderer::RenderSSAOPass` 与 `RenderSSAOBlurPass` 里
  - **盒式模糊（性能关键）**：AO 是低频信号，「用采样数换噪声」不如「用模糊换噪声」。同场景实测：**1024 次采样 + 无模糊 ≈ 38 FPS**，**32 次采样 + 11×11 盒式模糊 ≈ 165 FPS**（已跑满垂直同步），两者观感几乎一致，**后者快约 5 倍**
  - **为什么必须 ping-pong**：模糊的输入是 AO 纹理、输出是另一张 `BlurFBO`。若读写同一张纹理，compute 分批调度会读到「已经被模糊过一遍」的值，表现为周期性横条 / 黑线（in-place blur 的经典陷阱）
- **SSDO（在 SSAO 骨架上多累加一路间接光）**：
  - **与 SSAO 的算法差别只有一处**：采样循环里多一个累加器 `indirect`，只在「被遮挡」那一支累加间接光
  - **为什么取遮挡面的颜色**：`sampleZ < sceneZ` 表示采样点钻到了几何背后 → 沿 ω 方向被那个面挡住了；采样点与遮挡面在相机射线上几乎重合，所以该像素的颜色 ≈ 沿 ω 方向的入射辐射度 → color bleeding 的来源。反过来，若在「未遮挡」分支里读像素，读到的是相机射线上的第一个表面（通常就是自己），直接累加只会整体泛白，不会有彩溢效果(ColorBleeding)
  - **打包与格式**：`rgb = 间接光`、`a = AO` 写进同一张 `GL_RGBA16F`，模糊 Pass 对整个 `vec4` 一起卷积；因为 `layout(rgba16f)` 的格式限定符必须与 `glBindImageTexture` 的内部格式匹配（normalized 与 float 是不同格式类），SSDO 的模糊着色器目前与 SSAO 的分开写
  - **合成**：`scene * ao + indirect`（`indirect` 为 0 时正好退化成 SSAO 的 `scene * ao`）
- **SSR（固定步长光线步进）**：
  - **反射方向**：视空间里相机在原点，`V = normalize(P)` 是「相机 → 表面」的入射方向，`reflect(V, N)` 就是反射方向（`reflect` 要求入射方向指向表面）
  - **命中判定**：`penetration = sceneZ - pos.z`；相机看向 `-z`、越近 z 越大，所以 `penetration > 0` 表示射线点已经跑到可见表面**背后** → 穿过去了
  - **为什么需要厚度阈值**：深度缓冲只存最靠前的表面，「射线点在表面背后」不等于「射线穿过了那个表面」—— 它可能只是从那个物体背后的空气中飞过（像素被前景挡住）。所以假装表面向后再延伸 `Thickness` 厚：`0 < penetration < Thickness` 才算真的钻进物体内部。经验取值 `1.5~2 × Step`（固定步长最坏的误差就是「一步」）
  - **步长 / 步数 / 厚度三者互相制约**：射程 = `Step × StepCount`；厚度太小 → 命中变成「抽奖」→ 周期性条纹（实测：`Step=0.1 / StepCount=10 / Thickness=0.01` 时满屏条纹，而且射程只有 1 米）。经验值：`Step 0.15~0.25`、`StepCount 48~64`、`Thickness ≈ 2×Step`
  - **Fresnel 是分水岭**：`F = 0.04 + 0.96(1-N·V)^5`。不加 → 全屏每个像素都像镜子；加了 → 正对相机几乎无反射，只有掠射角（远处地面、墙面边缘）亮起来，画面立刻像样了
  - **已知不足**：屏幕空间只能反射「屏幕内、且朝向相机的表面」；没有材质信息（后续用 MRT 输出 reflectivity / roughness）；固定步长命中位置量化成台阶，需要二分细化
- **模型加载**：`Model` 递归处理 assimp 节点树，每个子网格生成一个 `GameObject` + `MeshRenderer`；贴图路径拼接模型目录解决相对路径 / 中文路径导致的加载失败

### 着色器

- **BlinnPhongShaders / vert.shader**（`#version 420`）：模型 → 世界 → 视图 → 裁剪坐标变换，法线经转置逆矩阵变换，输出世界坐标 / 法线 / UV。
- **BlinnPhongShaders / frag.shader**（`#version 420`）：Blinn-Phong 光照模型（环境光 + 漫反射 + 高光），支持最多 16 个光源的 UBO 循环计算，并集成阴影采样（`CaculateShadow`）。
- **GizmoShaders**：光源图标（Billboard）着色器，绘制始终面向相机的光源标记四边形。
- **ShadowShaders / shadow_vert.shader**：阴影深度 Pass 顶点着色器，`gl_Position = u_LightProj * u_LightView * u_Model * vec4(position, 1.0)`，把顶点变换到光源裁剪空间。
- **ShadowShaders / shadow_frag.shader**：阴影深度 Pass 片元着色器（深度已由硬件自动写入，无需额外输出）。
- **PostProcessing/SSAOShaders / ssao_comp.shader**（`#version 430 core`）：SSAO 计算着色器。`layout(local_size_x=16, local_size_y=16)` 按像素派发，`layout(rgba8, binding=0) writeonly uniform image2D u_AOImage` 作为输出图像；内部完成反投影、法线重建、TBN 构造、半球采样、`rangeCheck` 与 `bias`，并由 `u_DebugMode` 切换输出（法线 / AO / 原场景 / 原场景+AO）。
- **PostProcessing/SSAOShaders / ssao_blur_comp.shader**（`#version 430 core`）：AO 模糊 + 合成。对 `u_SSAO` 做 `(2*u_BlurRadius+1)²` 的盒状卷积（越界采样用 `clamp` 到边缘），再把结果乘到 `u_Color`（sceneFBO 颜色）上写入 `u_OutImage`；输入与输出分属两张纹理，避免读写别名。
- **PostProcessing/SSDOShaders / ssdo_comp.shader**（`#version 430 core`）：SSDO 计算着色器，`layout(rgba16f, binding=0)` 输出。前半段（反投影 / 法线重建 / TBN / 半球采样 / `rangeCheck`）与 SSAO 完全一致；采样循环里额外维护 `indirect`，被遮挡时累加 `texture(u_Color, uv).rgb * NdotL * atten`，最后写 `vec4(indirectColor, ao)`（间接光在 RGB、AO 在 Alpha）。
- **PostProcessing/SSDOShaders / ssdo_blur_comp.shader**（`#version 430 core`）：SSDO 模糊 + 合成。对 `u_SSDO` 的**整个 `vec4`** 做 `(2*u_BlurRadius+1)²` 盒式卷积（AO 与间接光一起平滑）；`u_DebugMode == 4` 输出模糊后的原始数据，`== 5` 输出 `scene * ao + indirect` 的合成结果。
- **PostProcessing/SSRShaders / ssr_comp.shader**（`#version 430 core`）：SSR 计算着色器，`layout(rgba16f, binding=0)` 输出。重建视空间位置与法线（与 SSAO 同一套）→ `reflect` 得到反射射线 → 固定步长 `u_StepCount` 次前进，每步投影回屏幕、比较视空间深度，`0 < penetration < u_Thickness` 判定命中 → 命中则取该像素颜色；最后乘 Schlick Fresnel 与 `u_Strength` 叠回原场景。`u_DebugMode == 6` 输出纯反射，`== 7` 输出合成结果。

---

## API 文档（Doxygen）

所有非 `vendor/` 源码（共 45 个 `.h` / `.cpp`）都已按 Doxygen 规范添加 `///` 三斜杠注释（`@file` / `@brief` / `@param` / `@return` / `///<`），由仓库根目录的 `Doxyfile` 生成 HTML 文档。

```powershell
winget install Doxygen.Doxygen     # 只需装一次

doxygen Doxyfile                   # 在仓库根目录执行，输出到 docs/doxygen/html/
start docs/doxygen/html/index.html # 用浏览器打开（Linux: xdg-open）
```

- 生成内容：类继承关系图、文件/类/成员列表、函数参数说明、带语法高亮的源码浏览（`SOURCE_BROWSER = YES`）。
- 配置要点：`INPUT` 为 `OpenGL/Scripts` + `README.md`（README 直接作为文档首页），`EXCLUDE` 排除 `vendor/`、`build/`、`x64/`；`EXTRACT_ALL / PRIVATE / STATIC = YES`，即使漏写注释的符号也会被收录。
- 生成的 HTML 体积较大（约 500 个文件 / 3.8 MB），**不入版本控制**（已在 `.gitignore` 中忽略 `docs/doxygen/`）；拉取仓库后重新跑一次 `doxygen Doxyfile` 即可。

### 在线文档（GitHub Pages）

不想在本地装 Doxygen 也可以直接看：

**https://Mapleleaf-a.github.io/OpenGL/**

- 由 `.github/workflows/doxygen.yml` 自动构建：每次 push 到 `master`（或在 Actions 页面手动 `Run workflow`）时，云端会安装 `doxygen` + `graphviz`、执行 `doxygen Doxyfile`，再把 `docs/doxygen/html` 发布到 GitHub Pages。
- 因为是每次现生成，**文档不会过期**，且主分支里不带任何 HTML 产物。
- 首次使用需在仓库页面点一次：`Settings → Pages → Build and deployment → Source` 选 **GitHub Actions**。

---

## 版本控制说明

- `.vscode/`（`tasks.json` / `launch.json` / `c_cpp_properties.json`）为**项目级共享配置，随仓库提交**。仓库 `.gitignore` 已用 `!.vscode/` 覆盖全局忽略。
- **`docs/doxygen/`（Doxygen 生成的 HTML）不入版本控制**，由 `Doxyfile` 现场生成；文档源就是带 `///` 注释的源码本身。
- 构建产物（`build/`、`OpenGL/build/`、`*.obj`、`*.exe`、`*.pdb` 等）与 VS 用户文件（`*.user`、`*.suo` 等）已忽略。

---

## 待办 / 扩展方向

- [x] 阴影映射（Shadow Mapping）
- [x] 纹理贴图接入（`Texture` 类已封装，`Main.cpp` 中留有示例）
- [x] 相机自由飞行控制（WASD + 鼠标）
- [x] 完成对ImGUI各窗口排布的预设
- [x] 完成各Component在Inspector里的自绘制
- [ ] ImGuizmo 平移 / 旋转 / 缩放 Gizmo（旋转用轴角增量，绕开欧拉编辑的固有奇点）
- [x] SSAO
  - [x] SSAO 的 Blur Pass（消除采样噪点）
- [x] SSDO（最简版：被遮挡方向取色的 color bleeding）
  - [x] SSDO 的 Blur + 合成 Pass（`scene * ao + indirect`）
- [x] SSR（固定步长 Ray Marching + 菲涅尔）
  - [ ] SSR 材质 mask（MRT 输出 reflectivity / roughness，避免全屏都是镜子）
  - [ ] Hi-Z加速步进
- [ ] RSM
- [ ] 法线贴图 / 环境贴图（IBL）
- [ ] PBR 材质完善（`PBRMaterial.h` 已有基类）

bugs:
- [ ] 修复方向光阴影和光源位置有关的问题（正确应为无关）(修复思路应该是LightComponent的GetLightViewMatrix的pos应该为相机视锥最小包围球的球心)
- [ ] 叶片等贴图uv超出时不应该用延展最后一个边界像素
- [x] 修复Hierarchy的？？问题（可能是中文乱码）

---

## 许可证

第三方库（GLFW、GLEW、assimp、glm、Dear ImGui、stb_image）版权归其各自作者所有，模型与纹理资源版权归原作者所有。
