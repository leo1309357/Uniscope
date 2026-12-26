
![title.png](title.png)
![GitHub Stars](https://img.shields.io/github/stars/leo1309357/Uniscope?style=social) [![Discord Profile](https://img.shields.io/badge/Discord-5865F2?style=flat&logo=discord&logoColor=white)](https://discord.com/users/leo1309357.)

# Uniscope-2D

**2D 游戏引擎** —— 一套以 C++17 编写、面向 2D 游戏兼视觉小说 / 叙事演出的一体化引擎。

Uniscope-2D 把图形渲染层（gfx）、平台抽象层（PAL）、2D 设备层、骨骼动画、2D 物理、光照阴影、`.cdlg` 对话脚本运行时、`.pv` 演出时间线运行时与多语言本地化整合为引擎静态库 `uniscope-2d`，ComplexUI 控件框架作为独立静态库 `complexui` 随附（只链接引擎）。所需第三方库以源码形式 vendored 在 `3rdParty/` 下，开箱即可独立构建。

- 版本：**0.1.1**（以 [CMakeLists.txt](CMakeLists.txt) 中 `project(VERSION ...)` 为准）
- 语言标准：**C++17**（CMake ≥ 3.15）
- 桌面后端：**GLFW 3.4 + OpenGL 3.3 Core Profile**（Windows / Linux / macOS）
- 移动后端：**Android NDK + EGL / OpenGL ES 3.0**（`native_app_glue` 生命周期、APK 资源、logcat）
- 许可证：**MIT**（见 [LICENSE](LICENSE)）

---

## 目录

- [特性概览](#特性概览)
- [第三方依赖](#第三方依赖)
- [目录结构](#目录结构)
- [架构总览](#架构总览)
- [构建说明](#构建说明)
- [快速上手](#快速上手)
- [脚本格式速览](#脚本格式速览)
- [模块文档索引](#模块文档索引)
- [渲染与材质系统](#渲染与材质系统)
- [动画系统](#动画系统)
- [物理系统](#物理系统)
- [UI 框架（ComplexUI）](#ui-框架complexui)
- [命令行工具](#命令行工具)
- [自检程序](#自检程序)
- [安装与集成](#安装与集成)
- [平台支持](#平台支持)
- [许可证与说明](#许可证与说明)

---

## 特性概览

### 渲染与图形

- **批量 2D 渲染器**：矩形批、精灵批（含旋转 / 镜像 / 剪切）、SDF 文本批，按纹理、混合模式、字体、目标等自动断批，并输出 `RenderMetrics` 绘制统计。
- **SDF 字体系统**：数据驱动的字体清单（运行时资源根下的 `fonts/fonts.tsv`）与内置默认字体路径；Latin / 中文 / 日文三套文字脚本 × Body / Emphasis / Display / Mono / Spare 五种字重角色（公共枚举见 `uniscope/d2/FontTypes.h`），逐字形回退链，内容驱动的 CJK 图集烘焙，支持运行时懒加载字形；字形光栅化由 vendored 的 stb_truetype 完成。
- **材质与光照**：11 种精灵材质分类（无光照、水面、植被、矿物、自发光、织物、建筑立面、角色哑光 / 织物 / 金属等），逐精灵材质参数、材质遮罩、法线贴图、世界空间细节贴图阵列、地表过渡与积雪。
- **光影系统**：环境光 / 方向光（太阳 / 月亮）/ 点光源，屏幕空间阴影贴图（太阳投影 + 硬接触阴影）、阴影模糊、2D 高度场 AO、次表面散射、雾 / 局部雾团、暗角、动态分辨率（双三次放大）、MSAA 离屏目标与色调映射。
- **后处理与氛围**：背景模糊、电影感背景、主菜单背景、白场过曝、动态分辨率放大等内置着色器（GLSL 330，共 26 个着色器文件）。
- **质量分级**：Low / Medium / High / Ultra 四档预设，统一控制着色器效果标量、三线性过滤、各向异性、阴影分辨率与放大算法；支持持续掉帧时自动降档。
- **离屏渲染目标**：`RenderTarget` 支持 RGBA8 / R8、MSAA 多重采样与 resolve，`RenderPass` 封装到屏幕 / 到目标的绘制流程。
- **公共几何与文本词汇**：`uniscope/d2/Geometry.h`（`Vec2`、`Rect`、clamp）、`TextTypes.h`（`TextAlign`、`TextMetrics`）等无玩法含义的基础类型由引擎提供，宿主可直接别名使用。

### 引擎与脚本

- **引擎门面 `Engine`**：按正确顺序拥有平台、GL 设备、脚本库 / 运行时与 UI 栈，提供 `initialize / step / present / run`，宿主既可使用托管主循环，也可自行驱动帧。
- **`.cdlg` 对话脚本**：节点图式对话，支持说话人、台词、选项分支、跳转、标志位、信号、表情立绘（头像表裁剪 / 缩放 / 左右侧），文本支持 `@key` 本地化键与自动派生键。
- **`.pv` 演出时间线**：顺序式镜头脚本，支持镜头运动、跟随玩家、时间 / 天气、信箱条、淡入淡出、旁白 / 台词卡片、定时等待、分支、标志位、对话交接、音乐 / 音效、白场等；运行时只发射抽象事件，由宿主决定表现。
- **脚本联动**：`ScriptRuntime` 自动处理 PV 时间线与 CDLG 对话之间的交接（时间线挂起在 `InDialogue`，对话结束后释放），对话中设置的标志位立即对后续 PV 分支可见；缺失对话不会卡死时间线。
- **多语言本地化**：内置简体中文（源语言）/ English / 日本語三列 TSV 表，缺失翻译回退源语言，`epoch` 版本号支持缓存失效，`allTexts()` 供字体烘焙覆盖全部文案。
- **UI 挂载栈 `UiStack`**：引擎拥有帧顺序与分层（Background → Chrome → Content → Interactive → Overlay → Modal → Tooltip），屏幕实现 `layout / update / draw` 三个虚函数即可接入，引擎不依赖任何具体 UI 框架。

### 游戏性模块

- **2D 物理世界**：静态 / 运动学 / 动态刚体，圆 / 胶囊 / 盒 / 多边形 / 线段碰撞形状，距离 / 旋转关节，传感器与扫掠传感器，碰撞过滤组，CCD 高速连续碰撞，接触 / 触发 / 冲击 / 关节事件，射线 / 形状 / 重叠查询，原点平移，60Hz 固定步长 + 120Hz 子步长时钟，`move_and_slide` 角色控制器与 `PhysicalObject` 可复用预设。
- **2D 骨骼动画**：`Skeleton2D` 正向运动学、关键帧剪辑（Step / Linear / Smooth 曲线）、`AnimationPlayer2D` 交叉淡入淡出、状态 × 视角剪辑池 `RigClipSet2D`、人形骨架构建器与比例表、图集 / 附件 / 覆盖层、弹簧次级链（马尾 / 披风 / 耳饰）、程序化倒地剪辑与事件时间线。
- **音频抽象层**：平台无关的 `IAudioDevice` 接口（一次性音效、流式音乐声道、播放 / 暂停 / 跳转 / 输出设备选择、环境循环、音量分组），后端由宿主工程实现。

### UI 框架（ComplexUI）

- **声明式组件树** `CxComponent` + 容器（栈 / 网格 / 滚动 / 覆盖 / 槽位 / 窗口）。
- **约束式布局引擎**、锚点布局、响应式布局、视口与 UI 缩放。
- **碰撞形状、命中测试树、裁剪区域**；指针 / 焦点 / 模态捕获 / 气泡提示输入系统。
- **淡入 / 脉冲 / 滑动等视觉效应器**，主题系统（12 套调色板），富文本 / 自动换行 / 滚动文本。
- **40+ 现成控件**：按钮、按钮组、复选框、单选、滑块、下拉框、文本框、标签页、菜单列表、面板、进度条、分隔线、超链接、图片、主菜单标题 / 副标题、设置行、键位绑定行、存档浏览 / 编辑 / 删除面板、BGM 播放器、更新日志面板、暂停菜单、加载时钟动画、HUD 绘制与布局等。
- **宿主契约解耦**：输入帧、设置存储、存档仓库、本地化表、渲染器与音乐播放器全部通过指针 / 接口注入，引擎不命名任何宿主类型（详见 [UI 框架章节](#ui-框架complexui)）。

---

## 第三方依赖

引擎所需的第三方库以**源码 / 头文件形式 vendored 在 `3rdParty/`**，由 CMake 从源码构建；FFmpeg 以 **LGPL 预编译动态库**形式随附，仅用于可选视频模块（动态链接，可替换，可通过 `UNISCOPE2D_ENABLE_VIDEO=OFF` 关闭）：

| 依赖 | 形态 | 用途 |
| --- | --- | --- |
| **GLAD** | `GLAD/src/glad.c` + `GLAD/include/glad/glad.h` | OpenGL 函数加载器 |
| **GLFW 3.4.0** | `glfw-3.4/` 源码树（docs / tests / examples 已裁剪） | 桌面窗口与输入 |
| **stb** | `stb/include/stb/stb_image.h`、`stb_image.c`、`stb_truetype.h` | 图像解码、SDF 字体光栅化 |
| **FFmpeg 8.1 (LGPL v3)** | `ffmpeg/`：公共头文件 + Windows x64/x86 DLL/导入库 + Android arm64-v8a/x86_64 `.so` | 视频播放 `uniscope::video::VideoPlayer`（RGBA 帧与 PCM 音频解码）；来源、许可与替换说明见 [3rdParty/ffmpeg/README.md](3rdParty/ffmpeg/README.md) |

> **OpenAL Soft / mpg123 不是引擎依赖**：它们属于宿主的音频后端，因此没有 vendored 在此；引擎只提供 `uniscope::audio::IAudioDevice` 抽象接口。

依赖解析优先级（见 [构建说明](#构建说明)）：**父工程已定义的 CMake 目标 → 引擎本地 `3rdParty/` → 仓库级 `../../3rdParty` → `find_package`**。

---

## 目录结构

```text
Uniscope/
├── CMakeLists.txt            # 构建脚本：uniscope-2d / physics / complexui / tools / tests
├── LICENSE                   # MIT 许可证
├── README.md                 # 本文档
├── title.png                 # README 标题图
├── 3rdParty/                 # 第三方依赖
│   ├── GLAD/                 # glad.c + include/glad/glad.h
│   ├── glfw-3.4/             # GLFW 3.4 源码树（docs/tests/examples 已裁剪）
│   ├── stb/                  # stb_image.h/.c、stb_truetype.h
│   └── ffmpeg/               # FFmpeg 8.1 LGPL 动态库 + 头文件 + 许可证（见其 README.md）
├── include/                  # 公共头文件（安装时导出）
│   ├── uniscope/
│   │   ├── gfx/              # 公开图形/动画头：Renderer2D / Texture2D / Shader* / Rig2D / RigAtlas2D / GpuTimerQuery
│   │   ├── pal/              # 平台抽象：Platform / Window / Input / Clock / Log / Assets / Paths / Display
│   │   ├── d2/               # 2D 引擎公共 API
│   │   │   ├── Device.h / DeviceConfig.h / Context2D.h
│   │   │   ├── Geometry.h / TextTypes.h / FontTypes.h   # 公共几何 / 文本 / 字体词汇
│   │   │   ├── RenderTarget.h / RenderPass.h / GlResourceContext.h
│   │   │   ├── SceneObject2D.h / Object.h / SurfaceObject2D.h
│   │   │   ├── LightSource2D.h / ShadowCaster.h / Material2D.h
│   │   │   ├── Skeleton.h / AnimationClip.h / AnimationPlayer.h
│   │   │   ├── Rig*.h / SecondaryChain2D.h / HumanoidCollapse2D.h / Timeline.h
│   │   │   ├── RenderMetrics.h / Types.h / AssetPaths.h
│   │   │   └── physics/      # PhysicsWorld.h / PhysicalObject.h
│   │   ├── engine/           # 引擎门面：Engine / Scripting / UiStack / Localization
│   │   ├── audio/            # IAudioDevice 音频抽象接口
│   │   └── video/            # VideoPlayer 视频播放（FFmpeg 动态库后端 / 无依赖桩）
│   ├── cdlg/                 # .cdlg 对话运行时：Parser / Database / Session / Types / Localization
│   └── pv/                   # .pv 演出时间线运行时：Parser / Database / Session / Types
├── src/                      # 实现源码（内部头文件不安装）
│   ├── gfx/                  # Renderer2D、Texture2D(Array)、SdfFont、FontRegistry、ShaderProgram、GlCompat…
│   ├── pal/                  # glfw/ 桌面后端、android/ 后端、common/ 公共实现
│   ├── video/                # VideoPlayer（FFmpeg 解复用/解码/swscale/swresample + 帧排队）
│   ├── platform/             # GlSurface
│   ├── render/               # RenderTarget / RenderPass 实现
│   ├── lighting/             # ShadowCaster 实现
│   ├── animation/           # Rig2D、RigAtlas2D、骨架构建、次级链、倒塌、剪辑播放器…
│   ├── physics/              # PhysicsWorld、Collision、AabbTree、PhysicalObject
│   ├── anomaly/              # AnomalyField / AnomalyGrade 实现
│   ├── cdlg/  pv/            # 脚本解析器与会话实现
│   ├── engine/               # Engine / Scripting / UiStack / Localization 实现
│   ├── core/                 # AssetPaths
│   └── ui/complexui/         # ComplexUI 控件框架（契约头 + components/ containers/ layout/ input/ …）
├── shaders/                  # GLSL 330 着色器（构建后复制到可执行文件旁）
│   ├── lib/                  # common.glsl / character_material.glsl
│   └── *.vert / *.frag
├── tests/                    # 5 个自检程序（见[自检程序](#自检程序)）
└── tools/                    # cdlg-cli / pv-cli
```

---

## 架构总览

引擎由下至上分为五层，层间依赖单向；ComplexUI 位于引擎之上，只链接引擎：

```text
┌──────────────────────────────────────────────────────────────┐
│  宿主应用 / 游戏                                               │
│  世界绘制、输入帧、音频后端、存档、设置、ComplexUI 屏幕          │
│  （在自有类型上实现 CxInput / ICxSettings / ICxSaveRepository…）│
├──────────────────────────────────────────────────────────────┤
│  complexui 控件框架  CxContext · 组件树 · 布局 · 控件 · 契约接口 │
├──────────────────────────────────────────────────────────────┤
│  engine 门面层   Engine · ScriptLibrary/Runtime · UiStack · Localization │
├──────────────────────────────────────────────────────────────┤
│  脚本运行时      cdlg（对话图）  ·  pv（演出时间线）             │
│  游戏性模块      physics · animation · anomaly · lighting       │
├──────────────────────────────────────────────────────────────┤
│  2D 设备 / 渲染层  Device · Context2D · Renderer2D · RenderTarget │
│                   字体 / 纹理 / 着色器 / 材质 / 阴影 / 后处理     │
├──────────────────────────────────────────────────────────────┤
│  PAL 平台抽象层  IPlatform · IWindow · IClock · ILogSink ·      │
│                  IAssetSource · IPathProvider · IDisplayEnumerator │
│  后端：GLFW/OpenGL3.3（桌面） · Android EGL/GLES3（移动）         │
└──────────────────────────────────────────────────────────────┘
```

**一帧的执行顺序**（`Engine::run` / `step` + `present`）：

1. 轮询“玩家确认”边沿信号（`advance`，由宿主提供，引擎不拥有输入队列）；
2. `device->beginFrame()`；
3. `Engine::step()`：推进时钟 → `ScriptRuntime::update()`（PV/CDLG 脚本）→ `UiStack::layoutAll/updateAll`；
4. 宿主回调 `drawWorld(FrameInfo)` 绘制游戏世界（可通过 `engine.context()` 或 `engine.device()->renderer()` 提交绘制）；
5. `Engine::present()`：按层序绘制 UI 栈 → `endFrame()` → 交换缓冲区。

> 输入、场景与控件树刻意不在 `Engine` 内：`d2::Device` 只拥有 GL 表面而非输入队列；需要触摸 / IME / 手柄时宿主通过 `platform()->createWindow()` 自建 `pal::IWindow`。引擎只把脚本所需的“玩家确认”边沿交给宿主。

### CMake 目标

| 目标 | 别名 | 说明 |
| --- | --- | --- |
| `uniscope-2d`（静态库） | `Uniscope::Uniscope2D` | 引擎本体：gfx、platform、pal、render、lighting、animation、anomaly、physics、cdlg/pv 运行时与 engine 门面；PUBLIC 链接 `uniscope-2d-physics`、`glad`，PRIVATE 链接 `stb_image`、`Threads::Threads`；Android 下 PUBLIC 链接 `EGL GLESv3 android log`，桌面链接 `glfw` |
| `uniscope-2d-physics`（静态库） | — | 2D 物理世界，可单独使用；被 `uniscope-2d` PUBLIC 链接 |
| `complexui`（静态库） | `Uniscope::ComplexUI` | 控件框架，PUBLIC 链接 `uniscope-2d`；PUBLIC 包含目录 `src/ui`（以 `complexui/...` 包含头文件）；**只依赖引擎与契约接口** |
| `glad` / `stb_image` / `glfw` | — | 由 CMake 从 `3rdParty/` 源码构建（父工程已定义同名目标时直接复用） |
| `cdlg-cli` / `pv-cli` | — | 脚本命令行工具（可关闭） |
| `Uniscope2D-Physics` / `-Smoke` / `-Anomaly` / `-Scripts` | — | 自检可执行程序（可关闭） |

---

## 构建说明

### 环境要求

- **CMake ≥ 3.15**，支持 C++17 的编译器（MSVC / GCC / Clang）。
- 桌面：**OpenGL 3.3 Core Profile**（GLFW 已 vendored，无需系统安装 GLFW；macOS 自动启用 forward-compat）。
- Android：**Android NDK**（`native_app_glue` 头文件、EGL、GLESv3、log）。
- 第三方库（GLAD / GLFW / stb）已随仓库提供，**桌面独立构建无需网络或额外检出**。

### 独立构建（开箱即用）

在本仓库根目录执行：

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

若引擎作为宿主工程的子目录（如 `third_party/Uniscope`），等价写法为：

```sh
cmake -S libs/uniscope-2d -B build/uniscope -DCMAKE_BUILD_TYPE=Release
cmake --build build/uniscope
```

### 依赖解析优先级

CMake 按以下顺序解析第三方依赖（`CMakeLists.txt` 中 `if(NOT TARGET ...)` 守卫）：

1. **父工程已定义的目标**：若父工程在 `add_subdirectory` 之前已创建 `glad`、`stb_image`、`glfw` 目标，引擎直接复用，不重复构建；
2. **引擎本地 `3rdParty/`**：`${CMAKE_CURRENT_SOURCE_DIR}/3rdParty` 存在时，从源码构建：
   - `glad`：编译 `3rdParty/GLAD/src/glad.c`，包含 `3rdParty/GLAD/include`；
   - `stb_image`：优先直接编译 `stb/include/stb/stb_image.c`，否则在构建目录生成带 `STB_IMAGE_IMPLEMENTATION` 的包装源文件；
   - `glfw`（仅桌面、且无现成 `glfw` 目标时）：`add_subdirectory(3rdParty/glfw-3.4)`，关闭 docs / tests / examples / install；
3. **仓库级 `../../3rdParty`**：引擎作为宿主工程的子目录时，回退到宿主根目录的共享 `3rdParty/`；
4. **`find_package`**：以上均不可用时回退到 `find_package(glad CONFIG)`、`find_package(stb_image CONFIG)`、`find_package(glfw3 CONFIG)`。

### 作为宿主工程的硬性前置依赖集成

```cmake
# 父工程 CMakeLists.txt
add_subdirectory(third_party/Uniscope)   # 宿主必须提供该目录，否则配置失败

target_link_libraries(my_game PRIVATE uniscope-2d)
# 也可以用命名空间别名：
# target_link_libraries(my_game PRIVATE Uniscope::Uniscope2D Uniscope::ComplexUI)
```

父工程既可以自行提供 `glad` / `glfw` / `stb_image` 目标，也可以让引擎使用自带的 `3rdParty/` 或树内 `../../3rdParty/`。

### CMake 选项

| 选项 | 默认 | 说明 |
| --- | --- | --- |
| `CDLG_BUILD_TOOLS` | `ON` | 构建 `cdlg-cli` |
| `PV_BUILD_TOOLS` | `ON` | 构建 `pv-cli` |
| `UNISCOPE2D_BUILD_TESTS` | `ON` | 构建自检程序（全部 5 个通用程序（含 `Uniscope2D-Surface`）+ 找到 FFmpeg 时的 `Uniscope2D-Video`） |
| `UNISCOPE2D_ENABLE_VIDEO` | `ON` | 启用 FFmpeg 视频模块；`OFF` 或缺少动态库时编译为无视频支持的桩 |
| `UNISCOPE2D_ASSET_NAMESPACE` | 未设置 | 资源命名空间，用于展开字体清单中的 `@asset_namespace@` 占位符（编译期宏）；未设置时默认为 `uniscope`；宿主工程在引入本库前设置自己的命名空间 |

Android 构建时 CMake 自动选择 `src/pal/android/AndroidPlatform.cpp` 并链接 `EGL GLESv3 android log`，同时加入 NDK 的 `native_app_glue` 头目录；其他平台选择 `src/pal/glfw/GlfwPlatform.cpp` 并链接 `glfw`。

---

## 快速上手

### 1. 最小渲染：创建设备并绘制矩形

来自 `tests/SmokeTest.cpp` 的最小示例（无窗口可见模式也可初始化 GL 上下文）：

```cpp
#include "uniscope/d2/Device.h"
#include "uniscope/d2/DeviceConfig.h"

int main() {
    uniscope::d2::DeviceConfig config;
    config.title = "Uniscope2D-Smoke";
    config.width = 960;
    config.height = 540;
    config.visible = false;
    config.assetRoot = "./";          // 指向引擎资源根（其下应有 shaders/ 目录）

    uniscope::d2::Device device(config);
    if (!device.valid()) return 1;

    const float aspect = device.framebufferAspect();
    device.beginFrame();
    device.context().beginRectBatch(aspect);
    device.context().drawRect(0.0f, 0.0f, 0.4f, 0.25f, aspect, 0.2f, 0.6f, 0.9f);
    device.context().drawRectAlpha(0.3f, -0.2f, 0.2f, 0.1f, aspect, 0.9f, 0.4f, 0.2f, 0.7f);
    device.context().flushRectBatch();
    device.endFrame();
    device.present();
    return 0;
}
```

`Context2D` 提供最薄的矩形绘制 API；完整的精灵 / 文本 / 材质 / 光照接口通过 `device.renderer()`（`uniscope::d2::Renderer2D`，公开头为 `uniscope/gfx/Renderer2D.h`）调用。

### 2. 引擎门面 + 脚本主循环

```cpp
#include "uniscope/engine/UniscopeEngine.h"

int main() {
    using namespace uniscope;

    engine::Engine engine;
    engine::EngineOptions options;
    options.platform.appName = "MyGame";
    options.platform.organization = "MyOrg";
    options.device.title = "MyGame";
    options.device.width = 1280;
    options.device.height = 720;

    std::string error;
    if (!engine.initialize(options, &error)) {
        // error 中携带失败原因；引擎保持关闭，可再次 initialize 重试
        return 1;
    }

    // 一次性加载目录下所有 .cdlg / .pv（解析失败的文件记入 report.errors，不中断其他文件）
    auto report = engine.library().loadDirectory("content/scripts");
    engine.runtime().startTimeline("opening");

    // 托管主循环：引擎负责 beginFrame / step / present
    engine.run(
        [&](const engine::FrameInfo& frame) {
            // 宿主在此绘制世界：
            // engine.context()->drawRect(...);
            // engine.device()->renderer().enqueueSprite(...);
            (void)frame;
        },
        [&]() -> bool {
            // 边缘触发的“玩家确认”信号（回车 / 空格 / 手柄 A 等），由宿主轮询输入
            return false;
        });

    engine.shutdown();
    return 0;
}
```

宿主自行拥有循环时，可改用 `engine.step(advance)` → 绘制世界 → `engine.present()` 的三段式调用。`Engine::step()` 返回的 `FrameInfo` 包含单调时钟、delta、宽高比、帧缓冲像素尺寸与 `scriptsRunning` 状态。

### 3. 无头驱动脚本（无需 GL 上下文）

`ScriptLibrary` + `ScriptRuntime` 是纯 CPU 层，可在测试 / 编辑器预览中直接驱动：

```cpp
#include "uniscope/engine/UniscopeEngine.h"

uniscope::engine::ScriptLibrary library;
library.loadDirectory("scripts");          // 或 addDialogues(std::move(db)) / addTimelines(...)

uniscope::engine::ScriptRuntime runtime(&library);
runtime.startTimeline("opening");

while (runtime.timelineActive() || runtime.dialogueActive()) {
    const std::vector<pv::PvEvent>& events = runtime.update(1.0f / 60.0f, /*advance=*/false);
    for (const pv::PvEvent& e : events) {
        switch (e.kind) {
            case pv::EventKind::Shot:            // 相机移动到 (e.x, e.y)，半高 e.halfHeight
                break;
            case pv::EventKind::DialogueRequested:  // 时间线请求对话，运行时已自动启动
                break;
            case pv::EventKind::MusicCue:        // 播放 e.id 音乐
                break;
            default: break;
        }
    }

    if (runtime.dialogueActive() && runtime.dialogue().isWaitingForChoice()) {
        runtime.choose(0);   // 选项只能由宿主选择：确认键不会替玩家选
    }
}
```

对话产生的标志位与信号可通过 `runtime.dialogueFlags()` / `runtime.dialogueSignals()` 读取，标志位已同步到时间线，后续 `if` 分支立即生效。

### 4. 2D 物理世界

```cpp
#include "uniscope/d2/physics/PhysicsWorld.h"

using namespace uniscope::d2::physics;

PhysicsWorld world({0.0f, -9.81f});

BodyDef def;
def.type = BodyType::Dynamic;
def.pose.position = {0.0f, 5.0f};
BodyId body = world.create_body(def);

ColliderDef collider;
collider.shape = Shape::box({0.5f, 0.5f});
collider.material.restitution = 0.3f;
world.create_collider(body, collider);

world.step();                       // 固定步长推进（也可用 FixedClock 驱动）
BodyState state;
world.read_pose(body, state);       // state.pose.position / velocity …

for (const Event& e : world.drain_events()) {
    // EventType::ContactBegin / TriggerEnter / Impact / JointRemoved …
}
```

### 5. 确定性异常场

```cpp
#include "uniscope/d2/AnomalyField.h"

uniscope::d2::AnomalyField field(/*seed=*/1234u, /*scale=*/0.08f, /*driftRate=*/0.01f);
uniscope::d2::AnomalySample s = field.sample(/*x=*/10.5f, /*y=*/-3.25f, /*timeSeconds=*/42.0f);
// s.gain / s.decay / s.clash / s.edge 均在 [0,1]，同 (seed,x,y,t) 结果恒定
```

### 6. 接入 ComplexUI（宿主契约接线）

ComplexUI 不认识宿主类型，宿主把自己实现的契约对象指针注入 `CxContext` 即可：

```cpp
#include "complexui/ComplexUi.h"
#include "uniscope/engine/Localization.h"

using namespace uniscope;

// 宿主在自有类型上实现契约（示例骨架，方法签名以头文件为准）
class MyInput    : public complexui::CxInput        { /* 每帧把宿主输入帧写入基类字段 */ };
class MySettings : public complexui::ICxSettings    { /* 主题 / 选项字段 / 键位绑定 */ };
class MySaves    : public complexui::ICxSaveRepository { /* 存档列表 / 重命名 / 复制 / 加载 */ };
class MyMusic    : public complexui::ICxMusicPlayer { /* 音乐快照 / 传输 / 跳转 */ };

MyInput input;
MySettings settings;
MySaves saves;
MyMusic music;
engine::Localization localization;   // 宿主拥有并加载自己的字符串表

complexui::CxContext ui;
ui.input = &input;                 // 默认为内部 inputStorage；派生帧直接指向，零拷贝零切片
ui.settings = &settings;
ui.saveRepository = &saves;
ui.renderer = &engine.device()->renderer();
ui.musicPlayer = &music;
ui.playFeedback = [](complexui::CxFeedback feedback) {
    // 宿主播放 Move / Confirm / Back / Toggle / Adjust / Deny 反馈音
};
complexui::setLocalization(&localization);   // 不传表时 tr() 回显 key，界面仍可运行
```

`CxContext` 还携带 `requestOpenUrl`、`requestApplyDisplay`、`requestApplyAudio`、`requestResetInput`、`requestPreloadCjkFont`、`requestedSaveLoad` 等宿主请求标志，控件通过它们把“需要宿主执行的动作”回传出来。ComplexUI 屏幕可作为 `engine::UiScreen` 由 `engine.ui().push(...)` 挂载进引擎帧循环。

---

## 脚本格式速览

### `.cdlg` 对话脚本

```text
dialogue <id>
  entry <node_id>
  node <node_id>
    speaker [@key] <name>
    expr <expression>        # 立绘表情，持续到下次修改
    line [@key] <text>
    choice [@key] <label> -> <node_id>
    goto <node_id>
    set <flag> <value>
    clear <flag>
    emit <signal_id> [payload]
    end
  end

portrait <id>
  speaker <name>             # 该立绘绑定的说话人
  dir <folder>
  sheet <width> <height>     # 像素，必填
  crop <left> <top> <right> <bottom>
  scale <factor>
  side left|right
  default <expression>
  expression <name> <file>
end
```

- `speaker` / `line` / `choice` 三类文本可带 `@key` 指定本地化表行；不带键时按 `cdlg.<dialogue>.<node>.<slot>.<step>` 自动派生键。
- 本地化表缺行时回退到脚本原文，对话永远不会把键名显示在屏幕上。
- 解析入口：`cdlg::parseFile(path)` / `cdlg::parseString(source)`，返回 `ParseResult { Database, errors }`。

### `.pv` 演出时间线

```text
pv <id>
  entry <beat_id>
  beat <beat_id>
    shot <x> <y> <half_height> [seconds]
    follow_player
    time <hour>
    weather <kind>
    letterbox <in|out> [seconds]
    fade <out|in> [seconds]
    narrate <text>
    say <speaker> <text>
    hold <seconds>
    advance
    goto <beat_id>
    if <flag> [== <value>] -> <beat_id>
    set <flag> <value>
    clear <flag>
    dialogue <cdlg_id>
    music <id>
    sound <id>
    end
  end
```

- PV 是**时间线**而非对话图：一个 beat 内指令按顺序执行，只有 `goto` / `if` 离开直线路径。
- 运行时发射 `pv::PvEvent`（`Shot`、`FollowPlayer`、`TimeSet`、`WeatherSet`、`Letterbox`、`Fade`、`CardShown`、`DialogueRequested`、`MusicCue`、`SoundCue`、`WhiteOut`、`FlagChanged`、`Branch`、`Finished` 等），宿主决定每个事件的画面表现。
- 脚本可声明 `trigger walk <sourceId> <radiusTiles>` 或 `trigger interact <sourceId>`，由世界中的物体触发；无 trigger 的脚本由宿主主动启动（开场动画等）。
- 解析入口：`pv::parseFile(path)` / `pv::parseString(source)`。

---

## 模块文档索引

| 模块 | 公共头文件 | 职责 |
| --- | --- | --- |
| 平台抽象 PAL | `uniscope/pal/Platform.h`、`Window.h`、`Input.h`、`Clock.h`、`Log.h`、`Assets.h`、`Paths.h`、`Display.h` | 平台工厂、窗口与生命周期、键盘 / 指针 / 触摸 / 手柄 / IME 输入、时钟、日志、资源源（文件系统 / APK）、用户数据路径与迁移、显示器枚举、URL 打开 |
| 2D 设备 | `uniscope/d2/Device.h`、`DeviceConfig.h`、`Context2D.h`、`GlResourceContext.h` | GL 表面 + 渲染器 + 绘制上下文的拥有者，帧开始 / 结束 / 呈现 |
| 公共词汇 | `uniscope/d2/Geometry.h`、`TextTypes.h`、`FontTypes.h` | `Vec2` / `Rect` / clamp、`TextAlign` / `TextMetrics`、`FontScript` / `FontRole` |
| 渲染目标 | `uniscope/d2/RenderTarget.h`、`RenderPass.h` | FBO / MSAA resolve / R8 阴影目标，绘制通道封装与统计 |
| 场景对象 | `uniscope/d2/SceneObject2D.h`、`Object.h`、`SurfaceObject2D.h` | 变换 / 可见性 / 身份基类，可组合的反射 / 遮挡 / 投影 / 接收阴影接口 |
| 光照阴影 | `uniscope/d2/LightSource2D.h`、`ShadowCaster.h`、`Material2D.h` | 环境 / 方向 / 点光源与光照 rig，凸多边形阴影投射，材质分类与参数 |
| 动画 | `uniscope/d2/Skeleton.h`、`AnimationClip.h`、`AnimationPlayer.h`、`RigProportions2D.h`、`RigSkeletonBuilder2D.h`、`RigClipSet2D.h`、`SecondaryChain2D.h`、`HumanoidCollapse2D.h`、`Timeline.h` | 骨骼 FK、关键帧剪辑与混合、人形 rig 构建 / 比例 / 剪辑池、次级弹簧链、程序化倒地、事件时间线 |
| 物理 | `uniscope/d2/physics/PhysicsWorld.h`、`PhysicalObject.h` | 刚体世界、碰撞形状、关节、传感器、CCD、查询、固定时钟、角色滑动、物理预设 |
| 脚本对话 | `cdlg/cdlg.h`（`Database.h`、`Parser.h`、`Session.h`、`Types.h`、`Localization.h`） | `.cdlg` 解析、会话状态机、立绘、选项、标志 / 信号、本地化键 |
| 演出时间线 | `pv/pv.h`（`Database.h`、`Parser.h`、`Session.h`、`Types.h`） | `.pv` 解析、时间线会话、抽象事件、对话 / 音乐等待交接 |
| 引擎门面 | `uniscope/engine/Engine.h`、`Scripting.h`、`UiStack.h`、`Localization.h`、`UniscopeEngine.h` | 帧循环、脚本库 / 运行时、UI 屏幕栈与分层、三语本地化表 |
| 音频抽象 | `uniscope/audio/AudioDevice.h` | 一次性音效 / 流式音乐声道 / 音乐传输与输出设备接口（后端由宿主实现） |
| ComplexUI | `src/ui/complexui/ComplexUi.h`（以 `complexui/ComplexUi.h` 包含） | 声明式控件树、布局引擎、命中测试、效应器、主题、富文本、HUD 与 40+ 控件 |
| ComplexUI 契约 | `complexui/CxInput.h`、`CxSettings.h`、`CxArchive.h`、`CxLocalization.h`、`audio/CxMusicPlayer.h`、`CxContext.h` | 输入帧、设置、存档、本地化、音乐播放器契约与每帧桥接上下文 |
| 公开图形 API | `uniscope/gfx/Renderer2D.h`、`Texture2D.h`、`Texture2DArray.h`、`SdfFont.h`、`FontRegistry.h`、`ShaderProgram.h`、`UvRect.h`、`GpuTimerQuery.h`、`Rig2D.h`、`RigAtlas2D.h` | 批量绘制、纹理 / 图集、SDF 字体烘焙、着色器程序与库、GPU 计时查询、骨骼绑定与图集（`uniscope::d2` 命名空间；宿主只通过公共 include 根消费） |

---

## 渲染与材质系统

- **批处理**：`Renderer2D`（`uniscope::d2` 命名空间）维护矩形、精灵、SDF 文本三个批次；`beginSpriteBatch / enqueueSprite / flushSpriteBatch`、`beginTextBatch / endTextBatch` 等接口支持整帧合并提交，`renderMetrics()` 与 `*BatchFlushes()` 计数器可用于性能回归测试。
- **精灵提交**：`enqueueSprite` 支持 UV、染色、四向边缘混合、`MaterialParams2D` 材质参数、帧动画混合（`nextFrameUv` + `frameBlend`）与 UV 朝向；`enqueueSpriteRotated` 支持绕中心旋转、镜像（`mirrorX`）、剪切与锥度，用于骨骼肢体与道具。
- **材质参数**：`MaterialParams2D` 打包材质种类、湿度、自发光、细节层、标志位、边缘遮罩、高度台阶、积雪、角色特效（湿润 / 遮挡 / 受击闪白）等；`EdgeStyleTable` 由宿主拥有材质边界绘制参数（带宽 / 变暗 / 倒角 / 圆角 / 色调），着色器只负责几何与光照。
- **光照接口**：`setAmbientLight`、`setMaterialLightDirection`、`setCharacterKeyLight`、`setShadowEnabled / setShadowColor / setShadowLength`、`setShadowCasters / setContactShadowCasters`、`setFog / setLocalFog`、`setVignetteStrength`、`setAmbientOcclusionStrength`、`setSubsurfaceStrength`、`setGroundSnow` 等，均为每帧全局量，由世界渲染器统一设置。
- **动态分辨率**：`setDynamicResolution(autoMode, fixedScale, minScale)` + `updateDynamicResolution(dt)`，`beginDynamicScene / endDynamicSceneAndPresent` 完成超采样重建（双三次 Catmull-Rom）与场景温度效果。
- **质量预设**：`qualityPreset(TextureQuality)` 集中定义四档参数；`setQualityPreset()` 一次性应用，`setQualityAuto(true)` 可在持续掉帧时自动降档。
- **字体清单**：运行时资源根下的 `fonts/fonts.tsv` 每行描述一个字体面（id、script、role、weight、italic、family、path、order、eager），`FontRegistry` 解析并按 (script, role) 组成回退链；`bakeFaces / bakeAllScripts / bakeCjkFont` 按实际文案烘焙 SDF 图集，`missingGlyphs` 可在内容管线中审计缺字；`FontAssets` 内置常见字体的默认资源路径，宿主可覆盖。

---

## 动画系统

- **骨架与剪辑**：`Skeleton2D` 维护父子骨骼层级、rest pose 捕获与正向运动学；`AnimationClip2D` 按骨骼存储关键帧（位置 / 旋转 / 缩放，Step / Linear / Smooth 曲线），`AnimationPlayer2D` 驱动单 / 双剪辑并支持交叉淡入、从当前姿势混合、时间缩放与相位保持。
- **人形 rig 工具链**：`RigSkeletonBuilder2D` 从骨骼规格表构建骨架；`RigProportions2D` 提供与角色无关的七头身比例表（骨骼长度、肢体粗细、blob 比例）；`RigClipSet2D` 管理 state × view 剪辑池与硬切 / 淡入 / 保相位切换；`RigAtlas2D`、`RigAttachment2D`、`RigOverlay2D` 负责图集皮肤、附件与覆盖层。
- **次级运动**：`SecondaryChain2D` 为马尾、披风、耳饰等最多 4 节的弹簧摆链提供刚度 / 阻尼 / 摆动 / 加速度拖尾 / 步频弹跳 / 风参数，仅写旋转，不与剪辑争抢骨骼局部变换。
- **程序化动作**：`buildHumanoidCollapse2D` 针对人形骨架烘焙侧 / 正 / 背视角的倒地一次性剪辑；`Timeline2D` 提供按时间触发的事件轨道（支持循环回绕），用于脚步等同步事件。

---

## 物理系统

- **世界与实体**：`PhysicsWorld` 拥有刚体（`BodyType::Static / Kinematic / Dynamic`）、碰撞体、关节；句柄 `BodyId / ColliderId / JointId` 带世代号，失效句柄不会误用到同槽位新对象。
- **碰撞形状**：`Shape::circle / capsule / box / polygon / segment`，凸核 + 可选圆角；`contact()` 输出流形（法线、分离量、最多两点），`sweep()` 支持带旋转的扫掠检测，`sweep_aabb` 为角色控制器提供精确平移板扫掠。
- **运动与查询**：`move_and_slide` 基于查询回调实现贴墙滑动；`ray_cast / shape_cast / overlap` 支持过滤组、忽略刚体与传感器开关；`shift_origin` 支持大世界原点平移并保持查询结果。
- **事件与 CCD**：`drain_events()` 输出接触开始 / 结束、触发进入 / 退出、冲击、关节移除等事件（含冲量、接近速度、材质）；高速刚体可开启 `bullet` 连续碰撞，相对 CCD 保持动量守恒。
- **固定时钟**：`FixedClock` 以 60Hz 逻辑 tick、120Hz 子步长推进，每帧最多 4 个 tick，暂停时间不消耗余量，过载时丢弃整 tick 并保留余数，`alpha()` 供渲染插值。
- **预设复用**：`PhysicalObject` 保存 BodyDef + ColliderDef 列表，`instantiate(world)` 在同一世界中创建独立实例，并可通过 `PhysicalInstance::syncTransform` 将物理位姿（含插值 alpha）同步到场景 `Object`。

---

## UI 框架（ComplexUI）

### 命名空间与包含

- 框架位于 **`uniscope::complexui`** 命名空间，公共入口为 `#include "complexui/ComplexUi.h"`（CMake PUBLIC 包含目录为 `src/ui`）。
- 引擎不提供任何宿主专属命名空间或目标别名；宿主如需兼容命名空间，应自行在自己的代码中声明。
- ComplexUI 只 PUBLIC 链接 `uniscope-2d`，引擎不反向依赖 UI 框架，不使用控件树的宿主仍可只链接引擎。

### 宿主契约（一切宿主拥有的对象都经接口 / 指针到达）

| 契约 | 头文件 | 宿主需要实现 / 提供 |
| --- | --- | --- |
| **输入** | `complexui/CxInput.h` | `CxInput` 基类字段：菜单导航边（`selectUp/Down`、`adjustLeft/Right`、`confirm`、`cancel`、`submitLine`）、UTF-8 文本输入 `typedText`、`backspace`、`PointerInput`（坐标 / 左右键 / 滚轮）。`CxContext::input` 默认指向内部 `inputStorage`；宿主可派生 `CxInput` 并把指针指向自己的输入帧，控件直接读取，**一个对象、无逐帧拷贝、无切片** |
| **设置** | `complexui/CxSettings.h` | `ICxSettings`：`theme()`（`CxThemeId` 12 套调色板）、`invertMenuScroll()`；选项字段（`fieldHasChoices / fieldLabel / fieldValueText / fieldChoiceLabels / fieldChoiceIndex / fieldSliderValue` 与 `adjustField / setFieldChoice / setFieldSlider`，返回 `CxSettingsChange` 提示是否需重应用显示 / 音频）；键位绑定（`actionRebindable / actionLabel / fixedActionBindingLabel / boundKey / setBoundKey / resetControls`）。字段与动作 id 由宿主定义，控件原样回传 |
| **存档** | `complexui/CxArchive.h` | `ICxSaveRepository`：`listArchives()`（返回显示就绪的 `CxSaveSummary`：id、显示名、宿主自行格式化的副行 / 详情行、每存档开关、时间戳）、`renameArchive / setArchiveFlag / duplicateArchive / removeArchiveDetailed`（`CxSaveRemoveResult`）、`loadArchivePayload / createArchivePayload`（不透明 `CxSavePayload`，宿主消费时转回自有类型）；`CxSaveHealth` 供启动时探测存档目录可写性 |
| **本地化** | `complexui/CxLocalization.h` | 宿主拥有 `uniscope::engine::Localization` 实例并调用 `complexui::setLocalization(&table)`；控件文案经 `complexui::tr(key)` 读取。未注册表或缺少键时回显 key，界面不会空白；控件使用的键（如 `archive.title`、`settings.value.on`）是控件库与宿主字符串表之间的契约 |
| **渲染器** | `complexui/CxContext.h` | `CxContext::renderer` 指向 `uniscope::d2::Renderer2D*`，控件据此提交绘制 |
| **音乐 / 反馈音** | `complexui/audio/CxMusicPlayer.h`、`CxContext.h` | `ICxMusicPlayer`（`snapshot() / sendTransport() / seekNormalized()`，用于 BGM 播放器控件）；`CxContext::playFeedback` 回调接收 `CxFeedback`（Move / Confirm / Back / Toggle / Adjust / Deny），由宿主播放反馈音效 |

`CxContext` 是每帧桥接结构，还承载帧尺寸 / 宽高比 / delta、`capturedKey` 键位捕获、`tooltip`、`pointerModal`，以及宿主请求标志：`requestOpenUrl`、`requestApplyDisplay`、`requestApplyAudio`、`requestResetInput`、`requestPreloadCjkFont`、`requestKeyCapture`、`requestedSaveLoad`（玩家请求加载的存档载荷）等。

### 框架内部能力

- **组件模型**：`CxComponent` 提供测量（`measure`）、布局（`layout`）、渲染（`render`）、指针 / 键盘更新、动作消费、提示气泡、碰撞形状与效应器宿主；容器节点通过 `CxContainer` 组合子树。
- **布局**：`CxLayoutEngine` 约束式布局，`CxAnchorLayout` 锚点布局，`CxResponsiveLayout` 响应式布局，`CxViewport` 视口裁剪，`CxUiScale` 统一 UI 缩放。
- **输入与命中**：`CxCollisionShape` + `CxHitTestTree` 加速命中测试，`CxClipRegion` 裁剪区域；`CxPointer` / `CxFocusManager` / `CxPointerModal` / `CxTooltip` 处理指针、焦点、模态捕获与悬浮提示。
- **视觉与文本**：`CxTheme` 主题，`CxEffector` 效应器接口与 Fade / Pulse / Slide 内置实现，`CxRichText` / `CxTextWrap` / `CxScrollingText` 富文本、换行与滚动。
- **控件清单**：按钮 / 按钮组、复选框、单选、滑块、下拉框、文本框、标签页、菜单行 / 菜单列表组、面板、进度条、分隔线、徽标、标题、超链接、图片、主菜单标题 / 副标题、设置字段行、键位绑定 / 重置行、存档浏览 / 编辑 / 删除面板、存档名 / 开关行、BGM 播放器控件、更新日志面板、暂停菜单、加载时钟动画、HUD 绘制 / 布局 / 槽位 / 样式等。
- **与引擎的衔接**：ComplexUI 屏幕可实现 `uniscope::engine::UiScreen`（`name / layer / visible / layout / update / draw`）并通过 `engine.ui().push(screen)` 接入引擎帧循环；`UiFrame::hostInput` 原样透传宿主输入结构。

---

## 命令行工具

两个工具均为纯 CPU 解析器，无需链接游戏或初始化 GL：

### cdlg-cli

```powershell
cdlg-cli <file.cdlg> [--dump] [--texts]
```

- `--dump`：打印每个对话的全部指令（含 `@key`）。
- `--texts`：输出脚本解析出的全部本地化行，格式为 `key<TAB>authored`，可直接作为 `locale/strings.tsv` 的翻译底稿；多文件合并后按固定顺序输出。

### pv-cli

```powershell
pv-cli <file.pv> [--dump] [--lint]
```

- `--dump`：打印时间线、触发器与每条指令。
- `--lint`：统计 beats / 卡片 / 等待 / 分支 / 触发器数量与纯计时时长（交互卡片不计入）。

解析错误以 `文件:行: error: 消息` 输出到 stderr，退出码非 0 表示存在失败文件。

---

## 自检程序

构建选项 `UNISCOPE2D_BUILD_TESTS=ON`（默认）时生成：

| 可执行程序 | 覆盖内容 | 是否需要 GL |
| --- | --- | --- |
| `Uniscope2D-Physics` | 几何碰撞、固定时钟、动量与 CCD、传感器事件、句柄世代、原点平移 | 否（仅链接 physics 库） |
| `Uniscope2D-Scripts` | PV↔CDLG 交接、选项与标志位跨运行时传递、缺失对话不卡死、目录加载、UI 栈 | 否（纯 CPU） |
| `Uniscope2D-Surface` | 仅链接公共 include 根，验证 `uniscope/gfx/*`、`uniscope/pal/StdPathProvider.h` 可直接编译且 GPU 计时查询在无 GL 上下文时安全 | 否（纯 CPU） |
| `Uniscope2D-Anomaly` | 异常场确定性、通道范围与覆盖、连续性、种子差异、分级混合 | 否 |
| `Uniscope2D-Smoke` | 隐藏窗口下设备初始化、矩形批绘制与呈现；运行时向上查找 `shaders`，构建后自动复制 `shaders/` 到输出目录 | 是（离屏 GL 上下文） |
| `Uniscope2D-Video` | FFmpeg 合成 5 帧 AVI 并用 `VideoPlayer` 验证打开/首帧/播放/暂停/seek/循环/结束与 PCM 音频输出（仅 FFmpeg 可用时构建） | 否（纯 CPU） |

```powershell
cmake --build build --target Uniscope2D-Scripts
./build/Uniscope2D-Scripts
```

---

## 安装与集成

`cmake --install` 会安装：

- 静态库：`uniscope-2d`、`uniscope-2d-physics`、`complexui` → `lib/`；
- 公共头文件：`include/` → `include/`；
- ComplexUI 头文件：`src/ui/complexui/*.h` → `include/complexui/`；
- 启用视频模块时：Windows 的 FFmpeg DLL → `bin/`，Android 的 `.so`（含 `libc++_shared.so`）→ `lib/`，FFmpeg 许可证与说明 → `share/licenses/uniscope-2d/ffmpeg/`。

在宿主 CMake 中通过子目录 `add_subdirectory` 或安装后 `find_package` 链接：

```cmake
target_link_libraries(my_game PRIVATE uniscope-2d)
# 或仅链接脚本运行时别名：
# target_link_libraries(my_game PRIVATE Uniscope::Uniscope2D)
# 使用 ComplexUI：
# target_link_libraries(my_game PRIVATE complexui)   # 或 Uniscope::ComplexUI
```

---

## 平台支持

| 平台 | 后端 | 图形 API | 备注 |
| --- | --- | --- | --- |
| Windows | GLFW 3.4 | OpenGL 3.3 Core | 桌面主开发平台 |
| Linux | GLFW 3.4 | OpenGL 3.3 Core | 同上 |
| macOS | GLFW 3.4 | OpenGL 3.3 Core（forward-compat） | 自动设置 `GLFW_OPENGL_FORWARD_COMPAT` |
| Android | `native_app_glue` + EGL | OpenGL ES 3.0 | 生命周期（Pause / SurfaceLost / Terminated）、APK 资产源、logcat 日志、触摸触点与 IME |
| iOS / Web | PAL 枚举预留 | Metal / WebGL2 | 本仓库未包含对应后端实现 |

PAL 层的 `PlatformKind` / `GfxApi` 枚举已为 iOS、Web 预留；新增平台只需实现 `IPlatform` 工厂并在 `PlatformFactory.cpp` 中按构建系统选择编译。

---

## 许可证与说明

- 本项目以 **MIT License** 发布，详见 [LICENSE](LICENSE)（Copyright © 2026 离耀）。
- 可选视频模块动态链接 **FFmpeg 8.1（LGPL v3）**：随附的二进制清单、来源、校验和、许可证与源码获取/库替换说明见 [3rdParty/ffmpeg/README.md](3rdParty/ffmpeg/README.md)。宿主发布应用时必须把 `3rdParty/ffmpeg/` 中的许可证文本与说明一并分发，且不得静态链接 FFmpeg。
- 引擎独立于任何宿主游戏：ComplexUI 只依赖引擎与宿主契约接口；宿主在自有类型上实现契约（例如自己的 `Settings`、`SaveRepository`、`GameInput : uniscope::complexui::CxInput`），并可自行把引擎类型别名进宿主命名空间。引擎不声明宿主命名空间。
- 原 `cdlg`、`pv` 独立库与 `complexui` 框架已合并进 `uniscope-2d` 单一引擎目标；不再保留任何宿主工程专属别名。
- 问题与反馈可通过仓库 [GitHub Issues](https://github.com/leo1309357/Uniscope) 或 README 顶部的 Discord 链接联系作者。
