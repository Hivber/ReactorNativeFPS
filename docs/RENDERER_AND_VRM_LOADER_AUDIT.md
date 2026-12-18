# 渲染器与 VRM 加载器审计及实现记录

## 0. 当前主渲染迁移状态（2026-12-18）

本节优先于下文早期 PoC 记录；旧章节保留作为迁移前的审计历史。

- 主游戏窗口已从旧 `GLSurfaceView` 主渲染切换为 Filament 1.75.0 `SurfaceView` + OpenGL ES 后端。
- 主场景使用 Filament `Engine / Renderer / Scene / View / Camera` 和 gltfio `AssetLoader`，已接入仓库内批准的 GLB 世界模型，并通过实例共享模型资源。
- 当前地形并非导入的既有地形资产：`landscape.cpp` 通过噪声/三角函数生成 129×129 高度场网格，并合成 base-color、normal、ORM 纹理；JNI 将这些数据交给 Java，Java 再封装成运行时 GLB。该做法违反当前“不得程序生成地形/几何体”的要求，已登记为未解决阻塞项。
- 既有 Kloofendal HDRI 通过同版本 Filament `cmgen` 生成 IBL / Skybox KTX；主场景使用 `KTX1Loader` 加载环境光和天空盒。
- 主场景启用方向光、级联实时阴影；M1911 接入第一人称相机空间，第三人称时隐藏；开火事件驱动枪口点光和 HUD 屏幕闪光。
- 游戏模拟通过固定 60 Hz 步进更新，与渲染帧率分离，避免 120 Hz 屏幕下移动速度翻倍。
- 旧 GLES renderer、旧 cgltf GLB loader 和原生 VRM parser 仍编译在 so 中，但当前 MainActivity 不创建旧 GLSurfaceView，旧 `nativeFrame()` / `nativeLoadModel()` 入口没有接入活动游戏路径；它们不是已验证的可用回退。活动游戏画面由 Filament 渲染，C++ 负责模拟/Jolt 与地形数据供应。
- CI 成功只证明 ARM64 APK 编译、资产生成和打包；尚不能代替真实 Android 设备的画面、触控、阴影、温度、内存和帧率验证。

### 当前仍未完成的验证/功能

- 必须在真实 Android 设备上检查主场景是否正常显示、地形 UV/法线方向、模型位置与朝向、HDRI 曝光、阴影质量、Surface 重建和内存占用。
- Filament 预览页支持 VRM 静态导入、VRMA 骨骼动作重定向及 Spring Bone。当前已修正 VRM 静态模型不自动播放内嵌动画、VRM 1.0 Spring Bone 末端真实关节的虚拟尾节点，以及切换模型时旧运行时引用未释放的问题；这些改动仍需真实设备与 VRM/VRMA 样本验证。
- VRM/VRMA 预览代码尚未经过真实设备验证；MToon、Expression 完整材质/表情驱动以及角色进入主游戏世界的入口仍需单独完成。
- 实时枪口闪光目前包含短时点光和 HUD 屏幕闪光；尚未接入完整粒子系统。

审计日期：2026-12-18  
仓库：`Hivber/ReactorNativeFPS`  
当前构建路线：Android Java/Filament 1.75.0 主渲染 + C++17/Jolt 5.7.0 游戏模拟/物理 + 当前仍待替换的程序生成地形数据。原生 cgltf/VRM 解析层属于旧 GLES 路径，尚未接入活动 Filament 角色运行时。

> 以下第 1 节及其后部分内容保留为早期迁移记录；其中“GLSurfaceView 主渲染”“Filament 仅为预览”等历史描述已被本节第 0 节覆盖，不代表当前分支状态。

## 1. 工程基线

- Android Gradle Plugin 8.7.3，Gradle 8.9。
- compileSdk 35，minSdk 23，targetSdk 28。
- NDK 27.2.12479018，CMake 3.22.1，C++17。
- 目标 ABI：`arm64-v8a`。
- 现有游戏主渲染仍由 `GLSurfaceView` + JNI + 自研 GLES 3 renderer 负责。
- HUD 是 Android View 覆盖层，可独立添加预览入口。

不能把 Filament 直接塞进现有 GLSurfaceView 的绘制回调：Filament 有自己的 Engine、渲染线程和 SwapChain 生命周期。当前 PoC 使用独立 SurfaceView 和独立 Engine，不共享 EGL context。

## 2. Filament 版本与兼容性

官方项目：https://github.com/google/filament  
官方文档：https://google.github.io/filament/

Filament 1.82.0 是本轮检索到的较新稳定版本，但其 Android AAR metadata 要求 compileSdk 37；当前项目 AGP 8.7.3 / compileSdk 35 的 CI 实测无法通过。

因此当前工程固定使用 **Filament 1.75.0**：
- 官方 v1.75.0 源码构建配置 compileSdk 34、AGP 8.6.1，与当前 compileSdk 35 / AGP 8.7.3 兼容。
- 通过 Maven AAR 使用 Filament Java/JNI API；没有把 Filament 原生 C++ headers/native libraries 链接进当前 CMake 工程。
- 当前项目 NDK 27.2；Filament v1.75.0 自身源码构建配置使用 NDK 29，但本 PoC 使用预编译 AAR，不在项目 NDK 27.2 下重编 Filament。

## 3. Filament 独立模型预览 PoC

已实现：
- `FilamentPreviewActivity`：独立 SurfaceView、Engine 和 ModelViewer。
- 游戏 HUD 右上角“3D模型预览”入口。
- 可切换仓库内真实 GLB：M1911、barrel。
- 支持单指环绕、双指缩放。
- 预览页不替换游戏主 renderer；退出后返回原游戏。
- 已验证 APK 内包含 ARM64 原生库：`libfilament-jni.so`、`libfilament-utils-jni.so`、`libgltfio-jni.so`。
- 已将 Filament Apache-2.0 license 放入 APK assets。

边界：
- 当前使用 Filament gltfio 默认材质加载和方向光/阴影路径。
- 尚未接入正式 HDR/IBL 环境贴图，因此金属环境反射还不是最终效果。
- CI 只证明构建和打包成功；模型在用户设备上的视觉效果、触控、帧率、内存和 Surface 生命周期仍需实机验证。

测试步骤见：[FILAMENT_PREVIEW_TEST_GUIDE.md](FILAMENT_PREVIEW_TEST_GUIDE.md)。

## 4. VRM 加载器方案检索

### VRM.h
https://github.com/infosia/VRM.h

MIT 许可，C++ header-only 数据序列化/反序列化库。支持 VRM 0.x、VRM 1.0、VRMC_springBone、VRMC_node_constraint、VRMC_materials_mtoon、VRMC_vrm_animation 等扩展。它不是 renderer，也不实现骨骼重定向、Spring Bone 物理或 MToon 着色。

### vrm-overlay
https://github.com/rabfulton/VRM

原生 C++ / OpenGL 的 VRM runtime 参考，包含 Spring Bone、表情、动画混合等实现思路；但依赖 Linux/X11/GLFW，不能直接作为 Android 库使用。

### UniVRM
https://github.com/vrm-c/UniVRM

VRM 生态完整参考实现，支持 VRM 0.x/1.0 与 VRMA；依赖 Unity/C#，本项目不引入 Unity。

## 5. 原生 VRM 解析层已加入仓库

已 vendor：
- `app/src/main/cpp/third_party/vrm/VRMC/VRM.h`
- `app/src/main/cpp/third_party/vrm/nlohmann/json.hpp`
- 对应 MIT license 已随 APK 打包。

复用项目现有 cgltf 1.15，不再增加第二套 GLB parser。新增：
- `vrm_loader.h`
- `vrm_loader.cpp`

当前解析能力：
- VRM 0.x：元数据、Humanoid bone count、legacy secondary-animation spring groups、blend-shape group count、legacy MToon material count。
- VRM 1.0：元数据、Humanoid bone count、expressions、VRMC_springBone chain/joint count、VRMC_node_constraint、VRMC_materials_mtoon 参数、VRMC_vrm_animation 扩展数据。
- 首次 GLB 加载时执行 VRM 0.x/1.0、Spring Bone、MToon、VRMA 的 schema smoke test，并输出 native log。

**这仍是扩展解析层，不是完整可用的 VRM 角色运行时。** 尚未完成：
- Humanoid retarget 和标准骨骼映射到角色动画状态机；
- Spring Bone 实时物理、碰撞体和约束求解；
- MToon GPU shader、outline、matcap、rim light；
- Expression/morph target 实际应用；
- VRMA 动画播放、混合和角色重定向。

## 6. 旧 GLES renderer 的主要问题

现有 GLB fragment shader 是简化的 metallic-roughness 近似：
- 使用固定方向光；
- 使用常量 ambient 和伪环境高光，不是真正 IBL；
- 没有实时阴影贴图；
- 不能完整复现 Filament 的能量守恒 PBR、IBL 和材质管线。

纹理已区分 sRGB base color 与线性数据纹理，但仍需结合实机画面检查色调映射、Gamma、Normal Map 和 OpenGL 状态污染。当前不通过盲目反转 GLB 源文件来修正 M1911 朝向；应以模型局部轴、节点变换和相机坐标为依据校正。

## 7. 当前构建验证记录

- GitHub Actions Build #242：成功。
- Commit：`0810b80bbd0e7de7a09555cff3efe06aa83059dc`。
- Actions：https://github.com/Hivber/ReactorNativeFPS/actions/runs/49636006679
- Artifact：`ReactorNativeFPS-Android-ARM64-Debug`，ID `16924473256`。
- APK SHA-256：`a2c1f32687b0615237d17bb462cabade8fafbbad44bbcdf1454efa2156b1ba42`。
- APK 内已核实 Filament 三个 ARM64 JNI 库，以及 Filament Apache-2.0、VRM.h/nlohmann MIT notices。

Build #242 证明 Android ARM64 编译、APK 打包和 CI 资产检查通过；**不代表已经完成设备实测，也不代表 Filament 已替换正式游戏渲染器。**

## 8. 后续实施顺序

1. 实机打开预览页，确认 M1911、油桶的贴图、法线、朝向和模型完整性。
2. 为 Filament 预览补充 HDR/IBL，进行材质和光照对照。
3. 通过设备验证后，评估将游戏场景 renderer 迁移到 Filament；保留旧 renderer 回退路径。
4. 继续完成 VRM Humanoid、Spring Bone、MToon、Expressions 和 VRMA runtime。
5. 最后接入核电站正式场景资产和阴影系统。

全程保持无雾效、不添加程序生成装饰几何体；场景装饰使用真实模型资产。
