# VRM 开源项目研究清单与 ReactorNativeFPS 移植记录

更新时间：2026-12-16  
目标仓库：Hivber/ReactorNativeFPS  
目标平台：Android ARM64，原生 C++17 / OpenGL ES 3.0；Filament 目前仅作为独立预览验证器。  
原则：先研究源码与许可证，再按模块移植；不引入 Unity/Godot/Three.js 运行时，不复制平台耦合层，不触碰已修正的 M1911 第一人称坐标基准。

## 1. 研究范围与优先级

### A. 原生 VRM 运行时（最高优先级）

| 项目 | 地址 | 语言/平台 | 研究重点 | 移植判断 |
|---|---|---|---|---|
| rabfulton/VRM（当前 README 名称已演进为 domovushka / vrm-overlay） | https://github.com/rabfulton/VRM | C11/C++20，OpenGL 3.3，Linux X11/Wayland | glTF/VRM 加载、骨骼蒙皮、Morph、Humanoid、动画混合、Spring Bone、Expression、音频口型 | **首要算法参考**。不能直接整库移植：GL 头文件/上下文、窗口、音频、IPC、C++20 和 Linux 依赖需剥离；核心算法可逐项适配 GLES 3 / C++17 |
| infosia/VRM.h | https://github.com/infosia/VRM.h | C++ header-only | VRM 0.x / 1.0 JSON 数据结构与序列化 | **已在工程 vendor**。仅是 schema 数据解析，不是完整 Loader / Renderer / Physics |
| AzPepoze/godot-vrm | https://github.com/AzPepoze/godot-vrm | GDScript + C++ GDExtension，Godot 4.3+ | VRM 1.0、Spring Bone、碰撞、风力、约束、MToon | 研究 C++ Spring Bone 与碰撞算法；Godot API 层不移植。该分支 README 描述其为 V-Sekai 项目的维护分支 |
| V-Sekai/godot-vrm | https://github.com/V-Sekai/godot-vrm | GDScript，Godot 4.x | VRM 0.x/1.0 导入导出、First Person、Node Constraint、Spring Bone、MToon | 作为扩展语义与完整功能清单参考；Godot 资源/节点实现不直接移植 |

### B. 标准实现与跨引擎对照

| 项目 | 地址 | 研究重点 | 移植判断 |
|---|---|---|---|
| VRM Consortium Specification | https://github.com/vrm-c/vrm-specification | VRM 0.x/1.0、VRMC_vrm、springBone、node_constraint、materials_mtoon、VRMA 规范 | **规范基准**；实现遇到歧义时以对应版本规范为准 |
| vrm-c/UniVRM | https://github.com/vrm-c/UniVRM | 官方生态参考实现、VRM 0.x 到 1.0、VRMA、运行时导入导出 | C# / Unity，不移植引擎层；用于核对边界条件与功能一致性 |
| pixiv/three-vrm | https://github.com/pixiv/three-vrm | GLTFLoader 插件、Humanoid、Expression、First Person、MToon、SpringBone、VRMA | TypeScript / Three.js，不直接移植；用于交叉核对数据映射和测试案例 |
| VRoid Studio | https://vroid.com/en/studio | 常见 VRM 资产导出行为与真实模型兼容性 | 工具而非运行时；只用于测试模型来源，不把其闭源代码作为参考 |

### C. glTF / 渲染 / 动画基础依赖

| 项目 | 地址 | 研究重点 | 工程策略 |
|---|---|---|---|
| Khronos glTF 2.0 | https://github.com/KhronosGroup/glTF | accessor、bufferView、skin、animation、morph、材质与扩展规范 | 解析行为的基础标准 |
| cgltf | https://github.com/jkuhlmann/cgltf | 轻量 C glTF 解析器 | 工程已在用；优先扩展现有数据通路，避免再引入一套 parser |
| tinygltf | https://github.com/syoyo/tinygltf | C++ glTF 解析、扩展处理与资源读取 | 作为 rabfulton 实现的解析层参考，不默认增加第二套依赖 |
| Google Filament | https://github.com/google/filament | Android 原生 PBR、gltfio、材质、IBL、阴影、色调映射 | 当前独立预览使用；研究 MToon 与 Filament 材质系统的适配方式，不把 Filament 的 glTF loader 误认为 VRM loader |
| ozz-animation | https://github.com/guillaumeblanc/ozz-animation | 动画采样、骨骼运行时、动画混合 | 可选；先评估与现有 GLB 动画状态机的整合成本 |
| Jolt Physics | https://github.com/jrouwe/JoltPhysics | 碰撞查询与刚体/角色碰撞 | 仅在 Spring Bone 环境碰撞需要时评估；不为简单骨骼弹簧强制引入整套物理引擎 |

## 2. 已完成的第一轮源码核查

### 2.1 rabfulton/VRM

已读取上游 README、Makefile、src/gltf_loader.h、src/gltf_loader.c、src/spring_bones.h、src/expressions.c、src/animator.c、src/renderer.c。

已确认：
- 该仓库不是单纯的 VRM JSON parser，而是有实际渲染运行时：VRM/glTF、VRMA/GLB 动画、Spring Bone、Expression/Morph、音频口型。
- C 侧 gltf_loader.c 是薄包装，真实 glTF 解析位于 C++ gltf_loader_impl.cpp，使用 tinygltf。
- 数据模型包括 mesh primitives、node hierarchy、skin joints、inverse bind matrices、animation channels、morph targets、Spring Bone collider/joint state。
- Spring Bone 对外接口是 init/reset/update/cleanup，适合抽离为独立、可单元测试的运行时模块。
- Expression 通过命名输入合成 Morph Target 权重；有 preset alias、binary expression、情绪权重组合。
- Animator 实现 quaternion slerp、动画片段切换与 crossfade；可选 ozz-animation。
- 原始 Makefile 默认 C++20，依赖 epoxy/GLFW/X11 或 Wayland、pkg-config、Cairo 等。Renderer 使用桌面 OpenGL 3.3。不能直接在 Android GLES 3 / C++17 工程中照搬。
- 必须进一步逐文件检查 gltf_loader_impl.cpp、spring_bones.c、animator.c、pose.c、renderer.c 的数据流和边界行为，才能确定可移植代码范围。

### 2.2 V-Sekai / AzPepoze

已确认：
- V-Sekai 插件覆盖 VRM 0.x / 1.0 导入导出与 MToon；源码按 VRMC_* 扩展拆分，包含 VRMC_vrm、VRMC_springBone、VRMC_node_constraint、VRMC_materials_mtoon、VRMC_vrm_animation。
- AzPepoze README 明确说明其为 V-Sekai 项目的维护分支，增加 C++ GDExtension Spring Bone / node constraint、风力和环境碰撞。C++ 部分依赖 Godot GDExtension，不能直接作为独立 Android 库。
- V-Sekai 仓库根 LICENSE 为 MIT；样例 VRM 文件可能有独立授权，不能将样例资产授权等同于源码授权。
- AzPepoze 根 LICENSE 状态在 GitHub API 中为 NOASSERTION；在确认具体文件/子目录许可证前，不复制其代码。继续核查 addons/vrm、addons/mtoon、GDExtension 源码头部及 LICENSE。

### 2.3 pixiv/three-vrm 与 UniVRM

已确认：
- three-vrm 使用 Three.js GLTFLoader 插件方式注册 VRMLoaderPlugin，VRM 功能分包（core、animation 等），根 LICENSE 为 MIT。
- UniVRM README 明确列出 VRM 1.0、VRM 0.x、glTF 2.0、VRMA，支持运行时和编辑器导入；README 声明 Unity 2022.3 LTS 或更新版本，并支持 Android / iOS / IL2CPP。其 Android 支持指 Unity 构建目标，不代表它是原生 NDK C++ 库。
- 两者用于验证规范行为与功能覆盖，不作为 ReactorNativeFPS 的运行时依赖。

## 3. ReactorNativeFPS 当前 VRM 基线（仓库现状）

当前 main 已包含：
- app/src/main/cpp/vrm_loader.cpp/.h
- app/src/main/cpp/third_party/vrm/VRMC/VRM.h
- app/src/main/cpp/third_party/vrm/nlohmann/json.hpp
- app/src/main/assets/licenses/VRM-and-nlohmann-MIT.txt
- CMake 已将 vrm_loader.cpp 编入 reactor_native，并引用 third_party/vrm。

当前 vrm_loader.cpp 仅做扩展 JSON 检查与计数：
- VRM 0.x：读取 meta、Humanoid 数量、legacy secondaryAnimation group/joint 数、BlendShape group 数、MToon shader 材质数量。
- VRM 1.0：读取 meta、Humanoid 数量、Expressions 数量、Spring Bone chain/joint 数、Node Constraint 数、MToon 若干参数、VRMA 扩展是否存在。
- 有 JSON schema smoke test。

**当前不是完整 VRM Loader。** 目前没有把 VRM 的 Humanoid 映射、MToon 参数、Expression bind、Spring Bone 数据真正连接到角色实例、动画系统或 GPU shader。自测也不是完整 VRM 文件兼容性测试。

现有 glb_models.cpp 已包含普通 GLB 的 nodes、skins、animation clips、joint/weight attributes 等数据结构；下一步需检查其解析、更新和 shader 路径是否真正完整，不能只根据结构体声明推断功能已实现。

## 4. Android 移植架构（暂定）

采用“现有 cgltf 解析 + VRM extension adapter + 独立角色运行时”的方式：

1. vrm_document：解析 VRM 0.x/1.0 扩展，严格校验版本、required extensions、索引范围与缺失字段。
2. vrm_humanoid：将 VRM humanBones 映射到 glTF node/skin，建立标准骨架表；不假定所有角色骨骼层级相同。
3. vrm_expression：preset/custom expression → morph target / material binds；保留 binary 与 override 规则。
4. vrm_spring_bone：固定时间步长、重力方向、stiffness、drag、hit radius、sphere/capsule colliders；先 CPU 参考实现，再做性能优化。
5. vrm_constraint：实现 rotation / aim / roll 等约束并处理节点依赖顺序。
6. vrm_mtoon：单独 GLES 3 shader/material path，处理 shading、rim、outline、matcap、透明/裁剪和纹理色彩空间；不能把 MToon 参数只解析不渲染。
7. vrm_animation：VRMA humanoid animation 映射到角色骨架；先实现静态姿态和单 clip，再做 crossfade。
8. vrm_runtime：角色实例生命周期、资源释放、更新顺序、线程边界。

运行时顺序建议：GLB node/skin 基础数据 → Humanoid pose/animation → node constraints → Spring Bone → morph/expression → GPU skinning/MToon draw。需要通过规范样例验证实际执行顺序和坐标系。

## 5. 移植限制与安全边界

- 不移植 rabfulton 的 Linux window/platform、GLFW/Wayland/X11、IPC、Qt Studio、桌面音频后端。
- 不移植 Godot GDScript/GDExtension 依赖；只提取可独立表达的算法，并核对具体文件许可证。
- 不移植 Three.js / Unity 运行时。
- 不把 VRM 解析成功等同于模型正确显示。
- 不擅自更改 M1911 已确认正确的第一人称方向基准；VRM 角色使用独立 transform 与 camera path。
- 不引入程序生成几何体作为角色/场景替代资产。
- 不下载或打包未经用户明确批准的角色模型；测试资产单独记录来源和许可。
- 上游代码逐文件记录来源、版本/commit、许可证、修改内容；保留完整第三方 notices。

## 6. 实施阶段与验收

- [x] 第一轮项目清单与上游入口核查。
- [x] 核对 ReactorNativeFPS 当前 VRM parser 基线。
- [ ] 深入审计 rabfulton 的 glTF parser、skin/morph、Spring Bone、animator、renderer。
- [ ] 审计 AzPepoze C++ GDExtension Spring Bone 算法及许可证边界。
- [ ] 对照 VRM 0.x / 1.0 / VRMA 官方规范，形成字段与运行时功能矩阵。
- [ ] 为 VRM parser 增加真实样例文件测试（不把仅有 JSON 片段的 self-test 当作完整测试）。
- [ ] 实现 Humanoid 映射与 skinned mesh 骨骼更新。
- [ ] 实现 Expression/Morph 实际 GPU 输出。
- [ ] 实现 Spring Bone 与 collider。
- [ ] 实现 MToon GLES 3 shader。
- [ ] 实现 VRMA 动画播放/混合。
- [ ] Android ARM64 CI、APK 安装与真实 VRM 资产实机验证。

## 7. 本轮仓库与 CI 基线

- ReactorNativeFPS main：2b4e19a6d04958a08de0f12b4af5e19963dee438
- 最新已核验 Actions run：49816095470，状态 completed / success。
- 本次仅建立研究清单，不改变游戏渲染器、枪械方向或 APK 功能。
