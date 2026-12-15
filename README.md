# ReactorNativeFPS
Android 原生第一人称动作射击原型，C++17 + OpenGL ES 3.0 + Java Activity / GLSurfaceView。无 WebView、无 Unity / Unreal 等第三方游戏引擎。

## 当前原型
- 横屏全屏触控：左侧移动摇杆、右侧视角、独立图标按钮；射击/瞄准/移动支持多点触控。
- 原生 C++17 / OpenGL ES 3.0 地形生成与核电站环境渲染。
- 当前唯一获准的外部 3D 模型为用户上传的 M1911：`app/src/main/assets/models/m1911.glb`。
- 不会擅自下载、生成或集成用户未提供/未明确批准的枪械、人物、场景或道具模型。
- ARM64 Android APK（minSdk 23，targetSdk 28）。

## 模型资源规则
游戏运行时只加载用户提供的 M1911 GLB。地形由原生 landscape 系统生成，不依赖未经批准的场景模型。新增任何模型前必须先由用户提供或明确批准；CI 会检查 APK 中不存在已撤销的模型文件。

## 构建
GitHub Actions 在 main 分支构建 ARM64 Debug APK，产物名为 `ReactorNativeFPS-Android-ARM64-Debug`。构建时先运行 `tools/fetch_game_assets.sh` 下载并验证 CC0 武器及敌人模型，再构建 APK。本地需 Android SDK、NDK 27.2.12479018、CMake 3.22.1、JDK 17 和 Gradle 8.9。

## 控制
左侧虚拟摇杆移动；右侧空白区域滑动转向；图标按钮支持按住射击与瞄准，并可同时移动或转向。武器具有待机、移动、射击和换弹动作，并播放 GLB 动画片段；敌方角色按状态播放 Idle / Walk / Hit / Attack / Death 骨骼动画。HUD 实时显示弹匣余弹、备用弹药和击杀数，并提供中心准星。

## 资产生成
旧占位资产生成脚本为 `tools/generate_models.py`。来源、许可、模型规格和渲染限制见 `docs/GLB_ASSETS.md`。

Asset pipeline note: run `bash tools/fetch_game_assets.sh` to download the pinned CC0 weapon assets before local Android builds.


当前触控布局说明：左下固定虚拟摇杆；右侧空白区域控制视角；右侧独立按钮控制开火、ADS、跳跃、蹲下、换弹和武器切换。蹲伏会降低视角与移动速度，跳跃使用简单重力模拟，ADS 会缩小视野角；换弹需要短暂等待，射击会产生可恢复的视角后坐力。武器 GLB 的 +Z 前向轴已修正映射到相机前方。
