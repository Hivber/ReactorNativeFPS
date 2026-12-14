# ReactorNativeFPS
Android 原生第一人称动作射击原型，C++17 + OpenGL ES 3.0 + Java Activity / GLSurfaceView。无 WebView、无 Unity / Unreal 等第三方游戏引擎。

## 当前原型
- 横屏全屏触控：左侧移动摇杆、右侧视角、独立图标按钮；射击/瞄准/移动可同时多点触控。
- 程序化核电站设备大厅，圆柱压力容器、分层冷却管路、法兰、支撑管线与带状态灯的控制台。
- 基础命中检测、弹药消耗、目标生命值；敌方单位会追踪并近距离攻击玩家，脱离战斗后生命值缓慢恢复；角色采用外部 CC0 战术模型并播放骨骼动画。
- ARM64 Android APK（minSdk 23，targetSdk 28）。
- 原生 GLB 运行时：通过 cgltf 解析 GLB 2.0，支持嵌入式 Base Color / Metallic-Roughness / Normal 贴图、GGX 金属粗糙度光照、节点动画轨道和 CPU 骨骼蒙皮。

## 游戏资产
- 主武器：高密度 Assault Carbine，约 49.8k 三角面，来自 3DAssets.dev FPS Guns and Shooting Range。
- 副武器：高密度 Service Pistol，约 10k 三角面，来自同一资产包。
- 两个武器模型采用 CC0 1.0 Universal，可修改并随游戏分发；模型在 CI 构建时从固定 CDN 版本下载并校验 GLB 文件头及文件大小。
- 敌方单位已替换为 CC0 1.0 Black Ops Operator 角色模型，支持 Idle / Walk / Hit / Attack / Death 骨骼动画；旧分段角色仅作为模型加载失败时的回退。

武器模型具有明显高于旧占位模型的几何细节和多个独立网格 / 材质组。当前渲染器读取 GLB 节点层级、POSITION / NORMAL / TEXCOORD_0、索引、PBR 材质因子及嵌入式 Base Color / Metallic-Roughness / Normal 贴图；材质使用 GGX 微表面 BRDF。GLB 线性 / 阶梯 / 三次样条节点动画已接入，Skinned mesh 通过 CPU 骨骼蒙皮更新顶点缓冲。第一人称武器保留呼吸、移动摆动、开火后坐和换弹下压动作，并播放导入的武器动画片段；敌人根据 AI 状态播放 Idle / Walk / Hit / Attack / Death 动画。当前仍不支持 morph targets、KHR_texture_basisu / WebP、透明混合材质和完整的 GPU skinning；CPU 蒙皮的性能仍需在实际 Android 设备上测量。

## 构建
GitHub Actions 在 main 分支构建 ARM64 Debug APK，产物名为 `ReactorNativeFPS-Android-ARM64-Debug`。构建时先运行 `tools/fetch_game_assets.sh` 下载并验证 CC0 武器及敌人模型，再构建 APK。本地需 Android SDK、NDK 27.2.12479018、CMake 3.22.1、JDK 17 和 Gradle 8.9。

## 控制
左侧虚拟摇杆移动；右侧空白区域滑动转向；图标按钮支持按住射击与瞄准，并可同时移动或转向。武器具有待机、移动、射击和换弹动作，并播放 GLB 动画片段；敌方角色按状态播放 Idle / Walk / Hit / Attack / Death 骨骼动画。HUD 实时显示弹匣余弹、备用弹药和击杀数，并提供中心准星。

## 资产生成
旧占位资产生成脚本为 `tools/generate_models.py`。来源、许可、模型规格和渲染限制见 `docs/GLB_ASSETS.md`。

Asset pipeline note: run `bash tools/fetch_game_assets.sh` to download the pinned CC0 weapon assets before local Android builds.


当前触控布局说明：左下固定虚拟摇杆；右侧空白区域控制视角；右侧独立按钮控制开火、ADS、跳跃、蹲下、换弹和武器切换。蹲伏会降低视角与移动速度，跳跃使用简单重力模拟，ADS 会缩小视野角；换弹需要短暂等待，射击会产生可恢复的视角后坐力。武器 GLB 的 +Z 前向轴已修正映射到相机前方。
