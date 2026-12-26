# 第三方组件清单

本文记录当前开发分支实际接入的主要第三方组件，以及暂缓采用的候选组件。版本号以构建配置为准。

| 组件 | 固定版本 / 来源 | 用途 | 许可证 / 状态 |
|---|---|---|---|
| Google Filament | 1.75.0 | 主场景渲染、gltfio、材质与光照 | Apache-2.0；已接入 |
| Jolt Physics | 5.7.0 | CharacterVirtual、地形和静态道具碰撞 | MIT；本分支集成 |
| libccd | 已移除 | 原有自制 GJK 辅助碰撞由 Jolt 角色控制器和静态碰撞体取代 | 不再参与构建 |
| cgltf | 仓库内头文件 | GLB/glTF 解析基础 | MIT；保留 |
| stb_image | 仓库内头文件 | 图像/HDR 解码 | MIT / public domain dual license；保留 |
| VRM.h | 仓库内头文件 | VRM 数据结构与解析 | MIT；保留 |
| nlohmann/json | 仓库内头文件 | VRM JSON 解析 | MIT；保留 |
| Android SoundPool | Android Framework | 短音效播放 | Android 平台 API；已接入 |

## 暂缓组件

| 候选组件 | 当前决定 | 引入条件 |
|---|---|---|
| Recast / Detour | 1.6.0，已接入 | 动物基于地形 NavMesh 的路径查询与路径跟随；当前不包含树木、资源、建筑等障碍物 |
| Oboe | 暂缓 | 需要低延迟混音、连续环境音或空间音频时 |
| GameNetworkingSockets 或 ENet | 暂缓，二选一 | 开始多人联机网络层设计时 |
| ozz-animation | 暂缓 | 需要在 C++ 侧统一管理大量骨骼动画状态和混合时 |

不同时引入功能重复的物理、渲染、网络或 glTF 加载框架。所有新增依赖必须固定版本、记录许可证，并在 ARM64 CI 中验证。

## Recast / Detour 集成说明

- CMake 通过 FetchContent 固定获取 Recast Navigation v1.6.0。
- `animal_navigation.cpp` 从当前地形网格构建 Recast 单 tile NavMesh，并使用 Detour `findNearestPoly`、`findPath`、`findStraightPath` 规划动物路线。
- 目前只考虑地形坡度与边缘；树木、资源节点、玩家建筑和动态障碍物尚未纳入 NavMesh。导航失败时仍回退到原有直接 steering。
- 尚需补充不可达目标、路线缓存、NavMesh 构建失败和障碍物绕行测试。

## Jolt Physics 集成说明

- CMake 通过 FetchContent 固定获取 Jolt v5.7.0。
- Jolt MIT 许可证随 APK 放在 app/src/main/assets/licenses/Jolt-MIT.txt。
- Android 构建仅面向当前配置的 arm64-v8a。
- Jolt 工作线程最多 2 个；角色模拟由 Filament 主循环调用的 C++ 固定步进驱动。
- 当前地形碰撞高度来自既有地形采样函数，不创建额外渲染几何体。
- 道具碰撞使用模型包围盒近似；植被不阻挡玩家。
- 角色碰撞、坡面、台阶、跳跃和碰撞稳定性仍须在真机上验收。
