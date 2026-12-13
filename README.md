# ReactorNativeFPS
Android 原生第一人称动作射击原型，C++17 + OpenGL ES 3.0 + Java Activity / GLSurfaceView。无 WebView、无第三方游戏引擎。

## 当前原型
- 横屏、全屏触控操作：左侧移动，右侧视角，右下区域射击。
- 程序化核电站设备大厅、反应堆、管线、控制柜和巡逻无人机目标。
- 基础命中检测、弹药消耗和目标生命值。
- ARM64 Android APK（minSdk 23，targetSdk 28）。
- GLB 美术资产位于 assets/models；现阶段为独立资源，尚未接入运行时渲染管线。

## 构建
GitHub Actions 在 main 分支构建 ARM64 Debug APK，产物名为 `ReactorNativeFPS-Android-ARM64-Debug`。本地需 Android SDK、NDK 27.2.12479018、CMake 3.22.1、JDK 17 和 Gradle 8.9。

## 控制
左下区域拖动移动；右侧拖动转向；右下区域点击射击。

## 资产说明
仓库 GLB 为原创低多边形占位模型，不是 PUBG / 暗区突围的提取或复刻资源。当前 APK 尚未解析或绘制这些 GLB；后续需要实现 glTF 2.0/GLB 加载、材质贴图和动画系统。
