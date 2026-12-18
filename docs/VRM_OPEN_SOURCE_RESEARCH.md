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


## 8. 第二轮源码审计：关键发现（2026-12-16）

### 8.1 上游原生实现的可移植边界

继续读取 rabfulton/VRM 的 gltf_loader_impl.cpp（约 93 KB）、spring_bones.c（约 40 KB）、pose.c、animator.h、expressions.c：
- gltf_loader_impl.cpp 使用 tinygltf 将 glTF 数据转为独立运行时结构；它不是单纯调用 OpenGL 绘制。
- spring_bones.c 有固定步进、向量/矩阵运算、碰撞相关数据结构；这是当前最值得拆分验证的 C 算法模块。
- pose.c 的层级变换传播与图形 API 无关，适合做独立单元测试后适配到当前项目。
- expressions.c 的输入合成逻辑可移植，但其 morph 数据布局与 GPU 上传接口需适配。
- animator.c 的 quaternion 插值、片段采样和 crossfade 可参考；需要先统一现有 GLB 动画数据结构，避免并存两套互不兼容的动画系统。
- renderer.c 使用桌面 GLSL 330、骨骼 uniform/bone texture 和 morph texture；不能原样用于 OpenGL ES 3。需要重写为 GLSL ES 300，并检查设备 uniform/texture limits。

### 8.2 当前 ReactorNativeFPS GLB 路径实际能力（源码核查）

已逐段检查 glb_models.cpp：
- 当前 cgltf 路径确实读取 node hierarchy、TRS/matrix、skin joints、inverse bind matrices，以及 translation/rotation/scale 动画通道。
- 顶点 JOINTS_0 / WEIGHTS_0 会读入 CPU 顶点数据，并对权重归一化。
- 当前蒙皮不是 GPU skinning：glbDrawModel 每帧在 CPU 侧对每个顶点执行 joint matrix blend，再用 glBufferSubData 更新顶点缓冲。
- 当前动画采样有 LINEAR、STEP、CUBICSPLINE 分支；rotation 使用 quaternion slerp 或 cubic spline。
- 当前 GLB primitive shader 只声明 POSITION、NORMAL、TEXCOORD_0；源码没有读取 cgltf morph target，也没有 Morph Target GPU/CPU 应用路径。
- 当前 GLB renderer 没有 VRM Humanoid bone-name mapping、VRM expression binds、VRM Spring Bone、Node Constraint 或 MToon 渲染路径。
- VRMInfo 目前在 glbLoadModel 中只调用 vrmInspectExtensions 做统计；随后 cgltf_data 被释放，没有把 VRM extension 数据绑定到角色实例。
- 当前 GLB skin CPU deformation 路径是实际实现，不应误报成完全没有蒙皮；但需要补充测试 skin node transform、多个 skin、未绑定权重、非单位 scale、normal transform 与性能。

因此，第一阶段不应重新写一个全新 GLB Loader。应在现有 cgltf 解析和节点/skin/animation 路径上补齐 VRM 数据适配，并把 CPU skinning 改为可验证、可优化的角色运行时路径。

### 8.3 代码实施顺序已调整

1. 给 cgltf 解析阶段增加 VRM document 持有对象，避免只统计扩展后释放数据。
2. 建立 VRM 0.x / 1.0 统一的 Humanoid / Expression / Spring / MToon 中间表示。
3. 先实现 Humanoid bone mapping + 基础 pose 测试，复用现有 node hierarchy 与 skin 数据。
4. 再实现 Morph Target 读取、Expression bind 和可见输出。
5. 移植 Spring Bone 固定步进算法与 sphere/capsule collider，加入纯 CPU 单元测试。
6. 实现 Node Constraint。
7. 实现 GLES 3 MToon shader。
8. 最后加入 VRMA 动画映射、crossfade 和角色状态机集成。

第一阶段验收要求：真实 VRM 0.x 与 1.0 文件均能解析出标准骨骼映射；静态角色模型能正确绘制；无表情、无 Spring Bone 时也不会崩溃；不影响现有 M1911 和普通 GLB 模型。


## 9. 第三轮：新增跨平台参考与运行时数据层

### 9.1 新增研究对象：flutter_vrm

- 项目：https://pub.dev/packages/flutter_vrm
- 源码：https://github.com/justin-tan/flutter_vrm
- 研究价值：一个较新的 VRM 1.0 运行时实现，明确覆盖 Humanoid normalized pose、Expressions、LookAt、MToon、SpringBone（sphere/capsule collider）、Node Constraint 与 VRMA retarget。
- 限制：Dart / Flutter Scene，不作为 Android C++ 运行时依赖；用于建立功能行为和执行顺序对照。当前版本仍处于早期开发阶段，不能当作成熟稳定库。
- 官方 VRM 1.0 规范规定运行顺序为 Humanoid → LookAt → Expression → Apply Expression → Constraint → Spring Bone。后续角色更新循环必须遵守该顺序。

### 9.2 当前代码实施进度

本轮开始将 vrmInspectExtensions 从“统计扩展数量”升级为拥有数据的 VRM runtime descriptor：
- VRM 0.x / 1.0 Humanoid bone 名称与 glTF node index。
- VRM 0.x BlendShapeGroup / VRM 1.0 Expression 的 morph target binds；VRM 0.x 百分比权重归一化到 0..1。
- VRM 0.x SecondaryAnimation / VRM 1.0 SpringBone chain、joint 参数。
- VRM 1.0 Node Constraint 的节点、类型、source 与 weight。
- MToon 的关键 shading、shade color、rim 和 outline 参数。
- 所有 extension 数据在 cgltf_data 释放前复制到自有结构，避免悬空指针。

注意：上述为运行时数据层，不等于 Morph GPU/CPU 变形、Spring Bone 物理或 MToon shader 已经完成。后续阶段必须把这些描述数据连接到角色实例和实际绘制流程。


### 9.3 第二轮运行时接线补充

- Morph Target delta POSITION / NORMAL accessor 已进入每个 primitive 的运行时缓存；Expression 权重在绘制前合成到顶点，再进入现有 CPU skinning，避免表情变形被蒙皮覆盖。
- 增加 `glbSetExpression`、`glbClearExpressions`、`glbGetVRMInfo` 原生接口，支持通过模型名与 preset/custom 表情名驱动权重。
- VRM 0.x 的旧式 mesh-index 绑定按 glTF mesh 索引匹配 primitive，兼容同一 mesh 被多个 node 实例化。
- MToon 1.0 参数已接入 GLES 3 shader 的 toon 阴影分段与基础 rim 项；VRM 0.x MaterialProperties 的常用 MToon 参数也纳入同一材质数据结构。
- 当前 MToon 仍是基础实现：尚未完成 outline geometry、matcap、UV animation、完整 alpha/emission/normal map 细节与规范逐项验证。


### 9.4 VRMA-only 文件识别与映射

VRMA 是独立 glTF 文件，根级扩展是 `VRMC_vrm_animation`，不要求同时包含 `VRMC_vrm`。此前 parser 的入口只接受 VRM avatar extension，会错误拒绝纯 VRMA 文件。本轮修正为独立识别 VRMA 资源，并提取：
- animation humanoid bone → glTF node 映射；
- preset/custom expression → glTF node 映射；
- LookAt node 与 offsetFromHeadBone；
- 节点索引在运行时使用前进行边界检查。

规范要求 VRMA humanoid 节点处于 VRM T-pose rest pose；hips 可含 translation，其他 humanoid bones 只使用 rotation。跨模型 retarget 必须根据源/目标 T-pose rest rotation 做归一化转换，而不能简单把源 quaternion 直接赋给目标骨骼。参考：
- https://github.com/vrm-c/vrm-specification/tree/master/specification/VRMC_vrm_animation-1.0
- https://github.com/vrm-c/vrm-specification/blob/master/specification/VRMC_vrm_animation-1.0/how_to_transform_human_pose.md


### 9.5 VRMA Humanoid retargeting runtime

- Added `glbApplyVRMA(targetModel, animationModel, clipIndex, time, loop)` to sample a standalone VRMA asset and retarget humanoid rotations by matching VRM bone names.
- Retarget conversion follows the VRM 1.0 normalized-local-rotation transform: source rest local/world rotations are converted to normalized pose space, then converted into target rest local/world space. This avoids directly copying quaternions between models with different T-poses.
- Hips translation is applied separately and scaled by the source/target hips world-height ratio (clamped to a conservative range); other humanoid bone translations are not transferred.
- Preset/custom expression animation nodes are mapped by name to the target VRM expression and their translation X channel is clamped to [0,1].
- The target model's normal GLB pose path is unchanged unless `glbApplyVRMA` activates an external pose; `glbClearVRMA` restores the model's original animation path.
- Current limits: VRMA LookAt node conversion, missing target-bone chain folding, animation crossfade, and full VRM 0.x normalized-rest compatibility remain to be completed and tested with real VRM/VRMA fixtures.


### 9.6 Spring Bone collider data model

- Added VRM 1.0 sphere/capsule collider parsing, collider groups, and spring-to-group references.
- Added VRM 0.x secondaryAnimation collider-group parsing as sphere colliders and linked legacy bone-group references.
- Collider and node indices are validated without compacting the collider array, preserving the stable indices referenced by collider groups.
- This is the data stage only; fixed-step Verlet simulation, center-space handling, collision projection, and rotation application are still in progress.


### 9.7 Spring Bone fixed-step runtime

- Added per-model Spring Bone simulation state and fixed-step Verlet integration for VRM 0.x / 1.0 chains.
- Each joint maintains previous/current tail positions, applies inertia, stiffness and gravity, constrains tail length, and updates the corresponding local bone rotation.
- Sphere and capsule collider groups are applied in model-node world space; collision response includes each joint's hitRadius and re-applies the bone-length constraint.
- Simulation delta is clamped and sub-stepped to avoid large jumps after pauses. The normal GLB pose is sampled first, then Spring Bone is applied, so the verified static GLB path remains unchanged when no spring chains are present.
- Current limits: center-space inertia, inside colliders from the extended-collider extension, plane colliders, deterministic offline stepping, and device-side hair/cloth validation remain to be completed.


### 9.8 VRMA LookAt transfer

- VRM 1.0 avatar parsing now retains LookAt type, offset, and the four range maps (horizontal inner/outer, vertical up/down).
- VRMA playback reads the animation LookAt node quaternion and converts it to yaw/pitch. Expression-mode avatars receive lookLeft/lookRight/lookUp/lookDown weights; bone-mode avatars receive leftEye/rightEye local rotations with the correct inner/outer range-map selection.
- The range mapping follows the VRM specification's clamp-and-scale rule, including the zero-input-range edge case.
- Remaining validation: compare Euler extraction and YXZ quaternion construction against official VRM sample assets, and account for the source/target LookAt-space offset when driving from a world-space target.


### 9.9 VRMC_node_constraint runtime

- Parser now retains `rollAxis` / `aimAxis` in addition to source node, target node, type, and weight.
- Runtime resolves constraints after animation sampling and before Spring Bone. Rotation constraints blend source model-space orientation into target-local space; roll constraints extract the source twist around the configured axis; aim constraints rotate the configured local axis toward the source node.
- Constraint weights are clamped to [0,1]. Remaining work: verify axis-space conventions against official test assets, implement rotation-axis masks/extended constraints where present, and add cycle/order validation for constraint dependency graphs.


### 9.10 Expression material and texture bindings

- VRM 1.0 `materialColorBinds` and `textureTransformBinds` are now retained per expression; VRM 0.x `materialValues` are mapped by material name into the same runtime representation for base/shade color.
- The GLES material path accumulates base-color and MToon shade-color deltas relative to the original material, and applies per-material UV scale/offset to base, metallic-roughness, and normal textures.
- Material indices are validated against the glTF material table. Parser self-tests now cover morph, material-color, and texture-transform expression records.
- Still not complete: emission/rim/matcap/outline color binds, texture-transform base offsets from KHR_texture_transform, overrideBlink/overrideLookAt/overrideMouth arbitration, and MToon outline rendering.
