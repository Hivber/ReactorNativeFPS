# GPT.md — ReactorNativeFPS 对话交接与项目事实记录

> **本文件是 ReactorNativeFPS 项目的长期交接记录。**
> 对话上下文可能因长度限制而丢失；每次围绕本项目开展工作时，开始前应优先读取本文件，结束前应将本次新增的有效信息更新到本文件并提交到项目仓库。
> 不要只依赖 ChatGPT Memory 或当前对话。仓库中的本文件用于让后续对话能够恢复项目状态、约束、决策和下一步工作。

最后更新：2026-12-25  
主仓库：`Hivber/ReactorNativeFPS`  
工作分支：`stable/reactor-nativefps-baseline`

---

## 0. 强制对话交接规则

每次处理 ReactorNativeFPS 项目，都必须遵循：

1. **开始工作前**：先读取目标分支根目录的 `gpt.md`，以仓库当前内容为项目状态基准；再核实分支 HEAD、相关源码和最新 CI。不能仅凭旧对话摘要认定代码状态。
2. **工作过程中**：记录重要的用户决策、需求变更、技术方案、源代码位置、依赖、问题根因、修复内容、测试结果和待办事项。
3. **结束对话前**：更新并提交 `gpt.md`。即使本次只完成调查，也要记录调查结论；如果没有产生有价值的新信息，不必为了形式制造无意义提交。
4. **每次更新应完整但避免堆积重复内容**：维护“当前事实/状态/下一步”，旧决策如已被新决策取代，应标明已废弃或更新，不要让互相矛盾的旧记录继续作为当前要求。
5. **严格区分状态**：已调查、已修改、已提交、CI 运行中、CI 成功、APK 已发布、设备已安装/实测是不同状态。没有证据不得声称完成。
6. **提交前后核对**：确认提交目标是 `stable/reactor-nativefps-baseline`；提交后记录 commit SHA 和文件路径。不要误写其他分支。
7. **CI/APK 记录**：记录 workflow run ID、结果、APK 直链、SHA256、文件大小和发布 tag；没有成功构建或无法验证时明确写“未验证/无 APK”。
8. **下次对话恢复**：优先读取本文件，再检查最新提交和 CI；不要要求用户重复已经记录的项目约束和决策。
9. **本文件是交接记录，不是代码规范的替代品**：具体实现仍须检查当前源码和测试，不能因文档记录而假定实现仍然存在。

---

## 1. 用户工作环境与交付方式

- 用户主要通过 Android 手机、Termux 和 ChatGPT 客户端工作，没有常规桌面电脑环境。
- 优先通过 GitHub 仓库提交代码，再使用 GitHub Actions 构建 Android APK。
- 不要把必须在 PC 上完成的操作作为默认前提。
- 用户需要可直接下载的 **原始 APK**，不要把 APK 包装进 ZIP。此前 ZIP 内 APK 出现过安装错误：`ZipException: invalid stored block lengths (app-debug.apk)`。
- 必须提供真实可验证的链接；没有实际生成的文件不能伪造下载链接。
- 用户希望直接完成有明确授权的工作，不要只给理论建议；但不能谎称已修改、构建、测试或发布。
- 汇报时清晰区分：调查结论、代码变更、commit、CI 结果、APK 发布、设备测试。

## 2. 项目总体定位

ReactorNativeFPS 是 Android 开放世界生存射击游戏，方向参考生存建造玩法与移动端战术射击游戏的交互范式，但必须保持原创实现、原创资源和原创视觉细节。

### 核心技术栈（保持现有引擎）

- Android Java Activity / UI。
- C++17 核心模拟与 JNI。
- Filament 1.75.0 渲染。
- Jolt Physics 5.7.0 物理碰撞。
- Recast / Detour 导航。
- meshoptimizer 网格优化。
- GLB / glTF 2.0 是主要模型与动画资源格式；VRM/VRMA 仅作为未来可选扩展，不应优先替代 GLB。
- 不整体替换引擎，不移植整套 Unity、Godot、O3DE 或 Bevy 渲染栈。

### 世界与游戏模式方向

- 首先完成单人本地世界和本地存档。
- 后续支持合作联机：房主关闭游戏后世界暂停。
- 后续支持自定义服务器和服务器运营配置。
- 玩家离线时不应因离线时间而受到基地损坏/衰减惩罚。
- 用户不希望加入世界 seed 输入 UI；世界 seed 可以在存档内部固定和持久化。
- 不要在游戏 UI/标题使用 “Wasteland”。

## 3. UI / 操作规范

- UI 采用中文。
- 整体布局参考 PUBG Mobile / 和平精英移动射击游戏的信息层级和操作组织，但不复制其专有图标、美术、文案或逐像素界面。
- 所有普通 UI 面板、按钮、卡片和边框统一采用直角/方角；避免圆角卡片和圆角按钮。
- 功能性虚拟摇杆、圆形触控区域可以保持圆形。
- 视觉方向为半透明、紧凑、军事工业风格；白色线性图标、琥珀色选中态。
- HUD 需要支持多点触控：移动、视角、连续射击、压枪等操作可同时发生。
- HUD 主要布局：左侧移动摇杆与独立开火；右侧瞄准、射击、跳跃、蹲伏、卧倒、换弹、交互；底部武器槽/弹药/射击模式；顶部罗盘和状态信息。
- 没有真实地图数据时，不要伪造小地图。
- 不要为了改善帧率擅自降低用户要求保持 100% 的渲染分辨率；优先优化 CPU/GPU 工作量和资源管理。

## 4. 视觉、资源和许可要求

- 目标是高质量、真实感的军事/生存游戏视觉，不接受随意的卡通化低质量替代。
- 用户要求新增模型/资源前先确认；不得未经同意直接塞入新模型。
- 优先 GLB/glTF；检查模型尺寸、朝向、材质、动画、碰撞体和 Android 性能。
- 第三方资产必须核实许可证与来源。Poly Haven CC0 可作为优先来源。
- 不得使用从商业游戏提取的模型、贴图或其他未授权资源。
- 需要将许可证文件与第三方资源一起保存。
- 纹理优化优先无损；不能以明显画质损失换取 APK 体积。
- 树木等高频场景资产需控制面数、材质数量和绘制调用，避免高面数 GLB 导致卡顿。

## 5. 已知玩法方向与约束

- 初始工具：石镐、石斧；不需要不合适的默认 FPS 手臂模型。
- 资源采集按挥动冷却触发；普通命中产出 1–2，最终采集额外产出 3–6（具体值以当前源码和最新需求为准）。
- 资源耗尽后移除相应碰撞体。
- 饥饿、口渴、生命值、容器战利品、掉落物和背包等系统需真实联动。
- 背包/物品栏拖放：拖动物品到目标格出现白色描边，松手放入；继续拖动可换目标；拖到 UI 外松手则掉落到世界（按后续实现状态核对）。
- 武器方向：AK47 等独立武器槽，切换有冷却；不使用一个按钮循环所有武器的设计。霰弹枪模型曾要求移除。
- 建造采用 socket/基础件扩展方向；不要强行引入支撑力上限；预览需区分有效/无效；基础件和墙体对齐 socket；防止地形穿插。
- 领地管理设备确定为 Poly Haven Utility Box 01，游戏内名称“实用工具箱”，不是旧的卡通控制台。
- 动物 AI 的移动方向应与头部朝向一致。
- 已有建筑放置/物理锁导致卡顿的历史问题；改动时尤其注意渲染线程、物理世界锁和建筑容器锁之间的阻塞。

## 6. 启动流程架构决策

用户已明确认可统一游戏宿主架构，避免 Android Activity/window handoff 导致开始游戏后像切换到另一个应用：

- 单一主 Activity / 单一窗口。
- 内部状态机：`LOBBY → LOADING → GAMEPLAY`。
- 大厅、加载、游戏界面在同一根视图/窗口中切换。
- 加载异步化，显示真实进度和阶段信息。
- 尽量复用 Filament Engine、渲染资源与宿主视图。
- 不使用 StartMenuActivity → MainActivity 的 Activity 跳转动画作为大厅到游戏流程。
- 该方案是已确认架构决策；后续需以当前源码核实实际完成度。

## 7. 无限地形：当前技术审计与决定（2026-12-25）

### 7.1 当前地形真实状态

审计时目标分支中的地形仍是有限的单张地形：

- 200×200 米范围。
- 129×129 高度采样。
- 16,641 个顶点。
- 32,768 个三角形。
- 单个地形 mesh / 单个 Jolt HeightFieldShape。
- 旧地形函数 `landscapeHeight(x,z)` 将世界坐标映射到固定地形采样，超出边界会夹取/采样边缘。
- Jolt 角色移动逻辑将 X/Z 限制在单张 heightfield 的边界。
- `reactor_native.cpp` 中约 60 处高度查询调用，涉及玩家、建筑、资源、动物、射线和掉落物等系统。
- `isTerrainOnlyTreePlacement()` 等逻辑存在约 -99..99 的固定边界。
- 旧的自然物生成使用固定区域和顺序 RNG，不适合按任意顺序流式生成区块。
- 旧持久化状态是固定长度 62 个整数，不能完整保存无限世界的区块改动、自然资源破坏状态、建筑、容器和掉落物。
- `physicsWorldClearStatic()` 会清理静态物体/建筑，不可用于每次 terrain chunk 卸载。

以上为审计读取时的源码状态；后续必须核对当前 HEAD，不能假定没有变化。

### 7.2 无限世界目标架构

采用 Minecraft 式持续探索体验，但不照搬 Minecraft 的方块体素表现。目标是连续高度场地形 + 分块流式加载：

1. 每个存档固定 `WorldSeed`、`GeneratorVersion` 和世界配置。
2. 以绝对世界坐标采样高度、湿度、温度、大陆性、坡度、生物群系和材质。
3. 使用整数 chunk 坐标；相邻区块边界同一世界坐标必须得到相同高度。
4. Chunk Manager 管理 queued / generating / CPU-ready / GPU-ready / physics-ready / unloading 状态。
5. 后台生成、玩家前进方向优先、任务队列有上限；旧 generation epoch 的过期任务丢弃。
6. Filament 管理多区块 mesh、GPU buffer 生命周期、视锥剔除、近远 LOD 和接缝。
7. Jolt 只为玩家附近区块创建碰撞；新增独立 terrain chunk handle/add/remove，不能清除建筑或其他静态物体。
8. 移除玩家对单张 terrain bounds 的 clamp。
9. 自然物以 `hash(seed, featureType, globalCellOrFeatureId)` 确定性生成，避免依赖区块生成顺序的全局 RNG。
10. 存档使用 seed + generator version + per-chunk delta：保存已采集/破坏对象 ID、玩家建筑、容器内容、掉落物和其他修改；未修改自然内容可重新生成。
11. Recast/Detour 按需建立/卸载导航 tile。
12. 长期性能目标：移动端内存有界、无区块接缝、无碰撞空洞、无长期内存增长；渲染分辨率保持 100%。

256m chunk 和 129×129 样本只是初始实验候选，不是已最终确定的设计；需 Android ARM64 基准测试后定值。

### 7.3 GitHub 候选项目审计结论

- **FastNoiseLite** — MIT，C++ 单头文件。适合直接作为基础噪声库。需保留 MIT LICENSE、固定上游版本/commit，并进行 Android ARM64 性能与坐标测试。
- **Bycob/world** — MIT，C++。源码中的 `HeightmapGround`、`TileSystem`、`ITerrainWorker`、LOD tile、worker pipeline、cache/reducer 对 C++ chunk 架构有参考价值。完整库依赖和模块较多，不整体接入；只参考/评估移植独立设计。
- **InfiniteWasteland** — C++17/OpenGL 演示，chunk paging、unload、LOD、skirt 等值得参考；依赖 GLFW/GLAD/GLM，不能直接替换 Filament；根目录 LICENSE 未找到，不复制代码或资源。
- **symbios-ground** — MIT，Rust 2024；侵蚀、湖泊/三角洲、splat map 算法值得参考。其按 tile 独立种子生成可能产生边缘接缝，必须改成全局坐标一致采样；不直接引入 Rust crate。
- **realistic_forest** — Rust 2024 + Bevy/wgpu；Geometry Clipmap、重叠侵蚀 tile、河流/海洋/生物群系思路值得参考；根目录 LICENSE 未找到，不复制代码或资源，不引入第二套渲染栈。

### 7.4 已完成的代码变更

已在 `stable/reactor-nativefps-baseline` 新增/修改：

- `app/src/main/cpp/third_party/fastnoise/FastNoiseLite.h`
- `app/src/main/cpp/third_party/fastnoise/LICENSE`
- `app/src/main/cpp/world_terrain_generator.h`
- `app/src/main/cpp/world_terrain_generator.cpp`
- 修改 `app/src/main/cpp/CMakeLists.txt`，将 `world_terrain_generator.cpp` 纳入 native target，并添加 FastNoiseLite include path。
- 新增 `WorldTerrainGenerator::kGeneratorVersion = 1`。
- 生成器以 seed + absolute world coordinates 采样大陆、丘陵、山脊和细节噪声；同一坐标不依赖 chunk 生成顺序。
- 生成器仍然独立，尚未接管旧的 `landscapeHeight()`，也没有实现 chunk manager、Filament 多区块渲染、Jolt chunk collider 或 chunk delta save。
- **当前地图仍然是有限单块地形，不得声称已经实现无限世界。**

相关提交记录（需在后续对话开始时用 GitHub 核对分支 HEAD）：

- 审计报告初始提交：`6a1800ee9c9a928ca0a7aa47b4b6fa626f2232e3`
- FastNoiseLite / 生成器相关提交链曾包括：`fd4bbcd14d10e50369638062fa384ca82f4b9e05`、`485096520c0d33838d83877861d28b3cb258f99a`
- 审计更新提交曾包括：`d549c62086ba23ecefc288058068c46637148b73`
- 生成器版本常量提交：`679ac8d770411e4758e25dd48d582eb973b16e83`
- 最近已确认的生成器 header blob SHA：`487da2bf65c63f2788101b67e95d305754de6b15`
- 最近已确认的生成器 cpp blob SHA：`da414d5be42e1776bea38921538d7d659618ad0c`

完整审计报告：
[INFINITE_WORLD_GITHUB_AUDIT.md](INFINITE_WORLD_GITHUB_AUDIT.md)

### 7.5 最近 CI 状态（2026-12-25）

- 对上述生成器变更没有取得成功的 Android CI 结果。
- Run #1346（run ID `51768841124`）已取消。
- 后续 run #1347（run ID `51768920716`）没有完成正常 build 流程；日志/steps 显示 checkout cancelled，其余构建步骤 skipped。不能记作 CI 成功。
- 当前没有由这次无限地形变更生成并验证的 APK；不得提供旧 APK 并声称包含新生成器。
- 后续必须检查最新 workflow 状态，必要时重新触发/修复 CI，再确认 raw APK、SHA256 和发布链接。

### 7.6 无限地形下一步顺序

A. 先补生成器测试：相同 seed/坐标稳定、不同 seed 有差异、负坐标正确、非有限输入处理、相邻 chunk 共享边缘采样一致；固定生成器版本和参数。
B. Android ARM64 构建和微基准，检查浮点精度、耗时和内存。
C. 建立 Chunk Manager 与 CPU chunk generation/cache/eviction。
D. 适配 Filament 多区块 mesh、LOD、接缝和资源复用。
E. 适配 Jolt 独立 terrain chunk collider 生命周期，移除玩家全局边界 clamp。
F. 改造固定范围自然物生成、所有高度查询调用者、跨区块导航。
G. 实现区块差分存档和 schema migration。
H. 真机连续跨区块、资源重生/破坏、建筑持久化、碰撞、内存和 P95/P99 frame-time 验收。

不要跳过测试直接把新生成器替换到所有旧系统中；应分阶段保持可玩基线。

## 8. 历史构建与 APK 交付记录（较早的有效记录，需按需重新核验）

此前 HUD 相关 CI #1225（run ID `51347000147`）曾成功，并发布过 raw APK：

- Actions: https://github.com/Hivber/ReactorNativeFPS/actions/runs/51347000147
- Release: https://github.com/Hivber/ReactorNativeFPS/releases/tag/android-latest
- APK: https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- SHA256: `4d1fcc34a24a69f483c41572cbbe11977d9f8419dcc674625d50f81eb40d3abf`
- Size: 198,593,923 bytes（约 189.4 MiB）
- 当时用户确认 CI 成功，但没有确认设备安装/实测。
- 注意：该 release tag 曾指向 workflow 逻辑提交而非 HUD 代码提交。以后交付 APK 时必须核对 APK 确实来自当前目标 commit。
- 这份旧 APK 不包含本次无限地形生成器变更，不能当作当前构建。

## 9. 项目工作汇报格式

每次重要工作完成后，按以下事实汇报：

1. **检查基准**：branch、HEAD SHA、源码文件。
2. **发现的问题**：根因和影响范围。
3. **实际修改**：逐项列出文件与行为变化。
4. **提交信息**：commit SHA 和 GitHub 链接。
5. **验证结果**：测试名称、CI run ID、成功/失败/取消；未验证必须明确写出。
6. **APK**：只有实际构建、发布和核对后才提供直链、SHA256、大小。
7. **未完成事项**：列出阻塞和下一步，不把计划描述成成果。

---

## 10. 当前最重要的事实

- 目标分支：`stable/reactor-nativefps-baseline`。
- 现有引擎架构必须保留。
- 用户没有 PC，优先 GitHub Actions + raw APK。
- 普通 UI 必须方角；功能性摇杆可圆形。
- 渲染分辨率保持 100%。
- GLB 优先；第三方资产必须确认许可。
- 启动流程采用单 Activity/单窗口/内部状态机。
- 无限地形目前只完成候选审计和 FastNoiseLite/独立高度生成器底座；旧有限地形尚未替换。
- 每次对话开始先读本文件，结束前更新本文件。


---

## 11. 交接记录更新（2026-12-25，gpt.md 同步）

### 本次核对结果

- 已重新读取本文件，并核实目标分支：`stable/reactor-nativefps-baseline`。
- 更新前分支 HEAD：`f81dc419525e14e884414527714da8a03ddc23de`，提交信息：`Add persistent GPT project handoff and memory rules`。
- 更新前最近源码提交：`679ac8d770411e4758e25dd48d582eb973b16e83`（`Version the procedural terrain generator`）。本次没有修改游戏源码。
- 最近提交序列还包括：`d549c62086ba23ecefc288058068c46637148b73`（更新地形审计）、`485096520c0d33838d83877861d28b3cb258f99a`（更新无限世界审计）、`fd4bbcd14d10e50369638062fa384ca82f4b9e05`（生成器噪声状态所有权修正）。
- 更新前最新 Actions run #1350，run ID `51769450405`，对应 HEAD `f81dc419525e14e884414527714da8a03ddc23de`，检查时状态为 `in_progress`；尚无结论，不能视为 CI 成功。链接：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51769450405
- 其前的 run #1349（`51769040259`）、#1348（`51769014355`）、#1347（`51768920716`）和 #1346（`51768841124`）均为 cancelled。此前无限地形代码尚无成功 Android CI 证据。
- 当前仍无经本次地形生成器变更构建并验证的 APK；未进行真机安装/测试。

### 本次动作与状态边界

- 本次用户要求仅为更新根目录 `gpt.md`；未修改游戏源码、CMake、资源或玩法。
- 更新前已确认仓库默认分支是 `main`，但本项目实际工作分支仍按用户指定使用 `stable/reactor-nativefps-baseline`。后续所有文件更新必须显式指定该分支。
- 本次文档提交会再次触发 GitHub Actions；提交后应重新查询最新 run，不能把更新前 #1350 的状态当作最终状态。
- 下次项目对话应先读取本文件，再核实最新 HEAD、Actions 结果和 APK 发布状态。无限地形仍按第 7 节所列阶段推进，不能宣称已完成无限区块流式加载。


## 12. GitHub 自然场景模型与植被系统候选（2026-12-25）

本次检索目标：寻找适用于 Android + C++17 + Filament 的游戏自然环境资源/生成系统。只做研究，不接入代码或资产。

### 优先候选

- **Midori** — https://github.com/splatterfacegames/midori 。程序化自然资产生成器，当前重点是树木，同时覆盖自然地表 patch、草地密度、苔藓/湿润/裂缝 mask、地被原型、密集多层植被 stand；可导出 GLB/glTF；支持 LOD0/1/2、叶片 billboard/cross-billboard、预算限制、确定性 seed、世界空间无缝 tile 和碰撞胶囊数据。README 列出 oak/pine/palm/jacaranda 等 GLB 示例。仓库显示 Apache-2.0、MIT licenses found，属于混合许可证信号；接入前必须逐个核对具体代码、预设、样例模型和贴图的许可证。Rust CLI 生成资产，不适合直接作为 Android runtime dependency；优先评估为离线资产生成管线。注意 Pivot Painter 2.0 风数据面向 UE5，Filament 需自建风 shader/顶点属性适配。
- **yomotsu/vegetation** — https://github.com/yomotsu/vegetation 。MIT。程序化树、竹、岩石、卵石、草和花；seed 确定性生成，LOD0–LOD3 mesh + LOD4 billboard；部分资产含 collider；有异步 Worker API。它依赖 Three.js/JavaScript，不能直接塞进当前 C++/Filament runtime，但可研究几何生成、LOD 分级和资产导出思路；需要确认是否存在可直接复用的导出路径。
- **tevy** — https://github.com/iruizsalinas/tevy 。仓库说明模型为 CC0 1.0，GLB，提供多个 LOD，覆盖树木、岩石等；但模型文件不直接存放在 Git 仓库，而由网站目录下载脚本获取。适合作为可直接导入的自然模型候选，下载后仍需核验具体模型、贴图、LOD、材质和体积。

### 架构参考（不直接集成）

- **caphindsight/Foliage3D** — https://github.com/caphindsight/Foliage3D 。Godot 4 GDExtension，面向大型开放世界植被，quad-tree chunks、LOD mesh/impostor、MultiMesh draw-call batching；其引擎接口依赖 Godot/Terrain3D，不能直接移植到 Filament。可参考分块/LOD/批处理设计。仓库有 License 文件，接入前需核实具体许可证。
- **AntonBertelsen/ProceduralGrass** — https://github.com/AntonBertelsen/ProceduralGrass 。C++/OpenGL 无限地形草地研究项目，GPU compute 生成地形、GPU instancing、frustum culling、LOD；更适合作为 GPU 草地渲染架构参考，不能直接复用其 OpenGL 渲染代码替代 Filament。
- **AssemblyJohn/Critias-FoliageSystem** — https://github.com/AssemblyJohn/Critias-FoliageSystem 。Unity 植被系统，宣称支持大量树木、草、风、碰撞和 LOD；Unity 绑定强，适合作为功能/设计参考，不作为当前引擎依赖。

### 初步建议

1. 先深度评估 Midori：离线生成多种树种和自然 stand/patch，导出 GLB + scatter/instance 数据；不要把 Rust 工具作为 Android 运行时依赖。
2. 资产库补充优先评估 tevy 的 CC0 多 LOD GLB，先挑少量树/岩石样本做 Filament 兼容性、材质、尺寸、面数和内存测试。
3. 研究 Foliage3D / ProceduralGrass 的 chunk + LOD + instancing 设计，但在现有 Filament 中实现原生批处理，不引入 Godot、Unity、Three.js 或 OpenGL 第二套引擎。
4. 不要一次性导入大量模型。先建立统一资产验收表：授权、GLB 结构、PBR 贴图、LOD、顶点/三角形预算、透明叶片 overdraw、碰撞简化、Android 内存和帧时间。
5. 本次未修改游戏源码、未下载或接入模型、未运行 CI；以上为候选检索结果，不代表已通过项目兼容性验证。


## 13. 自然场景资产筛选标准调整（2026-12-25）

用户实际检查 Midori 后反馈：其模型全部由程序化方式生成，视觉效果不理想且内存占用大。因此撤销此前“Midori 最优先作为自然模型来源”的建议。Midori 仅可在未来需要程序化散布/数据生成时作为技术参考，不作为本项目主要美术资产来源，也不接入其生成模型。

新的筛选方向：优先人工建模/摄影测量/美术制作的真实自然资产；不接受仅凭“游戏就绪”或“支持 LOD”标签判断。需要先查看真实预览、网格和贴图尺寸、LOD 实际层级、单模型与整包体积、材质数量、透明叶片 overdraw，并在 Android/Filament 实测。

本轮外部候选补充：
- **Poly Haven Trees** — https://polyhaven.com/models/nature/trees ，CC0，树木目录包含 13 项并标出部分 LOD。资产由艺术家建模/摄影处理，但高质量源模型可能极大：Fir Tree 01 页面显示 8M tris、下载包约 956.57 MB；Pine Tree 01 显示 17M tris、下载约 1.31 GB。不能原样导入移动端；仅考虑选择具体 LOD/降面、纹理降采样和 atlas 后再验证。树木页面：https://polyhaven.com/a/fir_tree_01 、https://polyhaven.com/a/pine_tree_01 。
- **GodotMark nature benchmark** — https://github.com/Joshkaki00/godotmark/blob/main/art/ASSET_INVENTORY.md 。项目资产清单记录 87 个来自 Poly Haven 的 glTF 自然模型（树、植物、岩石等），整个自然模型集合估算约 50 MB，声称针对 ARM SBC 做优化；另有约 150 MB 全部未压缩资产。值得检查其真实文件和许可证/来源清单，但不能仅凭 README 数字认定适配 ReactorNativeFPS。
- **FoliMesh realistic tree packs** — 示例：https://folimesh.itch.io/realistic-oak-trees-17-game-ready-3d-models 。视觉方向更写实，GLB、LOD、风数据、碰撞信息；但其树形几何仍由自有程序化树工具生成（不是用户要求的非程序化美术模型），且近景可达约 60k tris、付费，因此不列为首选。仅记录为备选观察。
- **KayKit Forest Nature Pack / Quaternius Stylized Nature MegaKit** — 有大量 GLTF/GLB、CC0 和移动端优化说明，但明显是 stylized/low-poly 风格，与本项目当前追求的写实自然环境不匹配，不作为主美术方向。

结论：当前尚未找到同时满足“非程序化生成模型、写实美术质量、低内存、GLB、可用于商业游戏、移动端多级 LOD”的完整免费 GitHub 资产包。下一轮应以逐个挑选经过美术制作的模型为主，不要批量导入整包；先验证单个树/岩石样本，再决定资产来源和优化成本。本轮仅更新研究记录，未修改源码、下载模型、接入资产或运行 CI。


## 14. GitHub 游戏专用树木模型检索（2026-12-25）

用户本次要求在 GitHub 搜索适合游戏使用的 tree 模型。筛选继续遵循第 13 节：优先人工美术制作、写实风格、带游戏 LOD/远景 billboard 的真实模型；不把程序化生成器作为主要模型来源。

### 首要候选：Vestige 的真实树木游戏资产

- 仓库：https://github.com/milnet01/Vestige
- 资产目录：https://github.com/milnet01/Vestige/tree/main/assets/models/nature/gameready
- 许可证清单：https://github.com/milnet01/Vestige/blob/main/ASSET_LICENSES.md
- 已直接检查 GitHub 仓库目录，确认 pine/fir/maple 子目录内确实有可下载的 glTF + .bin + PNG 贴图，不只是 README 宣传。
- Pine、Fir、Maple 目录提供艺术家制作的 LOD0、LOD2 和 Billboard 模型；可用于近景/中景/远景分级。具体 glTF 模型文件与 .bin 数据是分离的，需要完整保留相对路径或重新打包成 GLB。
- Pine 示例 pine_pine_large_1_lod0.bin 约 514,812 bytes，LOD2 bin 约 132,276 bytes；pine_pine_big_1_lod0.bin 约 196,940 bytes，LOD2 约 57,856 bytes。另有小/中/大型 pine 以及 billboard 模型。
- Pine 贴图包含 Bark 与 Clusters 两组 baseColor / metallicRoughness / normal；每张贴图约 0.7–1.6 MB，另有 billboard 贴图。单模型完整运行时内存还需计算 GPU 解压纹理和 mipmaps，不能只看 .bin。
- Fir 目录也提供 LOD0、LOD2、billboard；其贴图同样有多张 MB 级 PNG。
- 许可证清单明确写明这些写实树来自 Sketchfab 作者 LOLIPOP，采用 **CC-BY 4.0**，必须保留署名：3D tree models by LOLIPOP (sketchfab.com/lolipop_1707), licensed under CC BY 4.0. 这不是 CC0；商业使用前应随资源保留完整署名和许可证，并检查源模型页面的具体条款。
- 该仓库的引擎本身是 MIT，但不能把引擎 MIT 误认为树木资产也是 MIT。树木资产按其独立 CC-BY 4.0 处理。
- 结论：这是当前最符合“写实、非本项目程序化生成、游戏专用 LOD”的 GitHub 树木候选，优先评估 Pine/Fir；但尚未在 Filament 导入或 Android 真机验证，也未下载/接入 ReactorNativeFPS。

### 次级候选：GodotMark 的 Poly Haven 自然模型集合

- 仓库：https://github.com/Joshkaki00/godotmark
- 资产清单：https://github.com/Joshkaki00/godotmark/blob/main/art/ASSET_INVENTORY.md
- 已检查清单和 GitHub 目录。清单记录 87 个 Poly Haven glTF 自然模型、CC0；但当前目录将部分模型合并为分组 GLB，例如 Tree.glb、Dead Trees.glb、Bushes.glb、Grass.glb。
- 已确认 GitHub 目录中 Tree.glb 约 5.4 KB，Dead Trees.glb 约 2.47 MB，Bushes.glb 约 0.47 MB；这些大小只能作为仓库文件大小，不能推断视觉质量、单株面数或模型是否适合近景。
- 优点是 Poly Haven CC0 来源和可直接下载的 GLB；风险是树种/LOD 组织方式不如 Vestige 清晰，Tree.glb 极小，必须先查看实际模型预览和 GLB 内部结构。
- 结论：适合用作 CC0 样本和中远景/枯树/灌木候选；尚未通过近景写实质量验证。

### 不作为首选的结果

- MikeFernandez-Pro/just-a-simple-tree、julien-riel/lsystem-tree、3merillon/turbotwig、FrogCosmonaut/cosmo_tree_gen 等是程序化树木生成器；虽然可导出 GLB/LOD，但与用户对 Midori 的实际反馈冲突，不作为主要美术资产来源。
- milnet01/Vestige 中 Kenney Nature Kit 的 22 个 CC0 自然模型是低多边形/顶点着色风格，与写实树木目标不同；不要和同仓库 gameready 写实树木混为一谈。
- realistic_forest 展示了多种树木/灌木/花卉的 LOD0–3 GLB 资产组织方式，但其整体项目使用 Bevy/wgpu，不能引入其渲染栈；还需单独审查资产许可与资产可再分发状态。

### 当前建议与验证顺序

1. 首先取 Vestige 的一棵 Pine（LOD0 + LOD2 + billboard）和一棵 Fir 作为样本；完整下载 glTF、bin、纹理和 CC-BY 署名信息。
2. 先用 GLB/glTF viewer 检查真实外观、叶片 alpha、法线、材质和模型朝向；统计每级 LOD 的顶点/三角形、材质数、纹理分辨率及总字节数。
3. 检查 glTF 扩展与 Filament 1.75.0 的兼容性，必要时离线转换成 GLB，纹理按视觉质量测试压缩/ASTC；保留原始来源和许可证。
4. 在 Android ARM64 上实测单株加载内存、GPU 纹理内存、透明叶片 overdraw、阴影开销和不同树木数量下的 P95/P99 frame time。
5. 只有单株通过后才扩展树种；不一次性导入整包，不把 Godot/Bevy/Three.js 作为运行时依赖。

### 本次状态边界

- 已完成 GitHub 仓库和资产目录检索，并核实 Vestige 与 GodotMark 中实际存在的模型文件和许可证说明。
- 未下载模型到 ReactorNativeFPS、未修改游戏源码或资产、未接入 Filament、未运行 CI、未做真机性能测试。
- 目标分支在本次文档更新前核实 HEAD 为 741dae8f4ede667288f01412d40c3b7c5a71315f；本次只更新项目交接文档。


## 15. 橡树 LOD 测试资产评估与许可阻塞（2026-12-25）

用户上传 `橡树.zip`，批准将该橡树用于独立测试场景。已检查实际 ZIP、manifest.json 和 GLB 内部数据：

- 文件：`橡树.glb`（3,782,644 bytes）、`textures/oak/bark.png`（3,454,322 bytes）、`textures/oak/leaves.png`（1,948,570 bytes）、`manifest.json`。
- manifest 标明 `format=folimesh.export/1`、preset `oak`、seed 1、FoliMesh core/modules 版本；因此它是 FoliMesh 程序化生成的树，不是人工雕刻/扫描树。按用户第 13 节偏好，只作兼容性/LOD 测试样本，不据此确定为最终自然场景主美术资产。
- GLB 2.0，场景根节点包含四个 LOD 子节点：LOD0 29,996 tris（树皮 17,868 + 树叶 12,128）；LOD1 11,982（2,166 + 9,816）；LOD2 4,188（304 + 3,884）；LOD3 1,028（32 + 996）。节点 extras 距离为 0、23.6213m、94.4851m、314.9504m。
- 两种材质：bark 与 leaves；leaves 为 MASK + doubleSided。顶点含 COLOR_0、TEXCOORD_1、_WIND 自定义属性；根节点 extras 有 8 组碰撞 hull 和 wind 属性；GLB animations 数组为空。manifest 标记 wind=true 不等于已有 Filament 可播放动画，需自建顶点风 shader/属性适配。
- 四个 LOD 节点当前同时在一个 scene 中；直接加载可能将四个级别重叠绘制。需先拆成每级独立 asset 或实现可验证的节点可见性切换，再按摄像机距离切换。不要将 24/105/378m 当成准确值；文件真实记录约 23.62/94.49/314.95m。
- 当前 FilamentGameView 已有 PROP_FILES、树木几何扫描、world-prop spatial culling、异步资源加载管线；现有树木索引为 11–13、19、20。还未实现这棵橡树的独立测试场景或 LOD 运行时切换。

### 许可阻塞（必须先解决）

FoliMesh 当前官方许可（2026-10-20 生效）区分免费与付费下载：免费套餐资产只允许非商业用途，且不允许将未加保护的原始资产放进公开下载或开源仓库；付费套餐/资源包资产可用于商业游戏，并允许在公开开源仓库中以可提取形式分发。参考：https://folimesh.com/zh/license 。

因此在用户确认这份橡树是付费套餐/商业许可下载，或提供适用的明确授权前，不得把 GLB/贴图上传到公开 ReactorNativeFPS 仓库，也不得将它打包进公开 APK。用户已批准“测试接入”，但该批准不等于确认 FoliMesh 资产许可等级。

### 本次状态边界

- 已完成 ZIP/GLB/manifest 结构审计和当前 Filament 加载代码路径初查。
- 已确认目标分支 `stable/reactor-nativefps-baseline`，本次检查 HEAD 为 `599f100d705a9738a5695607e15d2267853feec3`。
- 对该 HEAD 的 Actions run #1354（ID `51771678421`）状态为 completed/success；这是既有提交的 Android APK workflow，不是橡树接入构建，也不代表橡树已通过测试。
- 本次未修改游戏源码、未上传橡树资产、未实现测试场景、未运行橡树接入 CI、未真机验证。
- 下一步先向用户确认该导出是否来自 FoliMesh 付费套餐/购买资源包（具备商业许可）。确认后才将测试资产放入仓库并实现独立 LOD 测试场景；若是免费套餐，则只能在不公开分发资产的本地原型方式测试，不能提交原始资产或放入公开 APK。


## 16. 橡树资产购买确认与 FoliMesh 许可规则修正（2026-12-25）

用户明确确认：上传的 `橡树.zip` 是「森林环境超级合集」内置模型之一，且该合集已经购买。该确认作为本项目当前资产来源记录；订单/下载历史由用户账户保存，必要时可作为许可证明。

已重新核对 FoliMesh 官方中文许可协议（生效日期 2026-10-20）：https://folimesh.com/zh/license

### 当前许可结论

- 官方许可第 5.1 条：每个已购买的目录资产包，其包内每一个资产均获得第 2.2 条商业许可；第 2.2 条许可永久、全球、免版税。
- 第 3 条允许将资产用于商业游戏（包括移动端）、修改几何/纹理/颜色/LOD/材质、转换格式，以及用于产品营销；无需署名 FoliMesh。
- **重要限制：第 4(a)、4(b) 条明确禁止将资产作为独立文件、资产包或可提取的原始资源放入公开存储库、文件分享服务或开源仓库；但明确允许将资产打包到游戏构建、引擎归档或标准运行时格式中。**
- 第 5.2 条说明资源包许可专属于买方个人，或购买公司的项目团队成员；不可把原始资产公开分享给无关第三方。
- 第 12 条说明订单历史和下载历史是许可证明。用户已确认购买，但本项目不保存或要求上传支付凭证；如日后需要正式核验，用户账户订单/下载记录即可用于证明。

### 对此前第 15 节的修正

此前第 15 节曾错误写成“付费资源包允许把原始资产放入公开开源仓库”。该说法与当前官方许可第 4 条不符，现明确撤销。正确规则是：**商业游戏使用与修改允许；公开仓库分发原始资产不允许；打包进最终 APK/游戏构建允许。**

### 接入约束与后续方案

1. 可以继续实现橡树的独立 LOD 测试场景、Filament 兼容性和运行时距离切换。
2. 不得把 `橡树.glb`、`bark.png`、`leaves.png` 或转换后可单独提取的模型/贴图提交到公开 GitHub 源码仓库。
3. 源码仓库与资产交付分离：需要为 CI 准备受控的私有资产输入方式（例如仅授权项目构建使用的私有存储/私有仓库和 CI 凭据），再由 CI 将资产打包进 APK；不得把资产解密密钥或私有下载凭据写入公开源码。
4. 不得把 APK 当成原始模型下载包或向用户提供独立模型文件；最终游戏包内标准运行时资产分发符合协议第 4(b) 条的明确例外。
5. 用户购买确认已解除“免费套餐非商业用途”的许可阻塞；但资产尚未接入源码、尚未完成私有 CI 资产供应链、尚未运行橡树接入 CI 或真机测试。

本次仅更新项目许可记录，没有修改游戏源码或上传任何 FoliMesh 原始资产。
