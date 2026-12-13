# ReactorNativeFPS
Android 原生第一人称动作射击原型，C++17 + OpenGL ES 3.0 + Java Activity / GLSurfaceView。无 WebView、无 Unity / Unreal 等第三方游戏引擎。

## 当前原型
- 横屏全屏触控：左侧移动、右侧视角、右下区域持续射击，支持多点触控。
- 程序化核电站设备大厅、反应堆、管线和控制柜。
- 基础命中检测、弹药消耗和巡逻目标生命值。
- ARM64 Android APK（minSdk 23，targetSdk 28）。
- 原生 GLB 运行时：通过 cgltf 解析 GLB 2.0 二进制资源，上传顶点 / 法线 / 索引缓冲到 OpenGL ES 3.0。

## GLB 资产运行状态
- `tactical_rifle.glb`：第一人称主武器模型。
- `service_pistol.glb`：第一人称副武器模型，可通过屏幕左上角轻触切换。
- `tactical_operator.glb`：巡逻目标模型。
- `industrial_supply_crate.glb`：场景补给箱。

当前渲染支持 GLB 节点变换、POSITION / NORMAL 顶点属性、索引网格和 PBR 基础颜色因子。现有模型没有贴图、骨骼或动画；当前光照为实时简单方向光，不是完整金属度 / 粗糙度 PBR 管线。

## 构建
GitHub Actions 在 main 分支构建 ARM64 Debug APK，产物名为 `ReactorNativeFPS-Android-ARM64-Debug`。本地需 Android SDK、NDK 27.2.12479018、CMake 3.22.1、JDK 17 和 Gradle 8.9。

## 控制
左侧拖动移动；右侧拖动转向；右下区域按住射击；左上角轻触切换步枪 / 手枪。

## 资产说明
仓库 GLB 为原创低多边形占位模型。模型由 `tools/generate_models.py` 生成，详细限制见 `docs/GLB_ASSETS.md`。
