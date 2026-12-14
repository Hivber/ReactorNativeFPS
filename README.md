# ReactorNativeFPS
Android 原生第一人称动作射击原型，C++17 + OpenGL ES 3.0 + Java Activity / GLSurfaceView。无 WebView、无 Unity / Unreal 等第三方游戏引擎。

## 当前原型
- 横屏全屏触控：左侧移动摇杆、右侧视角、独立图标按钮；射击/瞄准/移动可同时多点触控。
- 程序化核电站设备大厅、反应堆、管线和控制柜。
- 基础命中检测、弹药消耗、目标生命值；敌方单位会追踪并近距离攻击玩家，脱离战斗后生命值缓慢恢复。敌人使用分段身体模型，四肢按步态独立摆动。
- ARM64 Android APK（minSdk 23，targetSdk 28）。
- 原生 GLB 运行时：通过 cgltf 解析 GLB 2.0 二进制资源，上传顶点 / 法线 / 索引缓冲到 OpenGL ES 3.0。

## 游戏资产
- 主武器：高密度 Assault Carbine，约 11.3k 三角面，来自 3DAssets.dev FPS Guns and Shooting Range。
- 副武器：高密度 Service Pistol，约 10k 三角面，来自同一资产包。
- 两个武器模型采用 CC0 1.0 Universal，可修改并随游戏分发；模型在 CI 构建时从固定 CDN 版本下载并校验 GLB 文件头及文件大小。
- 战术人员和补给箱目前仍为原有程序生成的占位模型，后续资产阶段再替换。

武器模型具有明显高于旧占位模型的几何细节和多个独立网格 / 材质组。当前原生渲染器读取节点变换、POSITION / NORMAL、索引网格和 PBR 基础颜色、金属度 / 粗糙度参数，并使用相机位置进行简化的金属高光计算；当前已加入第一人称武器待机呼吸、移动摆动、开火后坐、换弹下压动作，以及敌方角色的程序化四肢步态动画。GLB 动画轨道与骨骼蒙皮仍未接入；贴图采样和完整 GGX BRDF 也尚未完成，因此武器仍未达到完整商业级 PBR 资产表现。

## 构建
GitHub Actions 在 main 分支构建 ARM64 Debug APK，产物名为 `ReactorNativeFPS-Android-ARM64-Debug`。构建时先运行 `tools/fetch_game_assets.sh` 下载并验证 CC0 武器模型，再构建 APK。本地需 Android SDK、NDK 27.2.12479018、CMake 3.22.1、JDK 17 和 Gradle 8.9。

## 控制
左侧虚拟摇杆移动；右侧空白区域滑动转向；图标按钮支持按住射击与瞄准，并可同时移动或转向。武器具有待机、移动、射击和换弹程序化动作；敌方角色具有分段四肢步态。HUD 实时显示弹匣余弹、备用弹药和击杀数，并提供中心准星。

## 资产生成
旧占位资产生成脚本为 `tools/generate_models.py`。来源、许可、模型规格和渲染限制见 `docs/GLB_ASSETS.md`。

Asset pipeline note: run `bash tools/fetch_game_assets.sh` to download the pinned CC0 weapon assets before local Android builds.


当前触控布局说明：左下固定虚拟摇杆；右侧空白区域控制视角；右侧独立按钮控制开火、ADS、跳跃、蹲下、换弹和武器切换。蹲伏会降低视角与移动速度，跳跃使用简单重力模拟，ADS 会缩小视野角；换弹需要短暂等待，射击会产生可恢复的视角后坐力。武器 GLB 的 +Z 前向轴已修正映射到相机前方。
