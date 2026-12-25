# ReactorNativeFPS 无限世界技术审计与接入决策

审计日期：2026-12-25  
目标仓库：`Hivber/ReactorNativeFPS`  
目标分支：`stable/reactor-nativefps-baseline`  
审计范围：GitHub 候选项目、许可证、Android/C++ 可移植性、当前地形/渲染/物理/JNI/存档调用链。  
性质：只读源码审计与接入决策；本次没有替换游戏引擎、修改运行时地形或声称已实现无限世界。

## 结论摘要

1. **已 vendoring FastNoiseLite（MIT，C++ 单头文件）并加入 CMake 编译**。新增独立的 WorldTerrainGenerator，按 seed + 绝对世界坐标采样；当前尚未替换现有 landscapeHeight，也未建立区块流式加载。
2. **算法参考：realistic_forest**。它展示连续世界采样、Geometry Clipmap、重叠侵蚀区块、河流/海洋/生物群系的组合方式；仓库是 Rust 2024 + Bevy/wgpu，不适合直接移植到当前 Android C++/Filament 渲染路径；仓库根目录未找到 LICENSE，暂不复制代码或资源。
3. **算法参考：symbios-ground**。MIT，但 Rust 2024；它的 tile.rs 明确说明按 tile 独立种子生成会在相邻区块产生接缝。可参考侵蚀和 splat map 算法，不能直接采用其默认 per-tile generator 作为无缝世界高度函数。
4. **架构参考：InfiniteWasteland**。C++17/OpenGL 的区块分页、卸载和多级 LOD 说明值得学习；它是课程演示项目，依赖 GLFW/GLAD/GLM，不是 Filament/Jolt 模块；仓库根目录未找到 LICENSE，不复制其代码或资源。
5. **不建议整体引入：Bycob/world**。虽然 MIT，但 CMake 工程包含独立 world、world3D、Vulkan、Peace/Unity Plugin 等模块及可选 Irrlicht/OpenCV 依赖；与当前渲染/构建体系不匹配，不能作为轻量地形库直接接入。
6. **推荐方案：保留现有 Java + C++17 + JNI + Filament + Jolt + Recast/Detour + meshoptimizer；先建立全局确定性高度查询和 Chunk Manager，再接渲染 LOD、Jolt 区块碰撞和区块差分存档。** 不整体替换引擎。

## 1. 候选仓库与可复用性

| 项目 | 许可证/语言 | 可借鉴内容 | 接入判断 |
|---|---|---|---|
| [FastNoiseLite](https://github.com/Auburn/FastNoiseLite) | MIT；C++ 单头文件（README 标注 C++98） | OpenSimplex2、Perlin、FBm、Ridged、Domain Warp；支持 float/double 采样 | **首选直接接入候选**。无新运行时依赖；仍需在 Android ARM64 上做性能和跨设备一致性测试 |
| [realistic_forest](https://github.com/danemadsen/realistic_forest) | README 展示 Rust 2024、Bevy 0.19、wgpu 29；根 LICENSE 未找到 | 无世界边界的全局坐标采样、Geometry Clipmap、重叠 GPU 水力侵蚀 tile、河流/海洋/creek、biome | **只作架构参考**；不复制代码/资源，不引入 Bevy/wgpu |
| [symbios-ground](https://github.com/TheJanusStream/symbios-ground) | MIT；Rust 2024；依赖 libm/rand/rand_pcg/serde | 水力/热侵蚀、湖泊/三角洲、四通道 splat map、tile 缓存与驱逐 | **算法参考**；tile.rs 明确警告独立 tile seed 会产生可见接缝。只考虑移植算法，不引入 Rust 运行时 |
| [InfiniteWasteland](https://github.com/alexc96161/InfiniteWasteland) | C++17/OpenGL；根 LICENSE 未找到 | chunk paging、生成/卸载、4 级 LOD、相邻 LOD skirt、按 chunk 限制对象碰撞 | **只作架构参考**；不复制代码/资源，不替换 Filament；其 README 的 M3 120 FPS 不能代表 Android 性能 |
| [Bycob/world](https://github.com/Bycob/world) | MIT；C++14 | `HeightmapGround`、`TileSystem`、LOD tile 迭代、worker pipeline、tile cache/reducer、Biome worker | **最有价值的 C++ 区块管理参考之一**；不整库接入，评估独立移植坐标/调度思想。其 Perlin tile 边界连续性仍需单独测试 |

### 许可证判断

- FastNoiseLite、symbios-ground、Bycob/world 的仓库文件中存在 MIT 许可文本。若将来复制或 vendoring，必须保留版权与许可声明。
- realistic_forest、InfiniteWasteland 的根目录 LICENSE 请求返回 404。本次没有确认其他许可文件或明确的代码再利用授权，因此只参考公开描述/技术思路，不复制代码、模型、纹理或其他资源。
- 仓库没有 LICENSE 不等于自动获得再分发权；在获得明确授权前不接入其实现。

## 2. Android ARM64 / 当前 C++ 构建兼容性

### FastNoiseLite
- 当前项目使用 C++17；FastNoiseLite 的 C++ 实现是单头文件、无平台 API、无需新增链接库，语言级别低于项目当前标准。
- 头文件声明 MIT；可放入独立的 `app/src/main/cpp/third_party/fastnoise/`，并随项目保存 LICENSE。
- 其 README 性能数据来自桌面 x86 CPU，不可直接作为 Android 性能承诺。接入前需在 Android ARM64 上基准测试。
- 支持 double 参数采样，但不能据此承诺不同 CPU/编译器/版本之间逐 bit 一致。需要固定生成器版本、坐标规则和浮点策略；若未来要求跨设备联机完全一致，应增加量化/同步验证。

### 其他候选
- Bycob/world 的 `HeightmapGround` 是 C++ 侧很重要的额外参考：`TileSystem` 将全局坐标映射为整数 tile 坐标和 LOD；`HeightmapGround::collect` 只生成当前视域需要的 tile，缓存层可回收旧 tile；`ITerrainWorker` 将高度、地貌修饰、纹理和生物群系拆成可组合处理步骤。它的 Perlin worker 使用 tile 坐标偏移，但不能仅凭实现推断边缘无缝，必须做相邻 tile 边缘测试。
- realistic_forest 需要 Rust 2024、Bevy/wgpu/Vulkan/Metal/D3D12 工作流；与现有 Filament/OpenGL ES 运行时不兼容，直接引入会造成第二套渲染栈。
- symbios-ground 是 Rust crate，当前 Android CMake 没有 Cargo/UniFFI/Rust FFI 接入层；算法可以移植，crate 不应直接嵌入现有 JNI 核心。
- InfiniteWasteland 需要 GLFW/GLAD/GLM 和桌面 OpenGL 上下文，不能将其 renderer 直接用于 Android Filament。
- Bycob/world 的 CMake 选项和第三方模块远超当前需求，整体接入会扩大构建面和依赖维护成本。

## 3. 当前项目源码基线与无限世界阻塞点

本次通过 GitHub 文件接口读取目标分支下的源码。以下为读取到的文件 blob SHA，便于复核：

| 文件 | Blob SHA | 当前行为 |
|---|---|---|
| `app/src/main/cpp/landscape.cpp` | `71cf33f60ba131a8b6acf3750d668fdf49064e22` | 固定 GRID=129；顶点在 -100..100 生成；单个 VAO/VBO/EBO；单次 draw |
| `app/src/main/cpp/landscape.h` | `b676f8291448d2c0226bad0b6411bdd7e8bae158` | 暴露单个 landscapeHeight、单份 mesh 和单份 collision height 数据 |
| `app/src/main/cpp/physics_world.cpp` | `0be184975def741885672e63bc4e902c3c23b23c` | 单个 Jolt HeightFieldShape；移动角色时将 X/Z 强制 clamp 到该 heightfield 边界 |
| `app/src/main/cpp/physics_world.h` | `3398a85961d2f5c0c8ec66e6b20f0dafd424d461` | 只有单个 SetTerrain 接口，没有可独立卸载的 terrain chunk handle |
| `app/src/main/cpp/CMakeLists.txt` | `b0510998c65156d5be7eb47c37e82dc36b812bb9`（审计读取时） | 已使用 C++17、Jolt、meshoptimizer、Recast/Detour；后续提交已加入 FastNoiseLite 和 world_terrain_generator.cpp |

### 具体阻塞点

1. **高度查询**：`landscapeHeight(x,z)` 将坐标映射并 clamp 到单张 200×200m 网格；超出边界后会采样边缘，而不是生成邻近地形。
2. **渲染**：`landscapeDraw()` 只绘制一个地形 VAO/EBO；没有 chunk 列表、可见性队列、LOD 选择或区块 GPU 资源生命周期。
3. **碰撞**：`landscapeCopyCollisionHeights()` 只导出 129×129 样本；`physicsWorldSetTerrain()` 只创建一个 HeightFieldShape。
4. **玩家边界**：Jolt 的 `physicsWorldMoveCharacter()` 会把角色坐标 clamp 到 `gTerrainMinX/Z` 和 `gTerrainMaxX/Z`，这是必须移除/替换的硬边界。
5. **对象生成**：`isTerrainOnlyTreePlacement()` 有 -99..99 的硬边界；`generateWorldProps()` 使用固定坐标区域和顺序 RNG。无限区块不能依赖全局顺序 RNG，否则区块生成顺序变化会改变对象分布和 ID。
6. **玩法高度依赖**：`reactor_native.cpp` 中约 60 处 `landscapeHeight()` 调用，涉及玩家高度、射线、建筑放置、掉落物、资源、动物/道具定位等。高度查询 API 必须保持统一并返回明确的未就绪状态，不能让各系统各自拼接区块逻辑。
7. **物理生命周期**：当前 `physicsWorldClearStatic()` 会清理静态体并清理建筑体；不能把它用于每次区块卸载。需要专门的 terrain-chunk handle/add/remove API，不能误删玩家建筑。
8. **持久化**：当前 native persistent state 是固定长度 62 个整数，保存玩家状态和背包，不包含自然资源破坏状态、区块修改、建筑/容器/掉落物的完整区块差分数据。

## 4. 推荐目标架构

保持现有引擎和渲染后端，不引入第二套引擎：

1. **WorldSeed + GeneratorVersion**：每个存档固定 seed、生成器版本、地形配置版本。
2. **全局坐标采样**：高度、坡度、湿度、温度、continentalness、biome 都以绝对世界坐标采样。相邻区块边界必须对相同世界坐标得到同一结果；不能简单给每个 tile 独立随机 seed 后各自生成 Diamond-Square。
3. **Chunk Manager**：用有符号整数 chunk 坐标定位；区块状态包括 queued/generating/CPU-ready/GPU-ready/physics-ready/unloading。异步任务带 generation epoch，丢弃过期结果。
4. **Filament/GLES 渲染适配**：近景高细节、远景低细节；区块 GPU 缓冲区复用；相邻 LOD 使用 skirt 或受控边缘拼接；按视锥和距离剔除。保持当前 100% 渲染分辨率要求，不依赖动态分辨率掩盖性能问题。
5. **Jolt 碰撞区块**：只给玩家附近区块创建 HeightFieldShape；使用独立 handle 精确添加/移除；先保证新碰撞覆盖后再释放旧碰撞，避免玩家掉出世界；玩家坐标不再被全局 terrain bounds clamp。
6. **自然对象**：用 `hash(worldSeed, featureType, globalCellOrFeatureId)` 生成稳定对象 ID 和位置，按 chunk 过滤归属；不要使用依赖生成顺序的全局递增 ID 作为持久身份。
7. **区块差分存档**：保存被采集/破坏的自然对象 ID、建筑、容器内容、掉落物、玩家改造；未改动自然地形按 seed 和 generator version 重建。存档 schema 必须带版本并支持迁移。
8. **导航与 AI**：Recast/Detour 只为活跃/需要的区块构建导航 tile，卸载时按 tile ref 移除；跨区块路径按需拼接。
9. **性能保护**：限制每帧 CPU/GPU/物理提交预算；队列有上限和优先级；优先生成玩家前进方向；对象、网格和物理形状复用；禁止在渲染线程同步生成整块地形。

## 5. 建议实施阶段与验收

### 阶段 A：地形生成底座
- Vendoring FastNoiseLite 和 MIT LICENSE。
- 新建独立的 `WorldTerrainGenerator`，只依赖 seed + absolute world coordinates。
- 加入固定样本测试：相同 seed/坐标结果稳定；负坐标正确；相邻 chunk 的共享边缘采样一致；不同 seed 产生不同地形。
- 先不替换现有 renderer/physics，避免一次性改动破坏当前可玩基线。

### 阶段 B：Chunk Manager + 地形网格
- 以 256m 作为首轮实验 chunk 尺寸候选（不是最终定值），用 129×129 或根据移动端基准调整采样。
- 先实现 CPU chunk generation/cache/eviction 和 seam tests，再接入多区块渲染。
- 测量 Android ARM64 的生成耗时、内存、顶点数和帧时间；不能沿用桌面项目的性能数字。

### 阶段 C：Jolt 区块碰撞
- 添加独立 terrain chunk collider handle。
- 验证加载顺序、卸载边缘、跨区块移动、角色站立/跳跃和建筑碰撞。
- 绝不调用当前全量清理接口来代替单区块卸载。

### 阶段 D：对象、玩法和存档
- 将固定坐标范围和全局顺序 RNG 改成区块坐标确定性生成。
- 改造所有高度查询调用者，使缺失区块时可以请求加载或使用安全的异步状态。
- 增加分块差分存档与迁移测试。

### 阶段 E：优化与验收
- 目标设备 Android ARM64；分辨率维持 100%。
- 测量区块生成队列、GPU 上传、Jolt body 数、导航 tile 数、内存峰值、GC/分配抖动、平均帧时间与 P95/P99 帧时间。
- 验收至少包括：连续跨越 100 个区块无世界边界；重复进入区块地形和资源状态一致；区块卸载后建筑/箱子/采集状态不丢；跨区块碰撞无缝；长时间移动无内存持续增长；低内存设备能降级加载距离而非崩溃。

## 6. 最终接入决策

### 直接引入
- **FastNoiseLite**：已加入 `app/src/main/cpp/third_party/fastnoise/FastNoiseLite.h`，保留上游 MIT LICENSE；新增 `world_terrain_generator.h/.cpp`，并纳入 CMake 编译。它目前是独立生成器底座，尚未接管现有地形查询/渲染/碰撞。上游头文件来自 FastNoiseLite 1.1.1；后续需固定上游 commit，并补 Android ARM64 微基准和坐标测试。

### 只移植算法/参考设计
- **symbios-ground**：只研究水力/热侵蚀与 splat map；必须重做全局坐标连续性，不能直接使用其 per-tile seed 默认生成器。
- **realistic_forest**：参考 Geometry Clipmap、重叠侵蚀 tile、河流/水体和生态流式加载；不复制代码或资源。
- **InfiniteWasteland**：参考 chunk paging、LOD、seam skirt、对象按区块生命周期管理；不复制代码或资源。

### 不接入
- **Bycob/world**：不接入完整库；保留其 TileSystem、HeightmapGround、worker/cache 设计作为 C++ 架构参考，只有在拆清依赖并通过边缘测试后才考虑移植小模块。

### 本次完成状态
- [x] 候选仓库源码/README/CMake/关键模块检查
- [x] 许可证文件核对与未确认许可项目的隔离
- [x] Android ARM64 与当前 C++17 构建兼容性判断
- [x] 当前地形、渲染、Jolt、JNI/玩法、存档关键阻塞点检查
- [x] 接入架构和阶段验收方案
- [x] 给出直接引入/算法移植/仅参考/不接入的最终决策
- [x] FastNoiseLite vendoring、MIT LICENSE 和独立全局坐标高度生成器编译接入（阶段 A 的底座）
- [ ] 将新生成器接入现有 landscapeHeight 和区块网格（需先完成 seam/高度采样测试）
- [ ] 无限区块运行时实现与设备验证（阶段 B-E）

**重要说明：** 无限区块功能尚未完成。本次新增的生成器尚未接管现有地形运行时，当前地图仍是单块有限地形；本次没有获得 Android CI 运行结果，也没有设备实测。不得将生成器源码已加入 CMake 描述为无限世界已完成。
