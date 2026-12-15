# 渲染器与 VRM 加载器技术审计

审计日期：2026-12-16  
仓库：`Hivber/ReactorNativeFPS`  
审计基线：`fab48aa94a166777b0f9da34dd28b2a41c69fe76`

## 1. 当前工程事实

- Android Gradle Plugin：8.7.3；Gradle Wrapper/CI 使用 Gradle 8.9。
- compileSdk：35；minSdk：23；targetSdk：28。
- Android NDK：27.2.12479018；CMake：3.22.1；C++17。
- 仅构建 `arm64-v8a`。
- 原生链接：Android log、GLESv3。
- Java 渲染宿主是 `GLSurfaceView`，通过 `GLSurfaceView.Renderer` 管理 EGL context。
- `onSurfaceCreated()` 调用 `nativeInit()` 和 `loadModels()`；模型数据通过 JNI 送入 C++，当前 C++ renderer 自己发出 OpenGL ES 3 绘制调用。
- HUD 是独立 Android View 覆盖在游戏 Surface 上，可保留为 UI 层。

因此，Filament 并不是只增加一个 CMake link 就能安全替换现有 renderer。Filament 的 Engine 管理自己的图形上下文与 SwapChain；官方 Android 原生接入方式是从 Java Surface 获取 `ANativeWindow*`，再由 Filament 创建 SwapChain。当前 GLSurfaceView 已经拥有 EGL 生命周期，直接在同一绘制循环里混用两套 context / swapchain 会产生上下文、线程、缓冲交换和 GL 状态冲突。

## 2. Filament 评估

官方项目：
- https://github.com/google/filament
- https://google.github.io/filament/

能力：Android 实时 PBR renderer、glTF 2.0 loader（gltfio）、IBL、材质系统、动画与阴影等。官方文档提供 Maven Central Android 依赖，当前稳定 Release 为 1.82.0（2026-12-14 发布），并提供 Android AAR 与 native tgz。官方 Android samples 中的 gltf-viewer 使用 ModelViewer 加载 GLB，可作为 Java 层独立 PoC 的起点。Filament 的 Android SwapChain 原生窗口类型为 `ANativeWindow*`。

兼容性判断：
- ABI：本项目 arm64-v8a 是合理目标；Filament 有 Android ARM64 发行物。
- Gradle：当前 AGP 8.7.3 / Gradle 8.9 可以先用独立 PoC 验证 Maven AAR 解析和 Java API。
- NDK：本项目 NDK 27.2；Filament v1.75.0 自身源码构建配置要求 NDK 29，但当前 PoC 使用已编译的 Maven AAR，不在本项目 NDK 27.2 下重编 Filament。若未来要链接 Filament 原生 C++ API，仍需单独验证 NDK/headers/native libraries 一致性。
- C++ API：Filament v1.82.0 官方 Release 同时提供 `filament-v1.82.0-android-native.tgz`（约 99.6 MB），可作为原生 headers / native libraries 的候选来源；Android AAR 则用于 Java API。不能只加 `filament-android` Maven 依赖就假设 CMake 能找到所有 C++ 头文件和链接库。需要检查 native 压缩包的目录布局、ABI、依赖库和 CMake 导入方式。
- Surface：正式集成需要把渲染 Surface 生命周期交给 Filament，或建立独立测试 Activity/Surface。优先做隔离 PoC，不动主游戏循环。

建议：先做独立 Android Filament PoC，确认 arm64 APK 能构建、Surface 创建/销毁可重复、GLB 贴图正常、帧循环稳定后，再评估迁移主渲染器。保留旧 renderer 作为回退，不能一次性重写游戏主循环。

## 3. VRM 加载器/实现检索

### A. VRM.h（最适合本项目做原生解析层的候选）

仓库：https://github.com/infosia/VRM.h  
许可证：MIT。  
类型：C++ header-only 序列化/反序列化库，不是渲染器。

README 声明支持：
- VRM 0.x 与 VRM 1.0；
- VRMC_springBone；
- VRMC_node_constraint；
- VRMC_materials_mtoon；
- VRMC_materials_hdr_emissiveMultiplier；
- VRMC_springBone_extended_collider；
- VRMC_vrm_animation（VRMA 扩展数据）。

依赖 nlohmann::json，以及可读取 GLB JSON/二进制文档的 glTF loader。当前项目已有 cgltf，因此可以研究将 VRM.h 接在现有 GLB 文档解析之后，避免另起一套基础 GLB parser。需要注意：VRM.h 负责扩展数据结构，不负责 Humanoid retarget、MToon GPU shader、Spring Bone 物理模拟或最终绘制，这些仍需实现。

### B. vrm-overlay（功能覆盖最完整的原生 C++/OpenGL 参考）

仓库：https://github.com/rabfulton/VRM  
类型：Linux/X11 GLFW + OpenGL runtime，不是 Android 即插即用库。

公开功能包括 VRM 0.x（优先）与 VRM 1.0（best-effort）加载、VRMA/GLB 动画、动画 crossfade、Spring Bone、表情/morph、口型同步和 IPC。依赖 GLFW、epoxy，部分可选组件包含 ozz-animation/Jolt。

结论：不能直接作为 Android loader 集成；可作为 Spring Bone、表达式、VRMA 播放器、动画混合的原生 C++ 算法参考。移植前必须拆除 Linux/X11/GLFW/IPC 平台层，并逐项审查许可证与依赖。

### C. UniVRM（官方生态的完整功能参考）

仓库：https://github.com/vrm-c/UniVRM  
许可证：MIT。  
支持 VRM 0.x、VRM 1.0、glTF/GLB、VRMA，包含运行时导入。支持 Android 是通过 Unity 构建目标实现的，不代表其 C# Unity runtime 能直接嵌入本项目的 Android NDK/C++ 工程。

结论：不引入 Unity；将其作为 VRM 规范行为、Humanoid、MToon、Spring Bone 和运行时加载流程的对照实现。

### D. infosia/Raster（渲染算法参考）

仓库：https://github.com/infosia/Raster  
类型：C++11 软件光栅器，项目标注 WIP。支持 GLB/VRM 输入、skin、morph targets、normal mapping、MToon 等，但输出 PNG，不是实时 Android GPU renderer。

结论：可参考 MToon 与 VRM 材质属性的解释/着色算法；不作为游戏主 renderer。

### E. 不采用的路线

- three-vrm：JavaScript / WebGL 生态，不适合当前原生 C++ 实时渲染主路径。
- VRMKit：Swift / RealityKit / Apple 平台，不适合 Android NDK。
- UniVRM 不能作为直接 C++ 移植依赖；不恢复 Unity 路线。

## 4. 建议的最终架构

1. **渲染层**：先验证 Filament；若 Native C++ 集成成本/包体/性能不合适，再保留现有 GLES renderer 并逐项修复 PBR、纹理色彩空间和 GL 状态。
2. **通用 glTF 层**：保留/完善 cgltf 解析，负责 GLB mesh、skin、animation、texture 数据。
3. **VRM 数据层**：评估集成 VRM.h，解析 VRM 0.x/1.0 元数据、Humanoid 节点映射、表达式、MToon 参数、Spring Bone、Node Constraint 和 VRMA 扩展。
4. **角色运行时**：独立实现 Humanoid retarget、动画状态机/crossfade、表情 morph、Spring Bone 与碰撞体。
5. **材质层**：普通 glTF PBR 与 VRM MToon 分开处理；不能把 MToon 参数简单塞进 metallic-roughness 材质。
6. **VRM/VRMA 是后期功能**：当前优先解决 M1911、油桶材质/朝向、场景模型与阴影；本次不将 VRM 库接入生产启动路径。

## 5. 本次审计结论与未完成验证

已核实仓库构建配置、GLSurfaceView 生命周期、JNI 模型加载路径、CI 构建配置，并完成公开 VRM 实现检索。

尚未完成：
- Filament 固定版本的 AAR / 原生 headers / native libraries 在当前 NDK 27.2 工程中的实际构建验证；
- Filament Surface 生命周期 PoC 与设备帧率/内存测试；
- VRM.h 的实际编译、cgltf 数据桥接和 VRM 测试模型解析；
- M1911 与 barrel 在 Filament 下的材质/朝向对照测试。

在上述验证通过前，不宣称 Filament 或 VRM 已集成，也不更改当前生产 renderer。


## 6. Filament PoC 当前实现（进行中）

- 增加独立 `FilamentPreviewActivity`，使用独立 `SurfaceView`、`Engine`、`ModelViewer`，不与游戏的 `GLSurfaceView` 共用 EGL context。
- 从游戏 HUD 右上方的“3D模型预览”入口打开；预览页可切换 M1911 与油桶，支持单指环绕和双指缩放。
- 预览页使用 Filament 的 gltfio 加载仓库现有 GLB，并启用 ModelViewer 内置方向光/阴影；当前尚未添加 IBL 环境贴图，金属反射效果需后续补齐。
- 生产游戏仍使用原有 GLES renderer；PoC 不会在未验证前替换正式渲染路径。


## 7. Native VRM parser implementation

The repository now vendors the MIT-licensed `VRM.h` parser and its nlohmann JSON single header under `app/src/main/cpp/third_party/vrm/`. It reuses the existing cgltf 1.15 parser instead of adding a second GLB parser.

Added:
- `vrm_loader.h/.cpp`: reads cgltf's preserved top-level extension JSON and material/node extension payloads.
- VRM 0.x: reads metadata, Humanoid bone count, legacy secondary-animation spring groups, blend-shape group count and legacy MToon material count.
- VRM 1.0: reads metadata, Humanoid bone count, expressions, VRMC_springBone joint/chain counts, VRMC_node_constraint presence, VRMC_materials_mtoon parameters and VRMC_vrm_animation data.
- A schema smoke test covers VRM 0.x, VRM 1.0, Spring Bone, MToon and VRMA deserialization. It runs on first GLB model load and logs its result.

This is a native extension parser/inspection layer, not yet a complete avatar runtime. Humanoid retargeting, Spring Bone simulation/colliders, MToon rendering, expression/morph application and VRMA playback remain to be implemented and tested with real avatar files.

## 8. Verified build snapshot

- Filament preview + VRM parser compile: Build #239.
- Commit: `a5987eb964069a58bb19a3023cd2929512916ddd`.
- Actions: https://github.com/Hivber/ReactorNativeFPS/actions/runs/49635646746
- Artifact: `ReactorNativeFPS-Android-ARM64-Debug` (artifact ID `16925655630`).
- Build #239 completed successfully; this proves compilation and packaging, not on-device visual correctness or frame-rate performance.
