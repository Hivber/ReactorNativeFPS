
# 新增最高优先级要求：图片/Drawable 驱动 UI 开始实施（2026-12-31）

已开始把大厅按钮从 Canvas 程序绘制的矩形底板迁移为可复用 Android Drawable 视觉资源：主按钮/次按钮使用 selector 资源，支持 normal、pressed、selected、disabled 状态；按钮文字仍由程序实时绘制；触控加入按下、移动、取消状态追踪，并要求同一按钮区域内按下和抬起才触发。新增资源位于 `app/src/main/res/drawable/`，`StartMenuView.java` 已接入。当前这只是第一阶段：按钮 Drawable 皮肤已经接入，但大厅背景仍是 Canvas 绘制的示意山脊/树线/河谷，尚未替换成高质量自然场景图片或实时 3D；背包、设置、暂停、死亡、容器等其他界面也尚未完成图片素材化。不得把本阶段描述为全 UI 已完成。动态文字/数值继续由程序绘制，直角与自然生存美术方向不变。

# 新增最高优先级要求：图片素材驱动的混合 UI（2026-12-31）

ReactorNativeFPS UI 长期规范：采用图片素材驱动与程序动态绘制相结合的混合 UI。大厅背景使用高质量自然环境图片或实时 3D 场景；大厅按钮、按钮边框/装饰、功能图标、武器和物品图标优先使用独立图片素材或图集；按钮需有正常、按下、选中、禁用等状态；动态文字、玩家信息、数值、进度条、血量/饥饿/口渴等实时内容由程序绘制；按钮交互和动画由程序控制；可复用的面板纹理使用九宫格或适当切片以适配不同屏幕，纹理通过图集/GPU 复用控制性能。禁止把动态文本/数值烘焙进图片。继续保留自然开放世界生存游戏美术方向、直角 UI，避免军事工业风格。

# 新增最高优先级要求：UI 美术方向纠正（2026-12-31）

用户明确指出“军事工业风格与实际游戏类型不一致”。该决定高于后续旧章节中所有军事工业风格描述：ReactorNativeFPS 是开放世界生存 FPS，不是军事模拟器或战术指挥游戏。禁止把军事工业、迷彩、军用橄榄绿、指挥终端、人工设施天际线作为全局 UI 视觉方向。新的 UI 方向为自然开放世界生存风格：温暖炭黑叠层、石材/木材中性色、森林/苔绿色、克制的陶土/琥珀操作色、赤陶危险色和水体蓝；保留用户确认的直角/硬边 UI、无灰底生存状态 HUD。大厅背景采用自然山脊、树林、河谷，不暗示原版存在人工遗迹或设施。参考 Rust 的背包/制作交互、The Long Dark 的克制生存 HUD 和自然氛围、Once Human 的移动端信息组织；只提取设计模式，不复制专有素材、图标、文案或逐像素布局。

---

# 新增最高优先级要求：UI 全面重写、无雾与卡顿/死亡问题（2026-12-31）

以下要求由用户本轮明确提出，优先级高于本文后续旧 UI 描述；后续实现必须逐项落实，不得只记录计划：

1. **HUD 状态栏不加底灰色 UI。** 生命值、口渴值、饥饿值的数值/状态显示不得增加灰色底板、灰色条形背景或灰色卡片。状态信息应直接叠加在游戏画面上；具体颜色、图标和布局须经完整 UI 参考研究后确定。
2. **游戏中不应存在迷雾。** 不允许用雾效、距离雾、体积雾或人为雾层遮挡/淡化世界。检查渲染器、Filament 材质/天空/后处理、环境配置和地形远景；区分真实天气/云层与用于遮挡的 fog，按用户要求彻底移除迷雾效果。
3. **明显卡顿是必须优先解决的质量缺陷。** 不得把明显卡顿当作可接受现象，也不得只通过降低渲染分辨率/画质掩盖。应测量并定位 CPU/GPU、主线程、渲染线程、JNI、Filament、Jolt、资源加载/解码、锁竞争、GC 和帧时间尖峰；以可复现数据验证修复。保持用户要求的 100% 渲染分辨率。
4. **死亡后必须可以复活/重生。** 死亡流程不能永久卡死或无法返回游戏。检查死亡状态机、玩家实体/物理、相机、输入、存档和 UI 事件链，设计可用的复活/重生流程。现有死亡 UI 被用户明确判定为极其劣质，必须重新设计，不能只微调旧界面。
5. **全面研究游戏 UI 后再决策，并彻底重写 UI。** 必须通过网络研究相关移动端 FPS、生存、开放世界游戏的 HUD、背包/容器、设置、暂停、加载、死亡/复活等界面；比较信息层级、触控布局、可读性、状态反馈和多点触控交互，形成有来源的参考结论，再据此制定统一设计规范并全面重写项目 UI。研究范围应覆盖与本项目功能相关的主要游戏 UI 参考，不得声称真的穷尽互联网“所有游戏 UI”；不得复制其他游戏受版权保护的专有图标、素材、文案或逐像素布局，最终实现必须原创。
6. **研究与执行规则。** 对上述 UI 重写任务，先简明列出本轮实施计划，随后立即开展网络研究和源码审计并执行可直接完成的工作；只有遇到会改变产品方向或需要用户选择的实质决策才暂停。每轮完成后将研究来源、结论、改动文件、测试/CI/设备验证状态写入本文件。

本节是新增最高优先级的产品要求。若后续旧章节与本节冲突，以本节和用户更新后的明确决定为准；但项目事实仍按“实际代码/仓库状态 > gpt.md > ChatGPT 记忆”核实。

---

# 最高优先级工作规则（必须先遵守）

1. **先给计划，随后立即执行。** 对 ReactorNativeFPS 的工作，先向用户简明说明本轮具体计划，然后在同一轮对话中立即执行可执行的步骤，不得只给计划、建议或待办清单就结束对话。
2. **只有确实需要用户决定/选择时才暂停。** 仅在存在会改变产品方向、玩法规则、资源取舍或不可逆操作等实质选择时询问；其余按已确认决策继续。
3. **当前用户最新明确要求：恢复外部资源下载、SHA-256 校验、GLB/glTF 模型加载与实例化。** 重新启用模型读取/下载及 Filament 模型接入；资源通过 Termux `127.0.0.1:8080` 服务提供，不得未经用户授权删除或清理资源。
4. **以事实和仓库为准。** 当前代码与仓库实际状态 > 本文件其余内容 > ChatGPT 记忆。每次操作前检查最新分支/文件状态，避免覆盖并发变更；不得虚报代码修改、测试、CI、APK 或真机验证结果。
5. **不得把计划误当成执行结果。** 尽可能直接检查仓库、修改代码/文档、运行测试、检查 CI；受工具或权限限制时明确指出具体未完成步骤与原因。

---

# 最高优先级工作规则（必须先遵守）

1. **先给计划，随后立即执行。** 对 ReactorNativeFPS 的工作，先向用户简明说明本轮具体计划，然后在同一轮对话中立即执行可执行的步骤，不得只给计划、建议或待办清单就结束对话。
2. **只有确实需要用户决定/选择时才暂停。** 例如存在会改变产品方向、玩法规则、资源取舍、不可逆操作或多个实质不同方案时，先提出一个最关键的澄清问题；除此之外，基于已有明确决策作出合理选择并继续执行。
3. **不得把执行计划误当成执行结果。** 尽可能直接检查仓库、修改代码/文档、运行测试、检查 CI；如受工具或权限限制，明确指出具体未完成步骤与原因。
4. **以事实和仓库为准。** 当前代码与仓库实际状态 > 本文件其余内容 > ChatGPT 记忆。每次操作前检查最新分支/文件状态，避免覆盖并发变更；不得虚报代码修改、测试、CI、APK 或真机验证结果。
5. **当前项目方向：恢复外部模型与资源链路。** GLB/glTF 模型获取、下载、SHA-256 校验、Filament 加载/实例化已按用户最新明确要求恢复；不删除模型、贴图及资源。维持现有 Java + C++17 + JNI + Filament + Jolt 等架构，不擅自全面重写。

---

# GPT.md — ReactorNativeFPS 对话交接与项目事实记录

> **本文件是 ReactorNativeFPS 项目的长期交接记录。**
> 对话上下文可能因长度限制而丢失；每次围绕本项目开展工作时，开始前应优先读取本文件，结束前应将本次新增的有效信息更新到本文件并提交到项目仓库。
> 不要只依赖 ChatGPT Memory 或当前对话。仓库中的本文件用于让后续对话能够恢复项目状态、约束、决策和下一步工作。

最后更新：2026-12-31  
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



## 15. FoliMesh 与橡树模型已弃用（2026-12-25）

用户明确决定：放弃此前上传的橡树模型，并放弃 FoliMesh 网站及其全部资产来源。此前购买的资源包不再作为本项目开发依据。

- 不再下载、研究、接入或测试 FoliMesh 模型。
- 不再为该橡树实现独立场景、LOD、风动画或私有 CI 资产供应链。
- 不将 FoliMesh 作为后续树木/自然资产候选来源。
- 之前第 15、16 节中关于橡树结构、购买、许可和接入计划的内容均已由本决定废止；不应继续作为当前待办。
- 本次没有从仓库删除任何 FoliMesh 资产，因为此前没有将橡树 GLB/贴图提交到项目仓库。

## 16. 当前项目源码进度审计（2026-12-25）

### 审计基准与交付状态

- 目标分支：`stable/reactor-nativefps-baseline`。
- 本次源码审计基准 HEAD：`0a5f6738e10330eb49e37004708b533cd9bc0829`。
- 审计后更新了 `docs/CORE_GAMEPLAY_STATUS.md`，记录本次实际源码状态；文档提交：`2f437066cbd5f1c9839a047912fde66f82f7ecd0`。
- 审计范围：MainActivity、FilamentGameView、reactor_native.cpp、landscape.cpp、physics_world.cpp、building_system / building_world、库存与存档代码、CMake、CI workflow 和项目状态文档。
- 本轮仅做源码/文档审计，没有修改游戏源码，没有安装或运行 APK，没有进行真机测试。

### 当前已有实现（源码级）

- 单 Activity / 单窗口内部状态机 `LOBBY → LOADING → GAMEPLAY`；加载界面等待异步资源上传和成功首帧。
- Filament 1.75.0 主场景渲染、HDRI/IBL、太阳方向光、阴影和后处理；GLB 资源异步上传和实例池。
- Jolt CharacterVirtual 玩家移动、地形高度场碰撞、跳跃/蹲伏、基础多点触控。
- 基础枪械输入/弹药/换弹/后坐力/枪口反馈代码；石镐/石斧多次命中采集，资源耗尽移除世界物件与碰撞体。
- 24 格背包、物品堆叠、点击移动/合并、拆分、物品使用；绳索、绷带、急救包和弹药固定配方。
- 容器目标交互与固定战利品自动发放；生命/饥饿/口渴、食物/水、医疗用品和生存伤害。
- 鸡、鸽子、郊狼、北极熊的游荡/回家/逃跑/追击/攻击/掉落，以及 GLB 动画播放。
- 当前游戏放置路径包含地基/墙、socket、地形检查、碰撞和异步放置；独立 building_world 域模块提供更广的结构/存档 API 并有单测。
- 玩家、世界物件、动物、掉落物、建筑等本地持久化路径；性能监控包含滚动帧时间、P95/P99、阶段耗时、内存和 CSV 导出。
- 树木空间分区剔除和约 100m 世界模型可见距离。

### 当前关键未完成项

1. 背包目前是点击源格再点击目标格，不是用户要求的拖拽；没有拖动跟随、目标格悬停高亮、UI 外释放掉落世界。
2. 容器目前只自动发放固定战利品，没有独立容器库存和双向转移。
3. 装备槽/快捷栏存在占位 UI，完整装备、武器拾取/卸下及装备持久化未完成。
4. 制作只有三种固定物品配方和一项弹药配方；无通用配方库、制作队列、工作台。
5. 建造运行时目前只有地基和墙两类；更丰富的 building_world 域模块虽编译/测试，但不能视为完整游戏系统已经接通。
6. 动物只有简单规则 AI；没有敌对人类 NPC、复杂感知、寻路和导航网格驱动行为。
7. 当前地形仍是 200m × 200m、129 × 129 采样的单块有限高度场；没有 chunk streaming、LOD、跨区块碰撞管理或差分存档。
8. FastNoiseLite 的 WorldTerrainGenerator 尚未接管 `landscapeHeight()`；asset-only policy 仍被当前程序化地形网格/纹理违反。
9. 树木有空间剔除，但没有真正的多级 LOD/billboard；没有遮挡剔除和完整植被批处理。
10. 无多人联机、服务器权威、合作世界、自定义服务器。
11. 没有当前手机的 P95/P99、GPU 帧时间、长时间温控和大规模建筑/植被压力验收；120 FPS 仍是目标而不是结论。

### CI 验证

- 当前源码基准之前最近的目标分支 Android APK workflow #1356，run ID `51775280443`，对应 HEAD `0a5f6738e10330eb49e37004708b533cd9bc0829`，结果 completed/success。
- CI 包含资产检查、源码规则检查、建筑与 GLB 几何扫描单测、meshoptimizer 微基准、ARM64 Debug APK 构建、APK 内容检查和签名验证，并将原始 APK 发布到 GitHub Release。
- 该 CI 不包含 Android UI 自动化、完整玩法端到端测试或真机性能测试；不能据此认定玩法完整或真机验收通过。
- 最新原始 APK Release 资产：`ReactorNativeFPS-Android-ARM64-Debug.apk`，约 207,852,178 bytes；发布链接为 https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk 。该 APK 对应 run #1356 的源码基准，不包含本轮之后的文档变更；用户设备安装/实测状态未知。

### 下一步建议

- 优先实现用户明确要求的背包拖拽与 UI 外释放掉落。
- 随后实现独立容器库存、双向物品转移和持久化。
- 再完成装备槽/武器拾取装备闭环、建造材料消耗和基础单机玩法闭环。
- 无限地形按既定阶段单独推进，先做生成器测试与 ARM64 基准，不直接替换当前地形。
- 建立真机性能基线后再开展针对性优化。

本审计详细内容见 `docs/CORE_GAMEPLAY_STATUS.md`。后续项目对话开始时仍须重新读取本文件、核对目标分支 HEAD 和 CI。


## 17. KTX-Software / KTX2 纹理管线接入（2026-12-25）

用户确认将 KTX-Software 纳入画质/纹理管线。目标是降低未来纹理资产的存储与 GPU 内存成本，同时保持纹理视觉质量；不替换 Filament，也不重复增加运行时解码库。

### 接入前源码核实

- Filament 版本固定为 1.75.0，Gradle 已依赖 `gltfio-android:1.75.0`。
- 已直接检查 Filament v1.75.0 上游 `android/gltfio-android/.../ResourceLoader.java`：`ResourceLoader(Engine, boolean)` 构造函数自动创建 KTX2 provider，并注册 MIME `image/ktx2`；同时注册 PNG/JPEG STB provider。
- 当前 `FilamentGameView` 创建 `new ResourceLoader(engine, true)`，所以 glTF 的 KHR_texture_basisu / KTX2 runtime provider 已由 Filament 自带，不需要额外加入 libktx JNI 或第二份 BasisU transcoder。
- 当前 IBL/skybox 资产仍为 Filament cmgen 输出的 KTX1，由 `KTX1Loader` 加载；不要未经专门迁移和测试就替换成 KTX2。
- 当前游戏 GLB / 地形贴图仍未完成 KTX2 资产迁移。

### 本次实际新增

- 新增 `tools/texture_pipeline/validate_ktx2.sh`：固定下载 Khronos KTX-Software v4.4.2 Linux x86_64 工具包；SHA-256 固定为 `a8781bad05f9624edbf910b7f258cd0a4ba7d3e63b49ecc0a0ab440bf6a0a245`；使用 toktx 将 rocky terrain base-color PNG 临时编码为 UASTC KTX2，生成 mipmaps，显式指定 sRGB，并使用 `ktx validate --gltf-basisu` 与 `ktx info` 检查。
- 新增 `docs/GRAPHICS_TEXTURE_PIPELINE.md`：记录依赖边界、色彩空间规则、资产迁移顺序和验收要求。
- 修改 `.github/workflows/android.yml`：增加 KTX2 工具链验证步骤。
- KTX 工具只在 CI 临时目录运行；测试 KTX2 不打入 APK，不增加当前安装包体积。
- 不引入 KTX-Software Android runtime / libktx JNI，因为 Filament gltfio 已具备 glTF KTX2 provider。

### 状态边界

- 已提交：KTX-Software 离线工具链验证流程和项目文档。
- 已具备：Filament 1.75.0 gltfio 内置 KTX2/BasisU runtime provider（这是原有依赖能力，本次没有重复实现）。
- 尚未完成：将实际游戏模型/地形贴图转换为 KTX2、写入 glTF KHR_texture_basisu、在 APK 中使用 KTX2 资产、真机画质/显存/加载耗时/P95/P99 验收。
- KTX2 编码验证已由 Android CI #1362（run ID `51777489199`）实际运行并成功；日志确认 KTX-Software 4.4.2 完成 UASTC KTX2 编码、`ktx validate --gltf-basisu` 和 `ktx info`。
- 纹理验收必须按语义区分色彩空间：Base Color/Emissive 为 sRGB；Normal/ORM/Roughness/Metallic/AO/Mask 为线性。不可把所有贴图统一标记 sRGB。
- UASTC/ETC1S 的选择必须通过真实画面对比、GPU 最终转码格式和内存测试，不以文件大小作为唯一标准。

### 本次提交链

- `849113d513bcc8ae01043488b545a98754c034de` — Add pinned KTX2 texture pipeline validation script.
- `c9f9cecb4bf60e99384faafefa0a015a8e15462c` — Document KTX2 texture pipeline integration.
- `2d906e579d385e8bd19e383c4b2dc2a88d75deb7` — Add KTX2 validation to Android CI.

后续对话必须重新核对当前分支 HEAD、KTX2 CI 步骤实际结果和 APK；不得声称纹理资产已经迁移。


## 18. 2026-12-25 最新项目核验（KTX2 CI #1362）

### 分支与源码范围
- 已重新读取本文件，并核实目标分支 `stable/reactor-nativefps-baseline`。
- 当前 HEAD：`bacd79785d319ebd3a4d4efac23cbb9f650b11f6`（Record KTX-Software texture pipeline integration）。
- 与源码审计基准 `0a5f6738e10330eb49e37004708b533cd9bc0829` 比较：目标分支 ahead 6 commits、behind 0；差异仅涉及 `.github/workflows/android.yml`、`docs/CORE_GAMEPLAY_STATUS.md`、`docs/GRAPHICS_TEXTURE_PIPELINE.md`、`gpt.md` 和 `tools/texture_pipeline/validate_ktx2.sh`。没有游戏 Java/C++ 源码或游戏资产变更，因此原核心玩法静态审计结论仍适用于当前源码基线。
- 本次是仓库/源码与 CI 静态核验；没有安装 APK、启动游戏或执行 Android 真机测试。

### KTX2 CI 实际结果
- Android APK workflow #1362，run ID `51777489199`，commit `bacd79785d319ebd3a4d4efac23cbb9f650b11f6`：`completed / success`。
- 所有 24 个主要构建步骤成功，包括资产/GLB 引用检查、KTX2 验证、源码约束与单元测试、ARM64 Debug APK 构建、APK 内容与签名检查、Release 上传。
- KTX 日志确认 Khronos KTX-Software 4.4.2：UASTC KTX2 编码成功，`ktx validate --gltf-basisu` 通过，`ktx info` 已输出元数据；临时生成测试纹理 4,877,970 bytes，未打入 APK。
- 这只证明离线 KTX2 工具链在 CI 可用，不代表游戏 GLB/地形贴图已经迁移到 KTX2，也不代表设备端显存/画质/加载性能已验收。

### 最新 APK
- Release tag：`android-latest`，已由 run #1362 更新到当前 HEAD。
- 原始 APK：`ReactorNativeFPS-Android-ARM64-Debug.apk`。
- 下载：`https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk`
- 文件大小：207,852,177 bytes。
- SHA-256：`405094ba7023ccb313fb7af9772d681b965f61b70c3379895628329918fcb9a7`。
- 同时发布 `.apk.sha256` 校验文件；Release 未使用 ZIP 包装。
- APK 已由 CI 验证签名并通过 zip 内容完整性检查；用户设备安装/运行状态未知。

### 当前优先未完成项（代码状态未因本轮文档/管线工作改变）
1. 背包仍为点击源格/目标格，不是真正拖拽；没有目标格悬停描边与 UI 外释放掉落。
2. 容器仍是固定战利品自动发放，没有独立容器库存与双向转移。
3. 装备槽、快捷栏、武器拾取/装备/卸下及持久化闭环未完成。
4. 战斗闭环、敌对人类 NPC、复杂 AI/导航未完成。
5. 建筑运行时仍以地基/墙为主；完整建筑件、材料消耗、维修/升级/领地权限流程未完成。
6. 世界仍是约 200m × 200m、129 × 129 采样的有限单块地形；没有 chunk streaming/LOD/跨区块碰撞/差分存档。
7. 当前地形网格/纹理仍有程序化生成路径；独立 WorldTerrainGenerator 尚未接管。
8. 树木主要是空间剔除，缺少完整 LOD/billboard/遮挡剔除和植被批处理。
9. 没有多人同步、服务器权威、合作世界或自定义服务器。
10. 没有当前设备 P95/P99、GPU 帧时间、持续温控、大规模建筑/植被压力测试；120 FPS 仍是目标而非实测结果。

### 下一步
- 先完成用户明确提出的背包拖拽与 UI 外释放掉落，再做真实容器库存和双向转移。
- KTX2 选择一个小型 GLB 样本，转换纹理并更新 `KHR_texture_basisu`，使用 Filament 1.75.0 在 Android ARM64 真机验证色彩空间、法线、透明度、mipmap、加载峰值、GPU 内存和 P95/P99；通过后才批量迁移。
- 不因本次 CI 成功宣称游戏玩法、KTX2 生产资产或真机性能已完成。


## 19. 背包拖拽交互第一阶段（2026-12-25）

### 已提交的游戏代码
- 在 `MainActivity.HudView` 增加单指背包拖拽状态：跟踪 pointer ID、来源格、目标格和拖动坐标；移动超过触摸阈值后进入拖拽。
- 物品图标跟随手指绘制；拖动源格暂时隐藏原图标；目标格显示清晰白色描边。
- 松手落在另一物品格时，通过既有线程安全 inventory command queue 提交移动；原生逻辑继续负责空格移动、同类堆叠合并、不同物品交换。
- 普通点击延续旧行为（选择/使用物品/制作按钮）；按钮使用按下时的位置判定，避免按下后滑动误触其他按钮。
- 修正背包右侧格子的 hit-test：旧逻辑把屏幕右侧约 10.5% 区域误判为关闭按钮，导致最右列部分格子无法触控；现在只将右上关闭按钮区域作为关闭控制。
- 拖拽取消和 ACTION_CANCEL 会清理指针状态。

### 尚未实现（必须明确）
- 拖到背包面板外松手后，**尚未**生成世界掉落物；当前仅显示取消提示。
- 尚未为普通物品实现世界掉落实体、Filament 占位模型实例池、拾取射线、背包容量回滚和掉落物持久化。
- 还没有 Android UI 自动化或真机手势验证；只能由后续 CI 编译验证源码。
- 当前这一阶段只完成背包格之间的拖拽/描边/跟手，不得把完整拖出 UI 掉落需求标记为完成。

### 提交与验证
- 第一阶段代码提交：`a71f0515ec6978d773a9c070bd8916cdd4dbba33`（Add inventory drag interaction and target highlighting）。
- 边缘格 hit-test、源图标拖动隐藏与拖拽提示修正：`8fe8e19bae52388287546e3fe2197d2f2a020951`（Fix inventory drag hit testing and source rendering）。
- 本轮继续修正按钮按下位置判定与提示文案；最终合并提交 SHA 以当前分支 HEAD 为准。
- Android CI #1366（run ID `51783941776`）在本次后续提交到达时仍在运行；将由包含全部最终改动的后续 run 重新验证。#1365（run ID `51783804606`）因后续提交被取消，虽然其取消前的资产、KTX2、源码规则与多个单测步骤均通过，但不能作为完整构建成功。
- 设备安装、手势体验和真机性能均未验证。

### 下一步
1. 完成普通物品世界掉落实体：复用已驻留的 `box.glb` 通用占位模型（FilamentGameView 中 `modelAssets[15]`），而不是把所有物品错误显示成苹果模型。
2. 原生侧增加带 item ID/quantity 的 dropped inventory item 状态、拾取射线与背包容量校验；掉落/拾取必须原子化，避免物品复制或丢失。
3. 将普通物品掉落纳入世界存档，并兼容旧版世界存档格式。
4. 增加 native 单元测试/源码约束和 CI 编译，之后再进行 Android 真机手势验收。
5. 完成世界掉落后，再继续真实容器库存和双向转移。


## 20. 背包拖出 UI 的世界掉落第二阶段（2026-12-25）

### 本轮源码变更
- `MainActivity.HudView`：拖拽物品在背包面板外松手时，调用新的 `filamentQueueInventoryDrop(slot)`；不再显示“世界掉落尚未接入”的取消提示。请求被接受时提示“已提交世界掉落”，最终结果由原生模拟队列处理。
- `reactor_native.cpp`：新增 `nativeQueueInventoryDrop` JNI 命令；通过现有 `inventoryMoveCommands` 队列传递，避免 UI 线程直接修改背包和世界物件。队列记录源物品 ID，模拟线程处理时再次校验来源格未变。
- 处理掉落命令时，先验证物品 ID、数量、背包格状态、世界物件上限和地形范围，再创建世界物件并清空源格；世界物件使用现有 `WorldProp` modelIndex 15（`box.glb`）作为通用占位模型，物品 ID/数量保存在现有持久化字段 `harvestHits` / `harvestHitsRequired`。
- modelIndex 15 已加入可交互目标。对准后使用现有交互键拾取；原生侧校验物品 ID、堆叠上限和背包容量，容量不足时保留世界物件。拾取成功后移除该世界物件并更新拾取反馈。
- 复用现有 WorldProp 存档字段和 v1 序列化格式，没有改变旧存档 header / record 长度；旧存档仍按原格式读取。新掉落物将随世界物件一并保存。

### 当前状态边界
- 已完成源码接线：背包外释放 → 原生队列 → box.glb 世界物件 → 交互拾取 → 现有世界物件存档。
- 尚未完成 Android 真机拖拽、物品落点、拾取距离、满背包回退、退出重进存档、快速连续操作和多线程压力测试。
- 目前属于实现后待 CI 验证状态；不得宣称设备端功能已验收，也不得声称已发布包含该功能的 APK。
- 复用 WorldProp 的既有存档字段降低了迁移风险，但后续仍需增加专门的 native 测试，覆盖有效/无效 item ID、数量边界、满背包、源格变化、掉落上限和旧存档兼容。

### 提交链
- `5be47b146a84f7b39a13856c847e5fd1508e6f00` — Implement persistent world drops for inventory stacks。
- `714249a88d60cf11cdcb820712f0ba195d4c3a80` — Connect inventory drag release to world item drops。
- `1be8c6780de37005860bc9c77fb9cb0ade31cec4` — Guard queued world drops against changed source stacks。

### CI
- 上一轮 CI #1367（run ID `51784206128`）失败根因是 Maven Central 返回 HTTP 429，发生在 Gradle 配置依赖下载阶段；不是 C++/Java 编译诊断。资源检查、KTX2 检查、源码约束和单测步骤均通过，APK build 未成功启动。
- 已对该失败 job 发起单 job 重跑；本轮三个源码提交会触发新的分支 CI。需要重新查询最新 run 的最终状态，不把旧 run 或正在运行的 run 标记为成功。

### 下一步
1. 核对最新 CI 是否成功；如果仍遇到 Maven 429，再考虑给 Gradle 仓库依赖解析增加有界重试/镜像策略，而不是改游戏依赖版本。
2. 增加 dropped inventory item 专项 native 单测与静态检查，验证数量/ID/容量/旧存档。
3. 真机测试拖出背包、落地可见、瞄准交互拾取、满背包拒绝、存档重载。
4. 再开始独立容器库存和双向物品转移。


## 21. 游戏内反馈设计规范与拾取 HUD 第一阶段（2026-12-25）

### 用户明确的交互原则
- 游戏中不要加入无关、重复、打断操作的系统提示/Toast。
- 建筑放置：玩家通过蓝色/红色预览自行判断有效性；不弹“摆放成功/失败”“支撑力不足”等说明。支撑/碰撞拒绝原因保留开发日志或调试信息，不面向玩家刷提示。
- 采集/拾取：禁止每次采集都弹“已采集物品”“物资已收入背包”这种泛化文字。采用 Rust 类物资拾取反馈：实际物品图标 + 物品名称 + 数量，短暂出现后淡出；不同物品必须显示对应图标和数量。
- 默认优先使用世界表现、准星目标反馈、HUD 图标/数字、状态条和动画表达结果。只有玩家必须立即处理的异常/危险，或明确需要确认的不可逆操作，才考虑使用高显著提示。
- 该规范适用于建造、采集、拾取、背包拖拽、制作、装备、容器交互和战斗反馈；不要为了“让玩家知道系统执行了动作”而滥加文字。

### 本轮实现
- CombatEvent 增加 itemId 字段；JNI combat event payload 从 5 floats/event 扩为 6 floats/event：kind、数量、itemId、x、y、z。Java 消费端同步按 6 项步进解析。
- 动物肉、普通世界掉落物、调试刷出模型拾取事件均附带准确 item ID。
- HUD 拾取反馈复用 InventoryItemCatalog：显示对应物品图标、名称和 ×数量，采用短时硬边矩形信息条；不再显示“物资已收入背包”或固定“获得生肉”文案。
- 背包物品移动失败和拖出 UI 的世界掉落请求不再弹 Android Toast；拖拽本身的跟手/描边反馈仍保留。
- 建筑运行时未发现“摆放成功/失败/支撑力不足”玩家 Toast；放置有效性继续通过蓝/红预览状态表达。本轮没有改变建筑放置判定。

### 提交
- f6bd35de81501ba6c1f57cca402bb71817aa37da — Attach item identity to pickup HUD events。
- 2bdaab6718726fade673f2e6520b1f49b117ec14 — Replace generic pickup text with item icon and quantity feedback。
- dffc068749f16230ebf9c9a6ed6df5322296d335 — Include model item identity in pickup feedback。

### 验证边界
- 已做 GitHub 当前分支源码核对：拾取事件数据布局、Java 步进、物品目录图标/名称绑定、旧泛化拾取文案和拖拽 Toast 已检查。
- 尚待本轮 CI 对 JNI payload 改动进行完整 ARM64 编译、APK 检查和发布；尚未真机确认 HUD 位置、显示时长、图标比例与多次拾取叠加表现。
- 后续还需清理制作/拆分/调试刷出等路径中仍存在的 Toast，按“结果在对应 UI 区域表达，不用系统弹窗打断”原则逐项迁移；本轮暂未全部清理。

- 补充修正：此前采集树木/矿石路径只递增 pickupEventCount，没有发送带 itemId 的 HUD combat event；现已在每次成功采集后发送 itemId 与本次实际获得总量（本次基础数量 + 节点耗尽奖励），避免删除泛化提示后采集完全无视觉反馈。采集物品坐标取采集节点位置。
- 新增提交 `1b3fee60634e0bc7ed932ca77306666bbb7d1b9b` — Show item-specific HUD feedback for resource harvesting。


---

## 22. 全量记忆补录与当前交接快照（2026-12-25）

> 本节补录此前对话中与项目有关、但未完整写入前述章节的长期决策、环境、实现细节、资产边界、历史问题和最新 UI 研究。前面章节保留其历史记录；若旧章节与本节“当前状态/更正”冲突，以本节较新的源码核对和用户明确决策为准。历史审计描述的是当时状态，不自动代表当前 HEAD。

### 22.1 用户开发环境、设备和工作方式（补充完整）

- 用户主要使用 Android 手机，没有常规 PC；通过 Termux、ChatGPT Android 客户端和 GitHub 网页/连接器开展工作。
- Termux 项目路径：`/data/data/com.termux/files/home/ReactorNativeFPS`；用户曾使用的外部存储目录：`/storage/emulated/0/模型包/`。
- 设备上下文：Android 16、aarch64、V2452A、SDK 36；设备具备 root 条件。Termux 环境曾报告 Termux app 2.26.10、Node 26.13.1、npm 12.2.2、git 2.56.1、gltf-transform CLI 4.5.1；Termux 的 `/tmp` 曾遇到权限问题。
- 用户没有 `gh` CLI，不能把 GitHub CLI 当作默认工作路径；优先通过 GitHub API/Actions/仓库连接器完成。
- 用户希望使用 GitHub Actions / GitHub AI 自动化，但所有代码变更、构建和测试结论都必须有实际证据；不能把 AI 提议、代码生成或静态审查写成已经通过构建。
- 当前用户套餐/ChatGPT 客户端版本等产品信息不属于游戏工程配置，不应混入游戏技术事实。
- 交付 APK 时必须是可直接安装的原始 `.apk`，不可以 ZIP 包裹 APK。曾发生 ZIP 内的 `app-debug.apk` 安装报错：`ZipException: invalid stored block lengths (app-debug.apk)`。
- 对每个 APK 应记录对应源 commit、Actions run、release tag、文件名、下载 URL、SHA-256、文件大小和签名/内容检查结果。不能因为 release tag 名称为 `android-latest` 就假定它一定对应当前 HEAD。

### 22.2 分支和 Git 工作规则（补充）

- 唯一指定工作分支：`stable/reactor-nativefps-baseline`；仓库：`Hivber/ReactorNativeFPS`。
- 仓库默认分支曾核实为 `main`，但这不改变用户指定的工作分支。每次写入文件都必须显式指定 `stable/reactor-nativefps-baseline`，不能意外写到默认分支。
- 曾出现本地与远程分支分叉及 non-fast-forward push 拒绝；禁止 force-push。应先 fetch/比较，再按实际历史安全整合。
- 早期基线与提交记录：`a41e824`（用户指定的早期 baseline 之一）；随后有 `11de297`（地形资源文件替换/增加，曾 push non-fast-forward 被拒绝，远端当时被报告为 `b4fe0962`，远端领先约 220 commits，要求 fetch/比较而不是强推）；`2a20177`（Utility Box 领地设备模型）；后续分支 HEAD 曾从 `f005b96` 更新推送至 `7df477c`。这些均为历史节点，不能作为当前 HEAD。
- 用户曾明确要求先完成一组资源整合，再统一提交和触发 CI；如果用户再次指定暂缓提交/CI，必须遵守。
- 当前文档更新前，上一轮交接记录中目标分支 HEAD 只被记为缩写 `6f7005e...`；本次 GitHub 文件读取确认了 `gpt.md` blob SHA `63214a5f0ea5af9ee1f8219d7e5409eb27b721f5`，但这不是 commit SHA。不要把 blob SHA 当作 HEAD。提交文档后以 GitHub 返回的 commit SHA 为本次文档提交；后续需重新核实完整 branch HEAD。
- 项目工作要求：每次开始先读取目标分支根目录 `gpt.md`，再核对 HEAD、源码、最新 CI；结束前把本轮决策/事实/实现/测试/未完成项写回 `gpt.md` 并提交；最后再次核对提交分支和文件内容。
- 对项目任何状态必须区分：想法/设计、已检索、已审计、已修改、已提交、CI 排队/运行/成功/失败/取消、APK 已发布、APK 已安装、设备实测。不得跨级推断。

### 22.3 架构、渲染和物理实现细节（补充）

- 语言和边界：Android Java 负责 Activity/UI/触控与生命周期；C++17 负责模拟/玩法/物理，并通过 JNI 与 Java 通信。
- 当前主渲染路径是 Filament 1.75.0，后端当前使用 OpenGL；旧 C++ GLES 渲染路径仍有代码编译/保留，但不是当前主场景渲染路径。Vulkan 是未来可评估方向，不代表已接入。
- Jolt 5.7.0 负责玩家/静态物理碰撞；Recast/Detour 与 meshoptimizer 已在工程依赖/构建范围，但“已引入依赖”不等于所有运行时导航/优化功能都已使用。
- GLB/glTF 2.0 是模型和动画优先格式；VRM/VRMA 只作为未来可能的动画/角色资产扩展，不优先于 GLB。
- CMake 当前还编译 FastNoiseLite、meshoptimizer、Recast/Detour、建筑相关模块和 GLB 几何扫描代码。每次依赖调整必须核对 Gradle/CMake/ABI/许可证及实际调用路径。
- Filament 资源加载使用异步上传/资源队列；启动流程要求同一个 Activity、同一窗口和宿主视图内状态切换 `LOBBY → LOADING → GAMEPLAY`，异步加载并在首帧真正成功后切换。避免大厅 Activity 到游戏 Activity 的 window handoff/切换动画造成“像打开另一个应用”的割裂感。
- 用户曾明确认可该启动方案并要求照此实施；不得退回多 Activity 交接方案。
- 历史锁竞争问题：建筑放置路径的 Filament `placeBuilding()` / C++ `nativePlaceBuilding()` 曾被审计发现可能在渲染/模拟关键路径上竞争 `physics_world::globalMutex` 和建筑列表锁，造成放置后卡顿/冻结。后续必须检查锁顺序、锁持有时长、跨线程调用和容器拷贝；不得在 render thread 同步等待物理锁或执行重型模型/碰撞创建。
- 用户曾报告大量已放置建筑会导致明显卡顿，即使镜头没有看向它们；优化不能只做视锥内绘制优化，还要检查 CPU 遍历、物理更新、阴影、实例管理、碰撞和保存。
- 性能目标：用户希望长期追求稳定 120 FPS；不能稳住时宁可先锁稳定 60 FPS（约 16.67 ms frame budget），避免 8/16/33/41 ms 级跳变。目标关注 frame-time 稳定性、P95/P99、CPU/GPU 分项和热降频，而不只看平均 FPS。不得把 120 FPS 写成当前实测结果。
- 用户明确要求渲染分辨率保持 100%；优先优化 draw calls、mesh/texture、LOD、剔除、线程/锁、资源生命周期和 GPU 工作，不得擅自降低内部渲染分辨率。
- 目标设备对比曾以《和平精英》极高画质 90 FPS 约 87–90 FPS 的体验为参照；这只是用户的对比目标/观察，不是本项目基准测试结果。

### 22.4 地形和 PBR 资源细节（补充）

- 旧地形审计：有限 200m × 200m、129 × 129 高度场，16,641 vertices、98,304 indices、32,768 triangles；Filament 地面和 Jolt 高度场使用同一组采样。玩家移动曾受边界 clamp。该结构仍是无限地形改造的基线，不能因为独立生成器存在就宣称 chunk streaming 已完成。
- 资源替换决策：用户要求删除旧 `coast_sand_rocks_02` 贴图；使用原名 `rocky_terrain_02` 替换旧岩石草地材质，而不是额外叠加一个“新草地”；`snow_02` 作为独立雪地材质。
- 用户曾确认的资源数量：`rocky_terrain_02` 7 张 PNG（约 88 MB）：`arm`、`diff`、`disp`、`mask`、`nor_gl`、`rough`、`spec`；`snow_02` 8 张 PNG（约 36 MB）：`arm`、`bump`、`diff`、`disp`、`nor_gl`、`rough`、`spec`、`translucent`。共 15 张、约 124 MB。旧资源路径曾被删除；应检查当前分支资源清单，不要依赖旧文件名。
- 用户要求保留源文件命名、正确法线方向、阴影和既有性能目标；检查 Filament PBR 通道映射、分辨率、GPU 内存和纹理加载峰值。
- 过去发生过约 78,612,192 bytes 分配失败、当时可用内存约 50 MB 的 OOM；错误路径曾包含 `coast_ sand.rocks_02_diff_k.png`（日志提取可能有空格误差）。任何纹理/模型迁移必须考虑 Android 峰值内存，不只看压缩包大小。
- Building 石材 PBR 曾加入 `rock_tile_floor_ao`、`arm`、`diff`、`disp`、`nor_gl`、`rough_1k` 等贴图；用户明确不希望建筑贴图使用程序化生成。未来可规划茅草/木/石/铁/钢/类钻石/钛等原创材料等级，但不直接复制 Rust 命名/美术。
- 纹理压缩优先无损或经过实际视觉对比证明无明显损失；不要只为 APK 体积牺牲画质。
- KTX2 相关细节见第 17–18 节：Filament 1.75.0 gltfio 已有 KTX2/BasisU provider；离线 KTX-Software 4.4.2 验证已在 CI 成功，但游戏生产资产尚未转换。IBL/skybox 当前 KTX1 仍由 KTX1Loader 处理，不可未经 loader 迁移直接替换。

### 22.5 植被和自然模型资产选择的完整约束（补充）

- 用户偏好写实、自然、人工美术制作/摄影测量风格的树木，不喜欢仅靠程序化生成器生成的树木外观；用户实际检查 Midori 后认为其模型视觉不理想且内存占用大，因此 Midori 不作为主要模型来源。
- Midori 可在未来作为程序化散布/数据生成技术参考，但不得作为主要树木模型资产来源，也不得默认下载/接入其模型。
- Poly Haven CC0 是优先许可来源之一，但高质量源模型可能非常庞大（例如曾查到 8M/17M tris 和近 1GB/1.31GB 下载包），不能原样放进 Android 游戏；必须挑选/降面/LOD/纹理 atlas 后测试。
- Vestige GitHub `milnet01/Vestige` 的 `assets/models/nature/gameready` 是此前发现的写实游戏树木候选，含 Pine/Fir/Maple 的 LOD0、LOD2 和 billboard，资源许可证清单标注这些写实树来自 LOLIPOP (Sketchfab)，CC-BY 4.0，需要保留署名；仓库引擎 MIT 不能覆盖资产许可证。此前只做目录和许可证检查，没有在 Filament/Android 导入验证。
- GodotMark 自然资产清单曾记录 87 个 Poly Haven glTF 自然模型；仓库中有 Tree.glb、Dead Trees.glb、Bushes.glb、Grass.glb 等候选，但模型极小/分组组织，需要检查实际几何和视觉质量，不能从仓库文件字节数推断近景可用性。
- KayKit / Quaternius stylized 资产不符合当前写实自然目标，不作为主美术方向。
- Foliage3D、ProceduralGrass、Critias FoliageSystem 等只可作为 chunk/LOD/instancing/frustum culling 架构参考，不能将 Godot/Unity/Three.js/OpenGL 第二套渲染栈带入 Filament。
- 用户明确放弃 FoliMesh 网站及其全部资产来源，也放弃此前购买的橡树模型。禁止再研究、下载、接入、测试或推荐 FoliMesh；此前的 oak/FoliMesh 私有 LOD、风动画和 CI 计划全部废止。只有用户明确反转该决定才可恢复。
- 用户曾要求树木模型低多边形到适合移动端，但视觉应写实；单株近景/中景/远景需分级，避免高面数树导致卡顿。必须测 LOD 实际面数、材质数、透明叶片 overdraw、阴影开销、贴图 mip/GPU 内存和大量树 P95/P99。
- 不要未经用户确认直接加入新模型/新资产；第三方模型须随包保存许可证/署名。

### 22.6 游戏系统与玩法决策补充

#### 角色、战斗与生存
- 当前玩法方向为单人本地开放世界生存射击，先闭环单机，再考虑联机。
- 用户希望有生命、饥饿、口渴、食物/水、医疗物品、资源采集、容器、掉落物、背包、建造和武器系统。
- 用户早期明确初始装备只应有石镐和石斧；不要默认生成 FPS 手臂模型（此前免费 FPS arms 模型被用户认为不合适）。AK-47 作为独立武器槽方向；武器槽应分别选择而不是一个按钮循环全部武器，并有切换冷却。此前要求移除霰弹枪模型。
- 石镐/石斧工具动作、朝向曾做过具体调整：石斧模型需要旋转 180° 后再 +45°；石镐姿势曾被认为可以。后续如改模型朝向，须先检查当前资源变换，不要盲目复用历史角度。
- 用户曾要求 M1911 手枪作为后续武器，关注真实手感、音效、后坐力/换弹/弹孔；手枪对建筑伤害应低于建筑专用爆破，石斧/石镐对石材建筑伤害应较低。此为未来玩法意图，当前是否存在以源码为准。
- 采集通过工具挥动冷却判定；用户早期提出普通命中产出 1–2，资源节点最终耗尽奖励 3–6；资源耗尽应移除对应 collider，避免对已耗尽对象继续命中。
- 期望命中反馈包括受击反馈、伤害数字、红色屏幕边缘受伤效果；不要把采集和战斗提示混为泛化 Toast。
- 动物已有鸡、鸽子、郊狼、北极熊等基础行为；需要注意头部朝向和移动方向一致。复杂人类 NPC/导航 AI 未完成。
- 用户曾要求武器换弹动画中动作、动画层级等达到现代商业游戏水准；目前动画/战斗是否闭环必须检查源代码和真机。

#### 背包、物品、容器
- 用户希望背包物品可直接拖拽：拖动时图标跟随手指；进入目标格出现白色描边；不松手可继续移动目标；松手后放入目标格；拖出整个背包 UI 并松手则掉到世界。
- 已实现背包格之间拖动、目标格描边、UI 外释放生成世界物品并交互拾取（具体代码状态见第 19–20 节）；尚未真机手势验收。
- 世界掉落目前用 `box.glb`（`modelAssets[15]`）通用占位模型；item ID/quantity 存在既有 WorldProp 字段 `harvestHits` / `harvestHitsRequired`。这是占位视觉，并非每种物品已有专属世界模型。
- 掉落命令通过原生队列执行；捕获来源 item ID 并在模拟线程重新校验，避免 UI 操作期间源格变化导致错掉其他物品。拾取时检查 item ID、堆叠上限和背包容量；满背包时保留世界物品。
- 用户希望物品 ID 稳定、图标统一为 2D 风格；世界掉落可以暂时用占位 mesh。
- 容器目前仍是固定战利品自动发放/标记已打开，不是独立容器库存；未来需要真正容器格子和双向转移、持久化。
- 装备/快捷槽存在部分占位，完整装备/卸下/武器拾取和装备持久化未完成。
- 制作目前是固定配方按钮，不是通用配方数据库/队列/工作台；用户希望减少操作成功 Toast，让物品/数量实际变化反馈制作结果。
- 物品堆叠、移动、交换、拆分等边界必须原子化，避免复制/丢失；队列满/命令失败的玩家反馈应采用上下文内状态，而非泛化系统 Toast。

#### 建筑与领地
- 用户希望类似 Rust 的 socket 地基/墙扩展体验，但不照搬美术/资产；不需要建筑支撑力/重量上限。允许必要的悬空/碰撞/地形检查，但不要错误地因支撑力不足拒绝正常 socket 扩展。
- 蓝色预览代表可放置，红色代表不可放置；玩家通过预览判断，不弹“放置成功/失败”“支撑力不足”等无意义 Toast。
- 基础件必须是真正地基模型，不可用普通地板代替；墙体要对齐地基 socket 角点，不应任意偏移或插入地形；当前内外侧区分未实现时统一按外侧处理。
- 用户曾报告地基扩展 bug：放置第一个地基后四向都蓝；第二块沿某方向放置后其他三方向变红，只能沿一个方向继续扩展。用户一度要求彻底重写而非继续打补丁；后续提交声称恢复多方向扩展并增加 slope tests，但必须以当前代码/测试/真机重新确认。
- 历史建筑放置会冻结/卡顿；需要避免 render/physics lock 竞争和长时间同步任务。
- 用户选择 Poly Haven Utility Box 01 作为领地管理实体，游戏内中文名称“实用工具箱”；模型约 0.52m 宽 × 1.12m 高 × 0.43m 深。旧的卡通 “Control Console/控制台/据点中枢”方案已否决，不要重新使用。
- 用户不希望固定的火箭发射区/辐射区成为不可建造的建筑保护区；这些位置更应作为随机供应/补给地点。用户倾向减少固定 raid POI 对基地玩法的限制。
- 当前 active JNI building path 主要为地基/墙；独立 `building_world` 模块虽然含更丰富的 piece/support graph/damage/upgrade/repair/serialization API 和测试，但不能声称已接入完整游戏运行时。
- 未来完整建筑还需门、窗、楼梯、屋顶、升级、修理、材料经济、领地权限和存档；不得把模块 API 当成已完成玩法。

#### 世界与联机
- 世界模式方向：Minecraft 式本地世界保存；保存合作世界（房主关闭游戏后暂停）；自定义多人服务器（服务器运营者可配置）。这些是产品决策方向，不是当前实现。
- 玩家离线期间不应遭受基地损坏/衰减/离线 raid 惩罚。
- 不要加入用户可输入的 seed UI；seed 应在存档内部自动生成/固定并保存。
- 当前地形仍为有限单块，世界分块、无限探索、biome streaming、服务器同步都未完成。

### 22.7 性能、日志与质量验收要求补充

- 用户曾提供两份不同画质/帧率日志（一份最高画质 120 FPS、一份最低画质 60 FPS），要求对比原因；项目需要使用实际采样数据而非凭感觉推断。
- 性能监控代码已有滚动帧统计（约 600 帧）、FPS、平均/P95/P99、阶段耗时、内存采样和 CSV 导出；仍需在用户设备上实际采集和解释。
- 用户反馈 Android/data 自动日志应能保存，单靠 root/Termux log 有时出现 0B；调试日志应有可靠落盘与文件大小检查，避免只有空日志。
- 必须记录 frame time 分布、render/simulation/physics/asset upload/lock wait 等分项；大规模建筑/树木时，即使不在镜头内也要测 CPU 与物理负担。
- 质量测试包括冷启动、菜单→加载→首帧、长时间运行温控、内存峰值、场景资源加载、树木/植被密度、建筑数量、连续采集、物品掉落拾取、存档重载、触控并发和多点输入。
- 不能用 CI 的 ARM64 编译成功替代 GPU/设备端性能验收；不能用平均 FPS 替代 P95/P99；不能通过降低分辨率规避问题。
- 构建/依赖网络问题：Maven Central 曾返回 HTTP 429，导致 Gradle 配置阶段依赖下载失败。这不是 Java/C++ 源码编译错误。若复现，先有界重试/镜像与缓存策略；不要为了绕过临时限流随意改项目依赖版本。

### 22.8 第三方组件接入原则和明确选择

- 保留当前 Java + C++17 + JNI + Filament 1.75.0 + Jolt 5.7.0 + Recast/Detour + meshoptimizer 技术架构。
- 不整体替换引擎，不直接移植 Lyra、Luanti、O3DE、Godot 的引擎专属模块；这些项目仅作为 FPS、生存玩法、世界/地形、建筑、导航、网络架构参考。外部组件必须能在当前 Android/Filament/C++17 边界内独立使用，或只作为离线资产工具。
- 用户倾向“合适的外部组件优先，而不是重复自己造轮子”，但引入前需确认许可证、Android ABI、体积、维护状态、API 适配、运行时开销和真实调用价值。
- Recast/Detour 已是依赖不代表运行时 AI 导航已经完成；meshoptimizer 已是依赖不代表所有模型已经优化。
- KTX-Software 接入按第 17 节执行；不重复添加 Filament 已内置的 KTX2 provider。
- FastNoiseLite 是 MIT 单头文件，已加入独立地形生成器；不代表旧地形已替换。
- 不要因为外部仓库宣称“game ready”“mobile optimized”就直接导入；必须审查源码/资产许可证和实际资源。

### 22.9 当前游戏核心源码审计结论（把旧审计更完整地固化）

以下是 2026-12-25 早前静态审计所得，须在后续对话重新核对源码，不能无条件当作当前最新实现：

**当时已在源码层存在：**
- Filament 主渲染、HDRI/IBL、太阳方向光、阴影（曾配置 2 cascades）和后处理。
- Jolt CharacterVirtual 玩家控制、heightfield 碰撞、移动/跳跃/蹲伏、基础多点触控。
- 枪械输入、开火、弹药、换弹、后坐力和枪口反馈的基础代码；并不等于完整战斗。
- 石镐/石斧采集、冷却、资源节点命中次数、耗尽和碰撞移除。
- 24 格背包、物品 ID/堆叠、移动/合并/交换/拆分/使用的部分逻辑；拖拽与世界掉落后续提交见第 19–20 节。
- 绳索、绷带、急救包和弹药的固定制作配方。
- 容器目标交互，但固定战利品自动进入背包，尚无真正容器库存 UI。
- 生命/饥饿/口渴、食物/水、医疗物品和饥饿/脱水伤害。
- 鸡、鸽子、郊狼、北极熊的简单游荡/回家/逃跑/追击/攻击/肉类掉落；Filament GLB 动画。
- Active building system 的地基/墙 socket、地形检查、碰撞和异步放置；building_world 为独立模块。
- 玩家、世界物件、动物、资源状态、容器 opened 状态、掉落物、玩家位置/视角和建筑的本地存档路径。
- 树木空间分区剔除；世界模型 draw distance 约 100m。
- 性能监控与 CSV 导出。

**当时仍未完成：**
- 独立容器库存/双向转移。
- 完整装备、快捷栏、武器拾取/装备/卸下及持久化。
- 通用配方库、制作队列、工作台。
- 完整建筑件、升级/修理/门窗楼梯屋顶、材料经济和领地权限。
- 人类敌人 NPC、复杂感知/寻路/掩体/导航 runtime。
- chunk streaming、地形 LOD、生物群系、跨 chunk Jolt 生命周期、chunk delta save。
- 真正植被 LOD/billboard/occlusion/batching。
- 多人/合作/自定义服务器。
- 当前设备的 GPU frame time、长时间温控和高密度场景压力验收。
- 120 FPS 真机稳定性验收。

### 22.10 背包拖拽与世界掉落的代码/存档精确说明

- Java UI 位于 `app/src/main/java/com/terracore/reactor/MainActivity.java` 的 `MainActivity.HudView`；原生逻辑在 `app/src/main/cpp/reactor_native.cpp`。
- 背包为 24 格，6 列 × 4 行。
- 拖拽状态跟踪 pointer ID、来源格、目标格和拖动位置；超过 touch slop 后进入拖拽；拖动图标跟手，源格图标隐藏，目标格白色描边。
- 放到另一格时调用既有 `filamentQueueInventoryMove(source,target)`，原生队列处理空格移动/同类堆叠/异类交换。
- 放到背包面板外松手调用 `filamentQueueInventoryDrop(slot)`，JNI 新入口 `nativeQueueInventoryDrop` 只把命令排入 `inventoryMoveCommands`；不在 UI 线程直接操作世界/背包。
- 命令带源 item ID，模拟线程执行时重新验证来源格 item ID，避免队列等待期间源格被更改后掉错物品。
- 原生处理先检查 item ID、数量、堆叠上限、world prop 数量上限、有效坐标/地形范围，再生成 modelIndex 15（`box.glb`）世界物件并清空来源格。
- item ID/quantity 复用 WorldProp 的 `harvestHits` / `harvestHitsRequired` 存储，不改变原有 WorldProp v1 record/header 格式。新世界掉落物沿现有 WorldProp 持久化；旧格式仍应可读。
- 世界物品目标可被交互射线选中；拾取校验 ID、堆叠上限和背包容量。容量不足则不移除世界物品；成功才写入背包并移除 WorldProp。
- 关键提交：
  - `5be47b146a84f7b39a13856c847e5fd1508e6f00` — Implement persistent world drops for inventory stacks。
  - `714249a88d60cf11cdcb820712f0ba195d4c3a80` — Connect inventory drag release to world item drops。
  - `1be8c6780de37005860bc9c77fb9cb0ade31cec4` — Guard queued world drops against changed source stacks。
  - `919e3ac0e2114370a45ae3a141ffae026cd8bdc4` — Record inventory world-drop implementation and validation boundaries in gpt.md。
  - `e6d21e7cfb60c8ea67ae350a236d19c707c3f312` — Update gameplay status for world inventory drops。
- 设备端尚未完成拖拽手势、落点、拾取距离、满背包、旧存档重载、快速连续操作和多线程压力验收。应补 native tests：有效/无效 ID、数量上下限、堆叠上限、world prop cap、source slot mutation、inventory capacity、旧存档兼容和原子性。

### 22.11 UI 反馈清理与 Rust 官方行为核对（2026-12-25，本轮新增）

#### Rust 官方一手资料
- Facepunch 官方更新文章：`Missions & QOL`，发布日期 2021-10-07： https://rust.facepunch.com/news/missions-and-qol
- 官方 changelist： https://rust.facepunch.com/changelist/3911
- 官方明确记录：物品拾取弹窗位于屏幕右下角，并显示拾取后背包内该物品的总数量（“Show the total amount of an item in your inventory on the item pickup pop up in the bottom right of the screen”）。
- 这是“背包累计总量”而不只是“本次获得数量”的明确依据。不要把官方更新过度解读为每次工具命中都弹提示；用户要的是采集/拾取成功的资源结果反馈，不是每次挥动都提示。
- ReactorNativeFPS 应借鉴信息结构和时机，不复制 Rust 的图标、字体、动画、精确像素布局或专有资产。

#### 当前分支源码实读（本轮只读，未修改 UI 代码）
- 文件：`app/src/main/java/com/terracore/reactor/MainActivity.java`。
- 读取到的当前代码显示 `HudView` 仍有 `pickupToastUntilMs`、`pickupItemId`、`pickupItemAmount` 三个字段；拾取反馈存在，但变量名仍叫 Toast（实际绘制为 Canvas HUD，不是 Android Toast）。
- `refreshIfChanged()` 读取 `filamentPickupEventCount()` 触发 HUD 刷新。
- `consumeCombatEvents()` 当前按每事件 6 floats 解析：`kind`、`amount/damage`、`itemId`、`x`、`y`、`z`；`kind==3` 时设置物品 ID、数量和约 1,800 ms 显示截止时间。
- 拾取 HUD 当前绘制为屏幕下方中央附近：`left = w*0.5 - unit*0.105`、`top = h*0.775`、`right = w*0.5 + unit*0.105`、高度约 `unit*0.052`；使用矩形背景/边框、`drawItemGlyph()`、`InventoryItemCatalog.name(itemId)` 和 `×本次数量`。当前并未显示背包累计数量，也未采用 Rust 官方右下角位置。
- 该 HUD 的事件 ID/数量接线包括动物肉、普通世界掉落物、调试模型拾取，以及树木/矿石采集；采集事件应携带本次实际总量（基础产出 + 节点耗尽奖励）和采集节点坐标。
- C++/JNI combat event payload 曾由 5 floats/event 扩为 6 floats/event；Java 消费端必须同步以 6 项为步长，任何生产者/消费者不一致都会导致事件错位。后续修改前应再次检查所有 pushCombatEvent 写入端和所有读取端。
- 当前代码还有未清理的 Android Toast（本轮实读确认）：
  - 选择拆分但未选物品：`先选择一个物品堆叠`；
  - 拆分成功/失败提交状态：`已提交拆分一半堆叠` / `拆分请求失败`；
  - 数量不足/背包满：`堆叠数量不足或背包已满`；
  - 制作绳索、绷带、急救包、弹药均显示提交/失败 Toast；
  - 物品格移动成功仍显示 `物品移动请求已提交`（代码中仍存在，需清理）。
- 上述 Android Toast 与屏幕内绘制的 pickup HUD 不是同一种机制；清理时必须分别处理，不能误删真正需要的 HUD。
- 本轮源码还显示若干面板/按钮/条形图使用 `drawRoundRect()`，包括生存状态面板、状态条、顶部按钮、武器槽等。用户已要求整体 UI 使用硬边直角工业风格；后续 UI 清理应逐项检查普通面板/按钮/卡片的圆角，不要把圆形摇杆/功能性圆形触控区误删。
- 当前拾取 HUD 只保存单个 `pickupItemId` / `pickupItemAmount`，快速连续拾取不同物品时可能覆盖前一条；还没有按 item ID 合并数量、队列显示、累计背包数量或多物品排队逻辑。需在下一轮检查并设计，不应假定已支持多条通知。
- 当前显示位置在下方中央，可能与底部武器槽/交互区域冲突；用户希望简洁不打断的提示，建议评估右下角安全区，但需避开右侧跳跃/蹲伏/射击/交互按钮。不能仅机械照搬 Rust PC 布局，应根据移动 HUD 实际安全区布置。
- 本轮只进行了 Rust 官方资料检索与 GitHub 源码阅读，没有修改 Java/C++ UI，没有提交 UI 清理，没有执行 CI，也没有真机验证。

#### 当前 UI 清理下一阶段（按用户原则）
1. 将拾取/采集提示从单条临时变量升级为受控队列或按 item ID 聚合的事件显示；连续同类获得可合并数量，不同物品不能错并或覆盖。
2. 每条提示至少显示准确图标、物品名称、本次获得 `+N` 和背包累计总数；如果累计数无法从事件产生时可靠取得，应由原生侧提供一致快照/事件字段，不能从可能过期的 UI 快照猜测。
3. 根据移动 HUD 安全区重新确定提示位置；Rust 官方 PC 为右下角，但手机布局要避开右侧战斗按键和底部武器栏。
4. 只在成功获得物品时出现采集/拾取提示；工具命中、挥空、节点仍有耐久时不要重复弹出物品获得条。
5. 删除普通成功路径的 Android Toast：制作成功、拆分成功、物品移动成功、世界掉落请求已排队等由背包数量/位置实际变化表达。
6. 对必须处理的失败情况（背包满、材料不足、队列不可用）使用对应物品格/按钮的局部状态、短暂图标/计数/禁用状态或必要的非打断反馈；不要一律静默导致用户无法理解，也不要用无关泛化句子。
7. 建造仍仅使用蓝/红预览；不得新增放置成功/失败、支撑力不足等 Toast。内部拒绝原因写开发日志/调试面板。
8. 全部普通 UI 面板、按钮、卡片、边框保持直角；功能性摇杆和必要圆形操作区例外。
9. 加入对 CombatEvent 6-float payload 的边界/顺序测试或静态约束；检查 ring buffer 容量、事件覆盖、并发生产消费和 UI 刷新。
10. 完成后跑 Java/C++/ARM64 Android CI；CI 成功后才发布 raw APK；最后在 Android 16 真机验证位置、字体可读性、图标、淡出时长、连续多种采集、背包满和多点触控。

### 22.12 最新提交与 CI 状态的历史快照（必须下次重新核对）

- 世界掉落功能对应 CI #1372 / run ID `51805345429`，最终结果曾确认 `completed / success`，对应源码 commit `e6d21e7cfb60c8ea67ae350a236d19c707c3f312`。
- 由 #1372 发布的 raw APK：
  https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
  该 APK 对应 #1372 / `e6d21e7...`，**不包含**后续拾取图标/数量 HUD 与本轮 UI 变更。
- 后续 UI feedback 代码提交链：
  - `f6bd35de81501ba6c1f57cca402bb71817aa37da` — Attach item identity to pickup HUD events。
  - `2bdaab6718726fade673f2e6520b1f49b117ec14` — Replace generic pickup text with item icon and quantity feedback。
  - `dffc068749f16230ebf9c9a6ed6df5322296d335` — Include model item identity in pickup feedback。
  - `1b3fee60634e0bc7ed932ca77306666bbb7d1b9b` — Show item-specific HUD feedback for resource harvesting。
  - 后续文档更新提交在上一轮交接中只记录为缩写 `6f7005e...`；本次没有取得完整 SHA，必须下次核对。
- 最新 UI 代码 CI #1378 / run ID `51806605208` 在上一轮最后一次查询时为 `queued`；本次未重新取得 run 详情，故不能记录为成功或失败。需要下次检查。
- 早期 CI #1367 / run ID `51784206128` 曾因 Maven Central HTTP 429 在 Gradle 配置阶段失败；不是源码编译错误。
- CI #1375、#1376、#1377 曾因后续提交到达而取消，不算成功。
- CI #1362 / run ID `51777489199` 对 KTX2 离线工具链验证曾成功；这不证明生产资产迁移。
- 历史 raw APK 的具体文件大小/SHA 请以对应 run/release 重新核实；不要把旧 release 的哈希用于新 APK。
- 本节记录的是上一次可见状态，不是实时 Actions 查询。下次必须查目标分支最新 HEAD 对应的 workflow，查看 jobs/steps，核对 Release tag 指向和 APK 资产。

### 22.13 本次记忆整理任务执行边界

- 用户本轮明确要求：把所有可用项目记忆/细节尽量完整、不遗漏、不简化地写入仓库根目录 `gpt.md`。
- 本次动作是项目文档汇总，不代表游戏源码/UI 已修改。
- 本节将此前分散在对话记忆、历史审计、用户明确决策、代码读取和 CI 历史中的事实合并记录；若某项为旧审计或历史状态，已注明时间和验证边界。
- 提交本文件后应记录完整 commit SHA，并重新读取文件尾部核实本节确实写入目标分支。


### 22.14 本次写入结果与提交校验（2026-12-25）

- 已将第 22 节完整追加到仓库根目录 `gpt.md`，目标分支明确指定为 `stable/reactor-nativefps-baseline`。
- 文档提交：`a4a920bf468d38523783ac24d0b4a3ba8632c856`（`Expand complete ReactorNativeFPS project memory handoff`）。
- 提交后的 `gpt.md` blob SHA：`60bd4a0361fa05890d579d7abe9c0e8c8373f6b3`；重新从目标分支读取后确认文件长度 44,593 characters，存在第 22 节及第 22.13 节末尾内容。
- 对该文档提交查询 push event workflow runs 时，GitHub 返回空数组；这不是 CI 成功，也不代表 Android APK workflow 已运行。后续仍须检查目标分支最新 workflow。
- 本次只提交文档，没有修改游戏源码、资源、Gradle/CMake 或玩法；未产生新 APK，未进行设备安装/运行测试。


---

## 23. 采集提示与背包操作反馈改造（2026-12-25）

### 23.1 用户确认的交互规范

本次明确要求并作为当前行为基准：

- 采集成功：显示物品图标、物品名称、本次获得数量（格式为 `+N`）和背包累计数量；提示短暂出现后淡出。
- 连续获得同类物品：同一物品的通知合并，累加本次获得数量，并更新背包累计数量与显示时长。
- 连续获得不同物品：不同 item ID 各自独立显示，不得把数量合并到其他物品。
- 工具命中：只使用命中声音、粒子效果和资源节点反馈；普通命中事件不能伪装成获得物品通知。
- 制作、拆分、移动：通过物品栏实际物品/数量变化表达结果，不再使用 Android Toast。
- 建造：维持蓝色有效/红色无效放置预览，不增加放置成功或失败通知。
- 调试控制台中的模型刷出 Toast 不属于制作/拆分/移动反馈，本次保留；后续如用户要求统一清理调试反馈再处理。

### 23.2 本次源码修改

修改文件：

- `app/src/main/cpp/reactor_native.cpp`
- `app/src/main/java/com/terracore/reactor/MainActivity.java`

**Native 事件协议：**

- 原 `CombatEvent` 的 JNI 数据是每事件 6 个 float：kind、damage/amount、itemId、x、y、z。
- 现扩展为每事件 7 个 float，末尾增加 `inventoryTotal`。
- `kind == 3` 且 itemId 有效时，Native 在成功入包后调用 `inventoryCount(itemId)`，将事件产生时的背包累计数量写入事件；非拾取/非采集事件累计数为 0。
- JNI 输出数组按 7 个 float/事件组织；Java 消费端同步改为 7 步长，并从第 7 项读取累计数量。
- 资源节点采集、动物肉掉落、世界物品拾取、调试模型掉落拾取已有 kind=3 事件生产路径，均可使用这一累计数量字段。
- 普通伤害/命中事件仍使用 kind 0/1，玩家受伤仍使用 kind 2；Java 不会将它们显示为物品获得通知。
- 资源节点每次普通工具命中仍会正常产出并入包，但不会发出获得物品提示事件；只有节点耗尽、最终奖励结算完成后才发出 kind=3 通知事件。该通知的 +数量是最终一击正常产出与耗尽奖励之和，背包累计数则包含此前所有命中已入包的资源。这样普通工具命中只显示声音/粒子/节点反馈，采集完成才显示物品获得提示。
- 容器战利品当前仍是原有自动入包流程，未在本次改为逐 item 通知；如果后续要求容器开箱也逐类显示，需要在容器奖励分配处按每个 item 实际接受数量发出 kind=3 事件，不能用一个总数代替多种物品。

**Java HUD：**

- 删除原来只有一组 `pickupItemId / pickupItemAmount / pickupToastUntilMs` 的单通知状态。
- 新增按 item ID 独立维护的 `PickupNotice` 列表。
- 同一 item ID 的新事件累加本次获得量、更新背包累计数并刷新 1.8 秒显示期限；不同 item ID 分别创建通知。
- 当前最多同时显示 5 种独立通知，避免极端事件洪泛造成 HUD 无限增长；超过上限时淘汰最早加入的通知。
- 每条通知显示图标、物品名称、`+N` 和“背包累计 N”。
- 通知到期前最后 350ms 通过 Canvas alpha 淡出；过期后从列表移除。
- 通知采用直角矩形背景/描边；不改变建造预览逻辑。当前通知区域从屏幕高度约 54% 开始向下排列，目的是避开底部武器 HUD；真机上仍需检查是否遮挡准星、武器槽或交互按键。
- HUD 原有每帧 invalidation 保证淡出动画持续更新；拾取事件计数仍触发 HUD 刷新。

**Android Toast 清理：**

- 移除拆分入口的“未选择物品”“已提交拆分”“拆分失败”“堆叠数量不足/背包已满”等 Toast。
- 移除绳索、绷带、急救包、弹药制作请求的成功/失败 Toast。
- 移除物品移动请求已提交 Toast。
- 这些操作只提交原有 Native 命令；实际结果应通过背包格子、堆叠数量和弹药储备等状态变化体现。
- Java 当前仍存在一条调试控制台“模型物品已生成/生成失败” Toast，与本次明确清理的制作、拆分、移动路径无关。

### 23.3 本次提交记录

- Native 事件累计数量与 7-float JNI payload：
  - `0ff5ea675a40862890153bf6d611363ee8335dbd`
  - message: `Include inventory totals in successful pickup events`
- Java 通知队列、按 item ID 合并、累计数量显示、淡出以及制作/拆分/移动 Toast 清理已写入目标分支；随后单独调整通知垂直位置：
  - `3cb719aea081fa1a9391b72b09bb4cb267d5a9c8`
  - message: `Keep stacked pickup notices clear of bottom weapon HUD`
- Java 大块功能变更所在的前序内容提交由 GitHub Contents API 写入；本次工具回执未能恢复该中间提交 SHA。以目标分支当前 `MainActivity.java` 内容和上述后续位置调整提交为准，不要猜测该 SHA。
- 目标分支：`stable/reactor-nativefps-baseline`。

### 23.4 已做检查与尚未验证内容

已做源码层核对：

- 修改前 Java 消费端使用 6-float stride；修改后使用 7-float stride。
- Native 生产/导出端均已同步到 7-float payload，累计数在 kind=3 入包成功事件产生时计算。
- 同类通知按 item ID 合并；不同 item ID 使用独立通知对象。
- 通知绘制包含图标、名称、`+数量`、背包累计数量和 350ms 淡出。
- 拆分/制作/移动路径中的 Android Toast 已删除；仅调试模型刷出 Toast 保留。
- 建造调用路径 `game.placeBuilding(selectedBuildType)` 未修改；本次没有添加建造成功/失败提示。
- 本次没有改动资源采集产出规则、工具声音/粒子或节点命中状态机。

CI：

- Native payload commit `0ff5ea675a40862890153bf6d611363ee8335dbd` 对应 Android APK workflow run #1385，run ID `51807572191`；查询时状态为 `pending`，尚无 conclusion。
- Java HUD 位置调整 commit `3cb719aea081fa1a9391b72b09bb4cb267d5a9c8` 查询到同一 run #1385，查询时仍为 pending。
- Actions: https://github.com/Hivber/ReactorNativeFPS/actions/runs/51807572191
- pending 不等于成功；必须后续复查 run/jobs/steps，确认最终 conclusion。
- 本次没有在本地运行 Gradle、javac、CMake 或 native tests；没有真机安装/运行验证；目前不能宣称编译通过或交互已实测。
- 本次尚未产生可证明包含上述改动的 raw APK；不要提供旧 release APK 作为本次版本。

### 23.6 工具命中与采集完成的边界修正

- 进一步按用户“工具命中只使用声音、粒子、节点反馈，不显示获得物品提示”的明确要求，修正 `tryHarvestTarget()`：资源节点每次命中仍按既有规则将普通产出加入背包、更新节点命中状态/伤痕/声音与粒子事件；只有 `depleted == true`，且最终奖励已经加入背包后，才调用 `pushCombatEvent(kind=3,...)` 并增加 `pickupEventCount`。
- 因此非最终挥击不会弹出物品通知；资源节点耗尽时显示最终一击的基础产出 + 节点耗尽奖励，背包累计数量则是该物品当时真实总量。
- 世界掉落物、动物肉和模型掉落物的成功拾取仍发出 kind=3 通知；普通命中 kind 0/1 和玩家受伤 kind 2 不显示物品获得提示。
- 新增代码提交：`55252150376580c9bb4a26d75989ec2ba9be0d04` — `Show resource pickup notice only when node is depleted`。
- 前一个 Android workflow run #1386 / `51807664021` 是由上一份文档提交触发；在本次最终采集事件修正之前已启动，不能仅凭它证明包含本次 `5525215...` 提交。需要以包含最终修正代码的最新 push run 作为构建依据。

### 23.5 后续验收清单

1. 等待并检查 run #1385 的完整结果；失败时查看失败 job/step 和日志，修复后重新触发 CI。
2. 检查 Native event buffer 的容量/丢弃策略和 7-float 协议的所有生产/消费位置；任何新增 consumer 都必须按 7 项读取。
3. 检查不同物品同时快速获得时 5 条通知的排序、可读性和淘汰策略；同类快速获得必须合并。
4. 真机验证背包累计数量与实际库存一致，尤其是同一 item 分散在多个 stack、连续采集、节点最终奖励和世界掉落拾取。
5. 真机验证 1.8 秒显示、350ms 淡出、通知叠放位置以及图标/长名称/数量文本不重叠。
6. 验证工具命中/挥空/普通战斗伤害不出现物品通知；只有成功入包的 kind=3 事件显示通知。
7. 验证制作、拆分、移动在命令成功后由物品栏实际状态变化体现；失败时不再弹 Android Toast。
8. 验证建造依旧只有蓝/红预览，不出现成功/失败通知。
9. CI 成功后再核对 workflow 对应 commit、release tag 和 raw APK 资产；记录 SHA256、文件大小和直链。
10. 最后在 Android 16 ARM64 设备进行真实操作测试；CI 编译成功不替代设备交互验收。


---

## 24. 树木种类收敛与旧树资产清理（2026-12-25）

### 用户决定
只保留椰子树（coconut_palm）、桃树（peach_tree）、箭袋树（quiver_tree）；其他树种必须从资源、加载注册、树木分类和自然生成入口中移除。灌木、干草等非树木植被不在删除范围。

### 核查结果
- 目标分支：`stable/reactor-nativefps-baseline`。
- 修改前 HEAD：`307adfd83a4cfa12ee6667e01209b84792ef4af7`。
- 运行时资源中存在椰子树 GLB 和箭袋树 glTF、bin、ARM/Diffuse/Normal 贴图。
- 仓库递归文件树中未找到桃树模型/贴图（peach/prunus/fruit-tree 路径均不存在）。因此本次仅登记桃树待接入槽位，不能声称桃树已能显示或生成；需要提供桃树模型及许可信息后接入。
- 发现并移除 leaf_tree、pine_tree、sakura_tree 的注册/生成/候选模型；并移除 MainActivity 中对不存在的 tree_animate.glb 的陈旧加载项。
- 为兼容持久化世界道具 modelIndex，旧索引 11–13 保留为无模型、无生成、非树种的 inert legacy slots；原 14–20 索引含义不变。旧存档中 11–13 的树实例因模型未 ready 而不会恢复；椰子树/箭袋树索引保持稳定。
- Peach tree 预留 index 21；只有真实模型注册并通过几何/地面锚点检查后才会进入树木生成。当前文件路径为空，处于未接入状态。

### 本次修改
- `app/src/main/cpp/reactor_native.cpp`：删除旧树种注册和生成；树木分类仅保留 quiver/coconut/peach；保留旧存档索引槽并新增桃树待接入索引。
- `app/src/main/java/com/terracore/reactor/FilamentGameView.java`：模型名/文件数组与 native 保持 22 项一致；旧树路径置空；树种索引仅保留 19/20/21；桃树路径待补。
- `app/src/main/java/com/terracore/reactor/MainActivity.java`：移除不存在的 tree_animate.glb 加载项。
- 删除候选资产：`assets/model-candidates/leaf_tree_-_ps1_low_poly.glb`、`pine_tree_-_ps1_low_poly.glb`、`sakura_tree_01_-_low_poly_model.glb`。
- 保留 coconut_palm、quiver_tree、apple 果实模型、cliff_shrub、dry_grass。

### 验证边界
- 本次保留既有模型索引，避免旧存档模型编号重排；仍需提交后复查注册表长度/顺序、旧树种残留、生成调用和资源文件树。
- CI 成功也不替代 Android 16 真机世界生成、碰撞和旧存档恢复验证。
- 桃树目前为 reserved/inactive，等待模型资产，不能算已完成。


### 24.5 CI 测试同步
- 原 Android workflow 仍强制要求 leaf/pine/sakura 三个旧候选 GLB，并将它们列为 APK 允许打包的树木；删除资源后会导致 CI 失败。
- 已同步调整 workflow：候选资产清单不再要求旧树；树木输入/打包校验只允许 Quiver、Coconut Palm，以及未来 Peach Tree；APK 校验明确检查椰子树 GLB 和箭袋树 glTF、bin、三张 PBR 贴图。
- CPU 几何扫描测试改为对现存的箭袋树与椰子树执行；workflow 会在临时目录把箭袋树 glTF + bin 封装为 geometry-only GLB，避免将贴图加载与 CPU 几何扫描混淆。
- scanner 测试从 3 个旧树种改为 2 个当前实际存在的保留模型。桃树资产未提供，故不参与模型扫描测试。


### 24.6 Workflow shell escaping correction
- 检查首次 CI 同步提交的 workflow 文本时，发现新加的 shell 行续接、find 括号和 Python BIN padding 转义需要规范为单个反斜杠；已修正，避免 shell 语法与 GLB padding 错误。

---

## 25. 恢复樱花树并确立四树种白名单（2026-12-26）

### 用户最终确认
只保留樱花树（sakura_tree）、桃树（peach_tree）、箭袋树（quiver_tree）、椰子树（coconut_palm）。樱花树明确属于保留项；其他树种继续清除。此前 Section 24 将樱花树列入删除范围的决定已被用户更正，本节为后续执行依据。

### 跨分支核查
- 检查 stable/reactor-nativefps-baseline 及仓库其他分支后，发现 ai/behavior-tree-android-smoke-test、ai/npc-behavior-module、ai/npc-behavior-tree-integration、fix/thread-safe-gameplay-and-m1911、ui/pubg-mobile-inspired-overhaul、work/building-v2-integration 保留了相同的樱花树候选 GLB（blob SHA: 1ab6866a54867614de4056ca9ab65c548a789190）。
- 使用该候选 GLB 恢复资源；不从这些分支整体合并源码，避免引入无关分支变更。

### 本次恢复内容
- 恢复 assets/model-candidates/sakura_tree_01_-_low_poly_model.glb。
- 将同一 GLB 放入 app/src/main/assets/models/sakura_tree_01_-_low_poly_model.glb，使运行时路径真实存在。
- C++ native 模型注册恢复 sakura_tree，继续使用历史 modelIndex 13；旧索引 11、12 仍为 inert legacy slots，14–21 不重排。
- 恢复樱花树的树种分类、GLB 地面锚点/碰撞几何扫描判定和自然生成区域。
- Java PROP_NAMES / PROP_FILES 恢复 index 13 的樱花树映射。
- CI 候选模型校验、树种白名单和 CPU-only 几何扫描扩展为樱花树、箭袋树、椰子树三种已有真实模型。桃树仍为 index 21 的待接入槽位，未找到桃树模型时不得声称已显示或生成。

### 验证边界
- 该提交需要 CI 验证 GLB 格式、几何扫描、Android ARM64 构建和 APK 资源打包。
- CI 通过后仍需 Android 16 真机检查樱花树生成位置、地面贴合、碰撞与旧存档兼容。

---

## 25.1 CI 修复跟进（2026-12-26）

### 最新分支核验
- 目标分支：`stable/reactor-nativefps-baseline`
- 修复前 HEAD：`3f3814ef7479334dfc3e9342ca79085aee631f11`
- Run #1392（ID `51812054904`）失败于 Gradle `:app:mergeDebugAssets`，错误为 `Duplicate resources`：樱花树同时从 `app/src/main/assets/models/` 正式运行时目录和 `assets/model-candidates/` 候选目录复制到 APK 的同一路径。
- 樱花树正式资源已存在，GLB blob SHA 为 `1ab6866a54867614de4056ca9ab65c548a789190`，大小 2,291,004 bytes；Java index 13、C++ index 13、CPU 几何扫描和自然生成入口均已恢复。不要再次复制该 GLB 到生成资源目录。

### 本次修复
- `app/build.gradle`：候选模型打包 Copy 任务仅复制 `box.glb`，不再把 Sakura 候选文件复制到正式运行时资源路径。
- `.github/workflows/android.yml`：将 Sakura GLB 纳入正式必需资源检查和 APK 树木资产检查；候选模型清单不再把 Sakura 当作待打包候选。
- 删除重复的 `assets/model-candidates/sakura_tree_01_-_low_poly_model.glb`，唯一运行时来源保留在 `app/src/main/assets/models/sakura_tree_01_-_low_poly_model.glb`。
- 四树种白名单仍为 Sakura、Peach、Quiver、Coconut Palm。当前真实接入并参与模型加载/几何扫描的是 Sakura、Quiver、Coconut Palm；Peach 的 C++/Java 保留槽位为 index 21，但 `PROP_FILES[21]` 仍为 null，且尚无 Peach GLB，因此桃树尚未显示或生成。不得将预留槽位误报为已完成接入。
- 不改变历史 model index，不触碰灌木、干草等非树木植被。

### 验证状态
- 本节记录的是代码修复意图；只有推送后新 CI 的实际日志才能确认修复通过。仍需验证 ARM64 APK、GLB 扫描和打包树种白名单。

 
---

## 25.2 CI #1393 运行监控与重试记录（2026-12-26）

- 代码基准：`aa1fe761f09fff2c574d517edcd19d3fd8f8b77d`，修复樱花树资源重复打包。
- GitHub Actions run #1393 / ID `51813819962` 已通过资源检查、外部 glTF 引用检查、KTX2 检查，以及 Filament 初始化、树木几何/碰撞、存档、工具挥动、建造系统和 Sakura/Quiver/Coconut CPU 几何扫描测试。
- API 后续仍长时间报告 run 为 `in_progress`，停留在 mesh optimization microbenchmark；不能将其当作 CI 成功。
- 需要新 push 触发一次完整工作流，确认 ARM64 APK 构建、APK 资源/签名校验和 raw APK release 上传。
- 四树种白名单：Sakura、Peach、Quiver、Coconut Palm。Peach 当前仍只有保留槽位，尚无真实 GLB，不得宣称已渲染或生成。


## 25.3 最新 CI 与树种审计（2026-12-26）

### CI #1396 最终结果
- 目标分支 HEAD：`cb8da2403eda49b2bc622b8afbd81fc7ae82b92d`（`Prevent Android CI runs from cancelling each other`）。
- GitHub Actions run #1396 / ID `51814480225`：最终状态 `completed / success`。
- 所有步骤通过：资源/外部 glTF/KTX2 校验、Filament 初始化与存档检查、树木几何与碰撞不变量、建筑系统测试、Sakura/Quiver/Coconut CPU 几何扫描、ARM64 Debug APK 构建、APK 资源校验、签名与 ZIP 完整性检查、Release 上传。
- #1393（ID `51813819962`）最终结论仍为 failure，失败步骤是 raw APK Release 发布（日志为 `Resource not accessible by integration`）；此前任何将 #1393 描述为完整成功的记录均应以此处为准。#1396 已通过 Release 上传验证。
- Release `android-latest` 已有两个原始资产：`ReactorNativeFPS-Android-ARM64-Debug.apk`（207,718,044 bytes）和对应 `.sha256` 文件。APK 下载地址：`https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk`。不是 ZIP 包装的 Actions artifact。

### 四树种接入核查
- 最终白名单仍为樱花树（Sakura）、桃树（Peach）、箭袋树（Quiver）、椰子树（Coconut Palm）；其他树种不得接入。
- 当前真实运行时资源和模型加载/几何扫描：樱花树 index 13、箭袋树 index 19、椰子树 index 20。
- 桃树 index 21 在 Java/C++ 名称表和自然生成逻辑中有保留槽位，但 Java `PROP_FILES[21]` 为 null；仓库目标分支没有 Peach GLB，因此尚未加载、扫描、渲染或生成。CI 中 peach_tree.glb 仅是未来白名单预留，不代表已存在。
- 已检查当前仓库 23 个分支的递归 Git tree，未找到 peach/prunus/fruit-tree 模型路径。不能凭空宣称从其他分支恢复了桃树模型。
- 目标分支当前资产树中仅检出 Sakura、Quiver、Coconut 三种树模型资源。仍需获得具有可用许可证的真实桃树模型，完成导入、Filament 加载、CPU 几何/地面锚点扫描、碰撞和自然生成后，才可称四树种全部接入。
- 注意：当前 CI 的树木资源扫描通过的是 Sakura、Quiver、Coconut 三种；它不能证明 Peach 已完成。

### 后续阻塞项
- 桃树真实模型资源与许可证尚缺；在此之前四树种“全部接入”目标未完成。
- 仍需 Android 16 真机验证树木实际显示、自然生成分布、地面贴合和碰撞；CI 仅证明自动化构建与静态/CPU 测试通过。


---

## 26. 外部 GitHub 组件接入审计（2026-12-26）

### 审计基准
- 仓库：`Hivber/ReactorNativeFPS`
- 分支：`stable/reactor-nativefps-baseline`（通过 GitHub 分支查询确认存在；读取分支文件时需使用 `refs/heads/stable/reactor-nativefps-baseline`）。
- 本次只读检查 Gradle、CMake、关键 Native/Java 源文件、vendored headers 和 Android workflow；没有修改游戏代码，也没有运行新的 CI 或 Android 真机测试。

### 已接入并有实际代码调用证据
- Google Filament 1.75.0：Gradle 引入 `filament-android`、`gltfio-android`、`filament-utils-android`；`FilamentGameView.java` 实际创建 Engine/Renderer/View、加载 glTF、使用 IBL、阴影、AO、动态分辨率等。
- Jolt Physics 5.7.0：CMake FetchContent 固定到 commit `cf16769bb0ede9c45d57d06068ff0689e9702f5c`，编译并链接 `Jolt`；`physics_world.cpp` 实际调用 Jolt 的 PhysicsSystem、CharacterVirtual、BodyInterface、HeightFieldShape 等；`reactor_native.cpp` 调用 Jolt world 初始化/重建和角色移动接口。
- meshoptimizer：CMake FetchContent 使用 tag `v1.3` 并链接；`glb_models.cpp` 实际调用 `meshopt_optimizeVertexCache`；另有仅供开发性能测试的 benchmark target。
- cgltf：`app/src/main/cpp/cgltf.h` vendored；`glb_models.cpp`、`glb_geometry_scan.cpp`、`vrm_loader.cpp` 实际解析 GLTF/GLB、访问 accessor、节点变换和动画数据。
- stb_image：`app/src/main/cpp/stb_image.h` vendored；`glb_models.cpp` 实际调用 `stbi_load_from_memory` 解码纹理，`landscape.cpp` 使用该头文件。
- FastNoiseLite：`third_party/fastnoise/FastNoiseLite.h` vendored；`world_terrain_generator.cpp` 实际使用 OpenSimplex/Perlin/FBm/Ridged 生成世界高度噪声。
- VRMC VRM parser + nlohmann/json：`third_party/vrm/VRMC/VRM.h` 和单头文件 `nlohmann/json.hpp` vendored；`vrm_loader.cpp` 实际包含并使用两者解析 VRM 0.x/1.0 扩展。

### 已纳入构建，但实际玩法调用尚未证实
- RecastNavigation 1.6.0：CMake FetchContent 拉取并链接 `Recast`、`Detour`、`DetourCrowd`，但本次检查的 Android Native target 源文件清单及关键运行时代码未发现 Recast/Detour API 调用或导航网格构建/寻路入口。当前应标记为“已编译/链接，尚未证实运行时使用”，不能称完整寻路系统已接入。

### 仅用于开发/CI，不属于游戏运行时组件
- Google Benchmark：只在 `tools/perf/CMakeLists.txt` 的 meshoptimizer microbenchmark target 中使用。
- Khronos KTX-Software：由 `tools/texture_pipeline/validate_ktx2.sh` 下载并用于 CI 纹理格式验证；不是 Android APK 的运行时依赖。
- Kenney Particle Pack：导入的是 CC0 VFX PNG 资源和许可文本，不是运行时代码库。

### 本分支未发现正式接入证据
- Oboe、FCL、PostHog SDK：当前分支的 Gradle/CMake 依赖声明和本次检查的源码中未发现接入证据。
- Godot、O3DE、Luanti、Lyra：仍是架构/玩法参考，不是移植进本项目的组件。
- `.gitmodules` 不存在；主要 C++ 依赖通过 CMake FetchContent 或 vendored 单头文件集成，而非 Git submodule。

### 审计限制与后续
- 本次是基于指定分支关键构建文件和源文件的静态审计，不等同于全仓库符号级扫描、依赖许可证完整审计、APK SBOM 或真机运行验证。
- 后续应为 Recast/Detour 明确实现实际 NavMesh 构建与寻路调用，或从运行时链接中移除未使用依赖；并核对 cgltf/stb_image 等 vendored 库的版本、许可证和来源记录。


### 26.1 运行时调用链复核补充（2026-12-26）
- 进一步检查 `reactor_native.cpp` 的世界初始化和动物 AI：`nativeSetWorldSeed()` 调用 `generateWorldProps()`、`spawnAnimals()`、`rebuildJoltWorld()`；动物的漫游、逃跑、追击、领地返回和避让目前由直接方向向量/转向逻辑实现，没有调用 Recast/Detour。
- `RecastNavigation` 当前只是 CMake FetchContent + link target；没有运行时 NavMesh 构建、`dtNavMeshQuery` 路径查询或 AI 路径跟随证据。
- `FastNoiseLite` 被独立的 `WorldTerrainGenerator` 类使用，但在本次检查的游戏初始化/主 Native 调用链中没有找到该类的实例化或调用。当前游戏可见地形由 `landscape.cpp` 内部的 `terrain()` 及其自有噪声函数生成。因此 FastNoiseLite 属于“已编译的独立地形生成模块，尚未证实接入当前游戏地形”，不能表述为当前游戏地形正在使用 FastNoiseLite。
- 当前地形高度采样、碰撞高度场由 `landscape.cpp` 提供，Jolt 使用该高度场；动物 AI 也通过 `landscapeHeight()` 取地表高度。未来接入 Recast 时必须基于同一份实际地形网格/高度场构建，避免渲染、物理和寻路地面不一致。
- 本次补充仅为静态调用链审计，没有修改运行时代码，也没有执行新的 Android CI 或真机测试。


## 27. Recast/Detour 动物地形寻路首轮接入（2026-12-26）

### 本次实现
- 新增 `animal_navigation.h/.cpp`，以现有 `landscapeCopyMesh()` 导出的真实渲染地形三角网格构建 Recast 高度场、紧凑高度场、区域/轮廓、多边形网格和 detail mesh，再创建 Detour 单 tile NavMesh 与查询器。
- 导航参数首版：cell size 1.0m、cell height 0.20m、最大坡度 48°、agent height 1.8m、radius 0.35m、climb 0.45m；对窄边缘执行 radius erosion。
- 动物漫游、追击、逃跑、领地返回仍由原状态机决定目标；可用路径时由 Detour 提供全局路线方向，现有局部动物避让、转向、速度和战斗距离逻辑保留。路径点和目标缓存位于运行时按动物 ID 建立，不改变动物存档布局。
- 世界种子初始化前确保地形网格已构建，并建立 NavMesh；读档后清空路径缓存，让动物按当前存档状态重新规划。
- 当前 NavMesh 仅基于地形表面；树木、资源、玩家建筑等动态/静态障碍物尚未烘焙进导航数据，不能把本阶段描述为完整障碍物寻路。若 Detour 查询失败，AI 保留原方向 steering 回退。

### 构建与验收状态
- 本提交尚待 Android ARM64 CI 编译验证；尚未执行 Android 16 真机动物行为测试。
- 重点检查 Recast 1.6.0 API/链接、NavMesh 构建是否成功、坡地可达性、路径缓存重规划频率、动物状态切换及回退逻辑。
- 不改动 FastNoiseLite、地形生成算法、动物存档格式、树木白名单或玩家物理控制。


### 27.1 实现提交与验证边界补充（2026-12-26）
- 首轮 Recast/Detour 代码提交：`0ce4bef82599b10372fdcc760c7bd1b17d1b199a`（新增导航模块、CMake 编译入口、动物状态机路径 steer 接入及本节初始记录）。
- 修正 Recast 导航模块 `std::unique_ptr` 所需的 `<memory>` include：`4574641e647e9d655c9427e6dafa3e966d1b227a`。
- 增加世界初始化日志，明确记录 NavMesh 是否成功建立及直接 steering fallback：`558e17dcc76a2ec4e2b5a3e51b75d6dfedfcac47`。
- 当前分支 HEAD 为上述日志提交。GitHub Actions 按该 SHA 查询 push workflow runs 返回空数组；本次连接提供的 GitHub 工具没有 workflow_dispatch 动作，故不能从本会话启动该 workflow。不得宣称 Android 编译或 CI 已通过。
- 尚未验证的风险：Recast/Detour Android 1.6.0 编译/链接、Recast 构建实际成功率、坡度与边界路径质量、NavMesh 初始化耗时/峰值内存、动物目标变化时路径更新表现。运行日志将记录初始化 ready/unavailable；需要 CI 或设备日志确认。
- 当前首版只将地形坡度/边缘纳入 NavMesh；没有将树干、资源节点、建筑等障碍物烘焙为不可行区域，也没有动态障碍物重建。不能称为完整环境避障。


## 28. 动画、音频、资源加载与网络子系统审计（2026-12-26）

审计基准：`stable/reactor-nativefps-baseline`，审计时 HEAD 为 `c0dbc478f0bf302d9f326d2a808039ca18328245`。本轮为只读源码审计；除本节项目记录外，没有改动游戏代码、依赖或资源。未运行 Android 编译、CI 或真机测试。

### 渲染引擎文档纠偏
- 当前 `MainActivity.startGameplay()` 实际创建 `FilamentGameView` 并把它加入主游戏根视图；主场景由 Filament 渲染。
- `FilamentGameView` 创建 Filament Engine/Renderer/Scene/AssetLoader/ResourceLoader，调用 `resourceLoader.asyncUpdateLoad()`，并执行 `renderer.beginFrame()` / `renderer.render()`。
- `FilamentPreviewActivity` 是独立模型/VRM预览器。旧版 `docs/OPEN_SOURCE_COMPONENT_AUDIT.md` 中“主游戏仍为 GLES、Filament 仅预览”的结论已经过时；`docs/THIRD_PARTY_COMPONENTS.md` 和部分架构文档也需要后续统一校正。
- 主游戏仍有项目自有 GLES 代码路径/旧 `LegacyGameView` 遗留；不能因此把当前主场景 renderer 描述为 GLES。需后续单独审计哪些 GLES 代码仍是活跃功能、哪些仅为遗留。

### 音频
- 当前音效后端是 Android Framework `SoundPool`，最大并发流数配置为 8；没有发现 Oboe、AAudio wrapper 或其他第三方音频引擎接入。
- `MainActivity.GameRenderer` 负责 SoundPool 初始化与音效事件桥接；主游戏创建该对象作为 audioBridge，并由 Filament 游戏循环轮询事件。不要误把这个旧的 `GLSurfaceView.Renderer` 辅助类当作当前主画面 renderer。
- 仓库内可确认的音频资产只有 `app/src/main/assets/audio/gunshot.wav`。代码还尝试加载 `reload.mp3`、`dry_fire.mp3`、`footsteps.mp3`，当前资源树中未发现这些文件，存在运行时缺失日志风险。
- 采集、砍伐、建筑受击音效通过后台线程从固定 URL 下载 MP3，限制 8 MiB、检查响应状态/MIME/MP3头并缓存到 app cache。该逻辑是远程音效下载，不是多人网络系统；还需单独核验这些音效的实际授权、网络失败体验及离线可用性。不要未经批准替换或新增素材。
- Oboe 仅在未来需要连续环境音、混音、低延迟输入/输出或空间音频且测量证明 SoundPool 不足时再评估；当前不建议并行增加第二套音频后端。

### 动画
- 主游戏动物实例若 GLB 含动画 clip，则通过 Filament gltfio 的 `Animator` 获取动画数量/时长，并在游戏帧中调用 `applyAnimation()`、`updateBoneMatrices()`。这是现有实际运行时动画能力。
- `VRMAPlaybackRuntime` 使用 Filament gltfio Animator 加载并播放 VRMA；`VRMSpringBoneRuntime` 自行解析 VRM Spring Bone 并做固定步长模拟。这两者由 `FilamentPreviewActivity` 创建/更新，属于预览/实验路径，不是当前玩家角色动画管线。
- 未发现 ozz-animation 等第三方动画运行时依赖。当前不应为“引入组件”而重复引入动画引擎；优先先把玩家/武器/动物的动画状态、clip命名、混合、生命周期和性能预算梳理清楚，再决定是否需要专门的 C++ 动画库。

### 资源加载与格式
- 游戏资产主要随 APK 打包在 Android assets 中，由 Android `AssetManager` 读取；GLB/纹理加载路径使用项目代码、Filament gltfio、cgltf 与 stb_image。
- Filament 的 `ResourceLoader` 负责 glTF 资源加载/异步更新；模型注册、世界道具实例管理、可见性裁剪和加载进度整合仍由项目代码维护。
- Gradle 的 `prepareModelPackAssets` 将根目录 model-pack 中选定的 GLB 复制到生成资产目录；未发现 Play Asset Delivery、Android Asset Delivery 或其他按需大型资源包系统。
- 不建议此阶段接入新的资产分发 SDK。当前先解决资源体积、同步 I/O、加载峰值内存、资源生命周期与加载进度准确性；当 APK 体积或热更新需求明确后再评估按需交付。

### 网络与多人
- 当前依赖清单没有 ENet、GameNetworkingSockets、WebSocket 或其他多人网络 SDK；源码树中没有发现完整的客户端/服务器传输层实现。
- `reactor_native.cpp` 中的 `networkId`、`networkMs`、建筑网络/拓扑相关命名属于本地建筑对象标识/耗时统计或结构关系，不能作为多人联机已实现的证据。
- Android Manifest 的 INTERNET 权限与上述远程 SFX 下载相符，不能据此推断存在多人联网功能。
- 多人联机尚未接入。未来设计应先确定权威服务器、状态同步、预测/回滚、存档/断线恢复与安全边界，再在 ENet 与 GameNetworkingSockets 等候选中择一，不要现在提前增加网络依赖。

### 本轮结论与优先级
1. 更正旧文档：Filament 是当前主游戏 renderer；FilamentPreviewActivity 才是预览专用。
2. 音频保持 SoundPool，先补齐/核验缺失本地音效与远程音效授权、离线回退；无证据支持现在引入 Oboe。
3. 动画先梳理主游戏动物/武器/玩家动画管线；VRMA/Spring Bone 仍是预览实验能力，暂不引入 ozz。
4. 资源加载先做 I/O、内存峰值和异步生命周期审计；暂不引入 Asset Delivery。
5. 多人网络系统目前不存在；先完成网络架构设计，再决定 ENet 或 GameNetworkingSockets。
6. 本轮仅静态源码审计；不代表这些子系统已通过 Android 编译、CI 或真机验证。


## 29. 主游戏资源加载与内存峰值首轮审计（2026-12-26）

审计基准：`stable/reactor-nativefps-baseline`，基准 HEAD `f4e9cd0909a1686cb9a19b58cdeed9f5fbe33581`。本轮只读审计主游戏 `FilamentGameView`、`MainActivity`、`landscape.cpp`、`reactor_native.cpp`、Gradle 资源配置和 Git tree 文件大小；没有修改游戏代码、模型或贴图。未运行 Android 构建、CI、Profiler 或真机测试。

### 仓库资源体积统计
- `app/src/main/assets/` 共 58 个文件，Git tree 原始文件总量 228,251,257 bytes，约 217.7 MiB。该数字是仓库原始资源体积，不是 APK 下载大小，也不是运行时 RAM。
- 其中 `environment/terrain/` 有 15 张贴图，约 123.6 MiB。
- `textures/building/stone/` 约 21.1 MiB。
- `models/m1911.glb` 约 17.7 MiB；源码引用在 `FilamentPreviewActivity.MODEL_FILES`，是预览模型，不在主游戏当前 `PROP_FILES`、`ANIMAL_FILES`、工具或 AK 主场景加载列表中。它仍可供预览使用，不应直接删除。
- `models/vegetation/coconut_palm/coconut_palm.glb` 约 11.3 MiB；它是主场景 `PROP_FILES[20]` 中的保留树种，不能作为废弃资源处理。
- `models/coyote.glb` 约 9.8 MiB，`models/polarbear.glb` 约 9.5 MiB，`models/chicken.glb` 约 4.6 MiB，均由主场景动物模型列表引用。

### 地形贴图的真实使用情况
- 主游戏 `FilamentGameView.buildTerrainGlb()` 只读取 rocky_terrain_02 的三张贴图：`diff_2k`、`nor_gl_2k`、`arm_2k`；合计原始文件约 61.43 MiB。读取后通过 `readTerrainTexture()` 下采样到最长边不超过 1024，再重新编码为 PNG 并嵌入运行时生成的 terrain GLB。
- `snow_02` 目录全部 7 张贴图在本轮检查的主游戏运行时核心源码中没有找到路径引用，合计约 35.77 MiB。
- rocky_terrain_02 剩余 4 张（mask/spec/rough/disp）在本轮检查的主游戏运行时核心源码中没有找到路径引用，约 26.43 MiB。
- 因此当前主场景未引用的上述地形贴图约 62.20 MiB。注意：这是对主游戏核心运行时加载路径的引用检查，不等于证明整个仓库/工具链绝无引用；删除前必须全仓库复核、核对许可与未来用途。当前不删除任何贴图。

### 主游戏加载路径和确定的内存风险
- `loadGameScene()` 在创建场景时，先同步遍历所有非空 `PROP_FILES`，调用 `readAsset()`、树几何扫描和 `assetLoader.createAsset()`；随后再读取动物和掉落模型、创建/预分配 FilamentInstance、读取地形数组并构建 terrain GLB。完成这些步骤后才开始 `beginNextResourceLoad()`。
- 这意味着 Filament `ResourceLoader.asyncBeginLoad()/asyncUpdateLoad()` 的异步阶段主要处理 glTF 资源解码/上传进度；它没有让前面的 AssetManager 文件读取、Java byte[] 分配、模型 `createAsset()` 解析和场景预分配自动变成异步。
- 主场景 `readAsset()` 使用无文件长度上限的 `ByteArrayOutputStream` 完整读取单个资产后返回 `byte[]`。没有针对异常大模型、异常贴图或资源损坏的统一字节上限。
- 所有道具 GLB 会先被创建为 FilamentAsset；之后才根据当前世界实例数量决定是否将其加入资源上传队列。零实例模型会被释放/销毁，但此前仍然承担过读取与解析成本。
- 资源上传队列目前逐个调用 `asyncBeginLoad`，每帧 `asyncUpdateLoad`；资源完成后释放源数据并挂入场景。这有利于限制并发上传峰值，但不能证明整个启动阶段的峰值内存已受控。
- `readTerrainTexture()` 已通过 BitmapFactory bounds pass 和 `inSampleSize` 将三张源贴图下采样至最长边 1024，并回收 Bitmap；这是已有的有效优化，不应误报为仍直接解码完整 2K 图片。
- 但 `buildTerrainGlb()` 同时持有三张重新编码的图片 byte[]、顶点/索引 ByteBuffer、ByteArrayOutputStream 的内部 buffer、`toByteArray()` 产生的 bin 副本和最终 GLB ByteBuffer/数组。多个完整副本可能短时共存，是下一步值得量化和减少的 Java 堆峰值。
- `beginNextResourceLoad()` 在 `asyncBeginLoad(asset)` 返回 false 时只记录错误、释放源数据、跳过该资源并继续队列；这可能导致某个模型/材质未上传但加载流程最终仍报告 100%。后续应考虑将关键资源加载失败显式传递到加载状态，而不是静默完成。
- `destroyFilament()` 当前先对正在进行的 ResourceLoader 调用 `asyncCancelLoad()`，再销毁 FilamentAsset / ResourceLoader / AssetLoader；这是此前针对 asyncCancelLoad 生命周期崩溃调整后的正确方向，本轮不改动该顺序。

### 本轮风险分级
1. **高优先级：启动峰值内存尚未量化。** 同步读取/解析所有模型、实例预分配和地形 GLB 构建都发生在首批资源上传开始前；缺少每阶段 Java/native/GPU 内存采样。
2. **高优先级：异步资源失败可能被降级为“继续加载”。** 必须区分资源上传失败、非关键资源缺失和关键场景资源失败。
3. **中优先级：terrain GLB 构建临时副本。** 应用流式/分块写入或直接创建 Filament 顶点/索引/纹理资源的方案前，先做等价性测试与峰值测量。
4. **中优先级：约 62.2 MiB 地形贴图未见主场景引用。** 需要确认这些是未来候选还是遗留文件；在确认前只记录，不删除。
5. **中优先级：预览专用 M1911 资源约 17.7 MiB。** 目前由预览 Activity 使用，不是主游戏启动加载项；不能简单删除，但可考虑未来按需/独立资源包。
6. **低优先级：readAsset 缺少统一上限与可观测性。** 可增加按资源类别的大小校验、读取耗时和失败路径日志。

### 下一步建议（暂不自动改代码）
- 先给主游戏启动各阶段加轻量诊断：文件读取字节数/耗时、createAsset 耗时、待加载资产数、每个异步资源进度/失败、terrain GLB 最终字节数；Android 侧记录 Java heap/native heap/PSS，避免只靠估算。
- 将关键/非关键资源分级，并让关键资源 asyncBeginLoad 失败明确进入错误状态；非关键资源才允许 fallback。
- 再优化 terrain GLB 的多次完整内存复制；保留现有 1K 下采样与图像回收。
- 对未引用贴图做完整引用与许可复核后，再决定是否移动到源候选目录/独立资源包；不可直接删除四种白名单树模型或未来仍需的 M1911。
- 只有测量证明需要时才引入 Asset Delivery 或其他资源管理库；目前首要问题是现有加载流程的同步阶段与峰值内存，而非缺少第三方库。

### 验证边界
- 本轮依据 Git tree 文件大小和源码静态路径分析；未获得 APK 实际压缩大小、设备 PSS/Java heap/native heap、GPU 显存、Android 构建或 CI 结果。
- 不能声称本轮修复了 OOM、启动崩溃或异步加载失败；没有修改游戏运行时代码。


### 29.1 现有性能监控对启动峰值的覆盖缺口
- `PerformanceMonitor` 已采集 PSS 与 native heap，但 `backgroundSampler` 只在首次/每隔 10 秒调用 `sampleMemory()`，后台采样任务每 5 秒调度一次。
- 启动阶段若在约 3 秒内出现 OOM/SIGSEGV，当前周期采样很可能没有任何一次命中峰值；现有 HUD/日志中的 PSS/nativeHeap 不能代表启动期间峰值。
- `PerformanceMonitor.export()` 当前 CSV 只导出帧时间和各阶段 CPU 时间，不包含 PSS/native heap 时间序列，也不覆盖尚未进入稳定渲染帧的启动步骤。
- 下一轮诊断应在加载关键阶段边界进行低频、受控采样（例如场景初始化前、模型解析批次后、terrain GLB 构建后、每个异步资源上传完成后、首次渲染前），并把阶段名、时间戳、PSS、native heap、Java heap allocated/available/max、待处理资源数和当前资源字节数写入 app 私有 logs。不要每帧采样，也不要在内存压力最大的时刻额外复制大数组。
- 采样自身应容错，不能让诊断失败阻断游戏启动；日志需在崩溃后仍可从 app 私有目录提取。当前只是审计结论，尚未实现这些新增采样点。


## 30. 启动资源加载与内存管理五项修复（2026-12-26）

目标基准：`stable/reactor-nativefps-baseline`，父提交 `7fbbbbc70ab15c10dd76cc2443b903c36808ea3a`。

### 30.1 启动内存诊断
- `PerformanceMonitor.recordStartupStage()` 新增独立诊断线程；在加载阶段边界异步采集 PSS、native heap、Java heap used/free/max、累计 AssetManager 读取字节数/文件数、待上传资源数。
- 诊断写入 app 私有目录 `files/logs/startup_memory.csv`，逐事件 append+close，崩溃后可从 app 私有文件提取；同时写入 `ReactorStartupMemory` Logcat。
- `FilamentGameView` 记录场景开始、native/world 初始化、道具几何扫描、模型解析批次、动物实例预分配、地形 GLB 构建、资源队列开始、每个资源完成和首帧。
- 诊断任务独立于帧线程，采样异常只记录警告，不阻断启动；Activity 销毁时安全停止诊断线程。
- `readAsset()` 增加单文件 64 MiB 上限，统计成功读取字节数与文件数。

### 30.2 关键资源加载失败处理
- 引入与 pending assets/entity sets 一一对应的资源标签。
- `asyncBeginLoad()` 对任意队列资源返回 false 时，不再释放后跳过并错误报告 100%；改为抛出带资源标签的异常，由已有初始化/帧失败路径停止渲染并显示错误。
- 对异步进度增加 finite 与范围校验；非法进度会进入已有失败保护。
- 只有所有排队关键资源完成异步上传后才会设置 `resourcesReady=true` 并发布 100%；每个资源开始/完成均有日志和阶段内存记录。

### 30.3 地形 GLB 构建峰值优化
- 重写 `buildTerrainGlb()`，保留原有顶点格式、法线、UV、顶点色、索引、PBR贴图引用和 GLB JSON 布局。
- 不再创建单独 vertex ByteBuffer、index ByteBuffer、ByteArrayOutputStream、bin.toByteArray() 和其完整副本；预计算布局后直接向最终 GLB ByteBuffer 写入顶点、索引和贴图。
- 保留现有 1K 地形贴图下采样；图片写入最终 GLB 后释放临时 image 数组引用。
- 对顶点/索引/总 GLB 长度做整数溢出检查，并校验图片偏移和 GLB 最终长度；buffer.byteLength 不包含 GLB BIN chunk 最终对齐填充。
- 地形资产创建后清空局部 GLB/地形 JNI 数组引用，允许 GC 回收临时对象。

### 30.4 按世界实例数优化模型读取顺序
- 保留 native 世界生成依赖：先对所有道具 GLB 执行 CPU 几何扫描并注册碰撞盒/地面锚点，再生成世界。native `preparePropModels()` 依赖这些几何信息。
- 对 CPU 扫描成功的道具模型，推迟 Filament `createAsset()` 到世界生成与存档恢复、实例数统计之后；未使用模型不再创建 FilamentAsset。
- 若非树模型 CPU 扫描失败，则回退到原有 Filament 解析/边界注册路径；树木扫描失败仍作为关键错误处理。
- Quiver Tree 外部 buffer/贴图只在当前世界实际存在箭袋树时读取并加入 ResourceLoader。
- 模型 index 15 通用掉落物 fallback 仍始终加载；四树白名单槽位与资源路径不变，桃树槽位继续保留但没有虚构模型。

### 30.5 ResourceLoader 生命周期
- 核对 Filament v1.75.0 源码：`asyncCancelLoad()` 会取消解码任务并 flush Engine；取消必须在销毁正在被异步任务引用的资产之前执行。
- 保留顺序：render thread 上取消 in-flight 任务 → 销毁资产 → 销毁 ResourceLoader / AssetLoader / Provider → 销毁 Engine；增加当前取消资源名称和取消完成日志。
- 资源取消只在 `asyncResourceLoadInFlight` 为 true 时调用；已完成资源不会重复取消。
- 不并行销毁或跨线程释放 Filament 对象。

### 验证边界
- 提交后检查所有队列标签/数组长度一致性、GLB布局公式、几何扫描与 fallback 路径、模型延迟创建分支和生命周期控制流。
- Android 编译、CI、APK 安装和真机内存曲线仍需真实验证；未经这些验证不得宣称修复已在设备上生效。
- 诊断日志路径：`/data/user/0/<package>/files/logs/startup_memory.csv`（package目录随安装包而定）。


### 30.6 后续源码复核修正与 CI 记录（2026-12-26）
- 修正箭袋树外部资源路径变量作用域；将首次游戏帧诊断点移到 `renderer.endFrame()` 之后；native heap 采样异常被单独捕获，不影响诊断线程。
- 由于 native `preparePropModels()` 依赖 GLB 碰撞盒/地面锚点，世界生成仍在所有模型 CPU 几何扫描之后执行。扫描成功的非树模型仅延迟创建 FilamentAsset；非树模型仍按历史 AABB 中心/底部定位，不使用植被地面锚点。
- 新增 `nativeRebuildWorldPhysics()` / `filamentRebuildWorldPhysics()`：活跃模型完成 Filament 边界注册后，在渲染线程重建 Jolt 静态世界碰撞体，确保使用最终模型边界；不会跨线程销毁或重建 Filament 对象。
- 相关后续提交：`be706c8`（Quiver路径作用域/首帧采样）、`350968c`（native heap 采样容错）、`d0109fc`（非树模型锚点兼容）、`7235c1e`（Java JNI 包装）、`2bf6314`（C++ JNI）、`d6b7925`（最终边界后重建 Jolt）。
- Android CI #1407（提交 `900f696`）失败于已知的 Quiver 路径变量作用域编译错误；该错误随后由 `be706c8` 修复。CI #1410（提交 `d0109fc`）在后续源码提交期间被取消，不能作为最终版本验证。
- 最终完整源码版本需要重新触发 Android CI；在最终 HEAD 的 CI 成功前，不宣称 Android 编译通过。真机内存峰值、加载时长与启动稳定性仍待设备验证。


### 30.7 Jolt CharacterVirtual 生命周期补充（2026-12-26）
- `physics_world.cpp::clearStaticLocked()` 原先只把 `gPhysics.character` 置空，没有释放应用持有的 `CharacterVirtual`。由于 `rebuildJoltWorld()` 会多次重建角色，这会泄漏旧角色对象。
- 现改为在 Jolt PhysicsSystem 仍存活且持有独占物理锁时，先 delete 旧 `CharacterVirtual` 并清空指针，再清除静态刚体；后续 `physicsWorldCreateCharacter()` 创建新角色。Jolt 5.7.0 文档确认 CharacterVirtual 是应用管理对象，不由 PhysicsSystem 自动跟踪。
- 修复提交：`352bc85`（Release virtual character before rebuilding Jolt world）。
- CI #1413（代码提交 `d6b7925`）已通过 ARM64 Java/C++ 构建、APK 模型校验与签名校验；Release 发布步骤当时仍在执行。最终包含 `352bc85` 的 CI #1415 已排队，需等待它完成后才能确认最终 HEAD 构建状态。


### 30.8 最终 Android CI 与 APK 结果（2026-12-26）
- 最终源码提交：`5138e8bd25196a718142f1576e8ade24103e12d1`（包含 `physics_world.cpp` 中 CharacterVirtual 生命周期修复和本节之前的全部源码变更）。
- Android CI #1416：成功，Actions Run URL：`https://github.com/Hivber/ReactorNativeFPS/actions/runs/51912059365`。
- 已通过：仓库资产/外部 glTF 引用校验、KTX2 流程、场景与统一 Filament 初始化静态检查、树木 CPU 几何扫描检查、持久化/建筑/工具检查、meshoptimizer benchmark、lossless PNG 优化、Android Java 编译、ARM64 C++/JNI 编译、APK 打包、模型校验、APK 签名校验。
- Raw APK 已成功发布到 `android-latest` Release（无 ZIP 包装）：`ReactorNativeFPS-Android-ARM64-Debug.apk`，大小 208,089,496 bytes。
- APK：`https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk`
- SHA256 文件：`https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk.sha256`
- CI #1413（`d6b7925`）也成功，但不含最后的 CharacterVirtual 删除修复；最终确认以 #1416（`5138e8b`）为准。#1415 被更新的 #1416 取代/取消，不作为验证依据。
- 最终代码通过 Android ARM64 CI，但尚未安装到用户 Android 设备进行启动、PSS/native heap 峰值、地形渲染、动物寻路和崩溃复测。CI 通过不代表真机功能验证完成。

## 真机 Native 崩溃定位与 Jolt CharacterVirtual 修复（2026-12-26）
- 用户上传的 `reactor-crash.txt` 中，前段 ChatGPT `com.openai.chatgpt` 的 Java OOM 与游戏无关；真正的游戏崩溃发生在 12-26 16:06:19，进程 `com.terracore.reactor`，线程 `ReactorFilament`。
- tombstone：`tombstone_25`；异常 `SIGTRAP (signal 5, TRAP_BRKPT)`。
- Native backtrace 明确指向：
  `JPH::CharacterBase::~CharacterBase()` → `JPH::CharacterVirtual::~CharacterVirtual()` → `physicsWorldClearStatic()` → JNI `nativeRebuildWorldPhysics()` → `MainActivity.filamentRebuildWorldPhysics()` → `FilamentGameView.loadGameScene()`。
- 相同调用栈在随后再次启动时复现，说明是稳定可复现的物理世界清理问题，而不是某个树模型 GLB 扫描失败。崩溃前已完成 `all_prop_geometry_scanned`、`world_seed_and_save_restored`，并开始 `active_prop_models_materialized`。
- 根因：`PhysicsState::character` 类型为 `JPH::Ref<CharacterVirtual>`，但 `clearStaticLocked()` 之前直接执行 `delete gPhysics.character`，绕过 Jolt intrusive reference counting；随后又把 Ref 置空，形成非法对象生命周期/引用计数操作。应通过清空 `JPH::Ref` 释放持有引用，由 Jolt 在最后一个引用释放时销毁对象。
- 修复提交：`4e02d7556fcfbe1a50be1c65793f6a66a3f01989`（`Fix CharacterVirtual intrusive reference cleanup`）。`clearStaticLocked()` 改为直接 `gPhysics.character = nullptr;`，删除裸指针 delete。此修复尚待 CI 与真机复测；CI 通过不代表设备验证完成。
- 下一步：确认该提交对应的 ARM64 CI 通过；发布 raw APK；用户安装后复测首次启动和再次重建/重新进入流程。若仍崩溃，检查新的 tombstone。不得把该问题归因于树模型或通过跳过树模型规避。

## 首帧等待页面卡死：通知逻辑缺陷修复（2026-12-26）
- 用户在安装前述 CI 成功 APK 后反馈：游戏停留在加载页，文案为“正在等待首帧渲染”。
- 检查 app/src/main/java/com/terracore/reactor/FilamentGameView.java 的 renderFrame()，确认首帧回调存在确定性逻辑错误：
  1. renderer.endFrame() 后第一段 if (!firstFramePublished) 先将标志设为 true，并记录 first_game_frame_rendered。
  2. 函数稍后又有第二段 if (!firstFramePublished)，其中才调用 activity.publishFilamentFirstFrame()。
  3. 因为第一段已将标志置 true，第二段永远不可达，LoadingView 的 firstFrameReady 永远不会置 true；因此界面永久显示“正在等待首帧渲染”，即使渲染循环已经提交首帧。
- MainActivity.LoadingView 的完成条件确实要求 progress >= 100 && firstFrameReady && !failed；publishFilamentFirstFrame() 调用 markFirstFrameReady()。所以该缺陷足以解释用户观察到的卡屏，不应通过跳过首帧门控强行进入游戏。
- 已修复 FilamentGameView.java：将 publishFilamentFirstFrame() 和 First Filament frame presented 日志移动到首次 renderer.endFrame() 后、设置 firstFramePublished = true 的同一个条件块；删除后面的不可达重复条件。首帧日志和 LoadingView 信号现在由同一处触发。
- 源码修复提交：70a64772e722ebf88b8648c693ac0a53b022b5ab（Fix first-frame loading completion notification）。
- 本次修复仅消除首帧完成信号被吞掉的问题；尚未证明设备实际完成首帧 GPU 呈现，也未证明无其他渲染线程/资源加载问题。必须等待此提交对应 Android ARM64 CI 成功并发布新 APK，再由用户真机复测。
- 后续检查：确认启动日志同时出现 first_game_frame_rendered 与 First Filament frame presented，加载界面消失并进入 GAMEPLAY；若仍卡住，收集 ReactorFilament、ReactorStartupMemory 和 tombstone/logcat，进一步定位是否 beginFrame 被拒绝、渲染回调未调度或帧提交异常。
- 更正历史记录：第 30.7 节曾建议直接 delete JPH::CharacterVirtual，但随后已确认该成员实际由 JPH::Ref<CharacterVirtual> 持有。直接 delete 是错误做法；正确修复是通过 gPhysics.character = nullptr 释放 intrusive reference。以提交 4e02d7556fcfbe1a50be1c65793f6a66a3f01989 的源码为准，勿恢复裸指针 delete。

## 全面源码复审（2026-12-26，CI #1422 后）
- 审计分支 HEAD：`2104856e39931a5ec4e2bd2adee8ddf408787745`；首帧代码修复提交 `70a64772e722ebf88b8648c693ac0a53b022b5ab`。
- CI #1422（run ID `51924368177`）已 completed/success；ARM64 Debug APK、资产/模型检查、签名校验和 raw Release 上传全部成功。`android-latest` Release 指向 `70a64772`，APK 大小 208,089,547 bytes，Release API SHA-256 `efd3e40fd5fe88887a2a1c6979796a10b742c0428ff299c95da8e04a66028903`。
- 新增详细审计报告：`docs/SOURCE_AUDIT_2026-12-26.md`，提交 `eae598bfa57b02d040b0c466b13ba935054a9358`。
- 复核范围：MainActivity/LoadingView、FilamentGameView 初始化/资源队列/首帧/Surface/销毁、reactor_native.cpp 世界生成和存档、physics_world.cpp 锁与 CharacterVirtual 所有权、animal_navigation.cpp Recast/Detour、JNI 声明与导出符号、Gradle/Manifest/CI。
- 通过项：首帧通知已与 firstFramePublished 同一条件块触发；首帧门控未被绕过；Filament 对象在渲染线程串行管理；ResourceLoader cancel 顺序仍先于资产销毁；Jolt CharacterVirtual 通过 JPH::Ref 释放；审阅范围内 Java native 声明均找到对应 JNI 实现；存档解析有 magic/version/长度/计数/有限值/范围校验。
- 风险项：P1 首帧等待没有 watchdog，连续 beginFrame 失败可能无限等待；P1 Jolt/导航/存档/首帧状态机缺少独立自动化测试；P2 `docs/ARCHITECTURE.md` 和 `docs/CORE_GAMEPLAY_STATUS.md` 等旧文档状态滞后；P2 Recast NavMesh 目前只含地形，不含树木/建筑/资源障碍物；P2 主场景启动仍在渲染 HandlerThread 同步执行 CPU 几何扫描、世界恢复和地形 GLB 构建，需用 PSS/阶段日志实测后再拆分。
- 本次未修改游戏运行时代码；未执行真机/Profiler/Instrumentation/ASan。CI 通过只证明构建和已有检查通过，不代表首帧问题已在设备端验证解决。
- 下一步：用户安装 #1422 APK 验证加载页；若仍等待首帧，提供 ReactorFilament 日志和 startup_memory.csv。后续按优先级增加首帧 watchdog、native 单测并统一旧文档。

## 2026-12-26 follow-up: startup watchdog and audit corrections

- Added a 120-second first-frame startup watchdog in `MainActivity.LoadingView`, commit `f34face0fe80c1eae8c2b6fafcfd01b1ec085f0a`.
- The watchdog is a 120-second no-progress watchdog; actual progress refreshes it, Activity pause cancels it, and resume re-arms it. It reports a diagnostic failure without faking first-frame readiness, forcing 100%, hiding the loading screen or entering GAMEPLAY. Failure is latched. Device validation is still required.
- Corrected stale renderer/navigation facts in `docs/ARCHITECTURE.md`, `docs/OPEN_SOURCE_COMPONENT_AUDIT.md`, `docs/THIRD_PARTY_COMPONENTS.md`, and `docs/CORE_GAMEPLAY_STATUS.md`: Filament 1.75.0 is the active main-scene renderer; Jolt 5.7.0 is active physics; Recast/Detour 1.6.0 is active terrain-only animal pathfinding.
- NavMesh still does not include trees, resource nodes, buildings or dynamic obstacles.
- Added pure-Java `StartupGate` and five JUnit tests; `:app:testDebugUnitTest` is now part of Android CI. This covers first-frame/progress ordering and failure latching, but not Android Surface/GPU behavior. Native test coverage remains missing for Jolt lifecycle, Recast route edge cases and save parser corruption inputs.
- CPU-heavy scene initialization remains on the Filament render HandlerThread. Profile with existing startup stage/PSS diagnostics before moving pure CPU work; Filament object ownership stays on render thread.
- Initial watchdog commit triggered Android push workflow run #1426, run ID `51925721475`; at handoff it was pending. Re-check workflow before claiming build success. No new APK or real-device validation is claimed.



- Startup gate test harness added: `app/src/main/java/com/terracore/reactor/StartupGate.java`, `app/src/test/java/com/terracore/reactor/StartupGateTest.java` (5 tests), JUnit 4.13.2, and CI step `:app:testDebugUnitTest`.
- LoadingView now uses StartupGate as the completion source of truth. Progress updates refresh the 120-second inactivity watchdog; after timeout, later status updates cannot overwrite the failure or bypass the gate.
- CI run #1439 (run ID `51925972499`) was pending when first checked after adding the test step. Further commits followed; query the latest push run for final build/test status. Do not treat pending or older runs as proof of the final HEAD.
- Native test coverage remains open for Jolt, Recast/Detour and save parsing; world obstacle avoidance and render-thread CPU load profiling are also not yet fixed.


## 本地资源目录清理与树木资产核验（2026-12-26）

本次仅处理用户 Android/Termux 本地目录 `~/ReactorNativeFPS-Assets/Download/`，没有修改游戏源码、仓库模型资产或运行时配置。

### 清理核验
- 用户运行 `final_check.sh` 后，待删除文件扫描无任何输出；脚本检查的 13 个文件均未在 Download 目录中发现残留：霰弹枪模型、阔叶树模型、森林树木组合、松树模型、FPS 手臂模型、4 个建筑模型、橡树 GLB/ZIP、雪地 ZIP、TreePhysics.mcaddon。
- 该结论仅覆盖脚本扫描的本地 Download 目录，不代表其他目录或 GitHub 仓库中的同名文件已删除。

### 椰子树与箭袋树资源核验
- 六个文件均存在且非空：
  - `models/vegetation/coconut_palm/coconut_palm.glb`（11,839,872 bytes）
  - `models/vegetation/quiver_tree/quiver_tree_02_1k.gltf`（2,782 bytes）
  - `models/vegetation/quiver_tree/quiver_tree_02.bin`（2,060,604 bytes）
  - `models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg`（759,729 bytes）
  - `models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg`（736,321 bytes）
  - `models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg`（988,408 bytes）
- 椰子树 GLB 头部检查通过：magic=`glTF`、version=2、声明长度与实际长度均为 11,839,872 bytes。
- 箭袋树 GLTF JSON 可解析；1 mesh、1 material、3 textures；外部 BIN 和三张纹理全部存在。
- 六个本地文件逐个从目标分支 raw GitHub 重新获取并比对 SHA-256，全部显示 `[一致]`。因此本地副本与 `stable/reactor-nativefps-baseline` 对应资产字节完全一致。

### 验证边界与下一步
- 本次只证明本地文件完整性、GLB 头部、GLTF 外部依赖和远程字节一致性；不等于 Filament 实际导入成功、树木正确实例化、材质/朝向/比例正确或 Android 真机渲染性能通过。
- 尚未进行本地目录以外的全盘扫描，也未进行 Android CI、APK 构建或真机游戏内验证。
- 后续若接入/验证树木，应检查模型解析、纹理色彩空间与通道、法线、尺度/朝向、碰撞/地面锚点、实例数量与帧时间，并按真实测试结果更新状态。


## 13. 本机 HTTP 资源加载架构（2026-12-26）

### 用户决策
- 测试阶段 APK 与 Termux 资源服务器运行在同一台 Android V2452A。
- APK 大型运行时资源默认经 `http://127.0.0.1:8080` 从 Termux 拉取；MeFrp 不参与 APK 资源加载，只用于外部调试/远程访问。
- 本机服务不可用或资源校验失败时，启动必须明确失败；不得静默回退公网或伪造加载成功。

### 本次代码变更
- 新增 `LocalAssetSource.java`：从 loopback HTTP 下载模型与地形贴图；使用动态 manifest 校验文件大小和 SHA-256；缓存到 app 私有目录 `files/local-resource-cache`；使用 .part、fsync 和 rename，避免将不完整下载当作有效缓存。
- 限制安全相对路径、64 MiB 单文件上限、连接/读取超时、最多两次下载尝试，并禁止主线程执行网络访问。
- `FilamentGameView.readAsset()` 和地形贴图解码改用统一资源源。
- Gradle APK 排除 `models/**` 和 `environment/terrain/**`，避免大型资源继续重复打包；Filament 编译材质和 IBL 仍留在 APK。
- 新增 `tools/prepare_local_assets.py`，从 Termux 项目 checkout 准备模型、植被依赖和地形贴图，覆盖资源文件但保留 test.txt 等其他文件。
- 新增 `tools/local_asset_server.py`，只监听 127.0.0.1，动态生成带 size/SHA-256 的 manifest。
- 新增 `LocalAssetSourceTest`，覆盖路径穿越和资源分类。

### Termux 操作
1. 停止旧的 `python -m http.server` 会话。
2. 在项目 checkout 执行 `git pull origin stable/reactor-nativefps-baseline`。
3. 执行 `python tools/prepare_local_assets.py --destination ~/ReactorNativeFPS-Assets`。
4. 执行 `python tools/local_asset_server.py --root ~/ReactorNativeFPS-Assets --port 8080` 并保持运行。
5. 启动新构建 APK；首次启动下载，后续使用已校验缓存。

### 验证边界
- 本次提交后仍需 Android CI 构建验证；未通过 CI 前不得称 APK 已可安装。
- 真机待测：manifest、首次下载、SHA 校验、二次启动缓存、服务器关闭时明确失败、APK 体积变化。


### CI packaging contract adjustment
- Android workflow now verifies runtime models and `environment/terrain/**` are absent from the APK instead of requiring them to be embedded.
- Repository source asset/license/glTF checks remain active; Filament IBL/material outputs and other non-externalized resources remain packaged.
- CI runs Python syntax compilation for both Termux resource tools and checks the active Filament loader is wired to LocalAssetSource.


### Android loopback HTTP policy
- Android targetSdk is 28; cleartext HTTP is otherwise blocked by default on Android 9+.
- The application manifest now explicitly permits cleartext traffic for this development build because the only runtime resource endpoint is the same-device loopback server at 127.0.0.1:8080.
- The Termux server itself binds only to 127.0.0.1; do not change it to 0.0.0.0 or expose port 8080 through MeFrp.
- Before any public APK distribution, revisit this development-only cleartext policy and move to an authenticated HTTPS/CDN resource endpoint or a release-specific network security configuration.

## 16. 本机 127.0.0.1 游戏资源加载规则与实现审计（2026-12-26）

### 16.1 用户明确且必须遵守的资源交付规则

用户确认：测试 APK 与 Termux 资源服务器运行在同一台 Android 手机上。APK 只负责程序运行，不携带大型游戏模型和地形资源；游戏运行时按需通过本机回环地址 `http://127.0.0.1:8080/` 请求所需资源。

- **资源请求只允许走本机 `127.0.0.1`**。禁止将游戏资源请求改为公网 IP、MeFrp、公网隧道或外部 CDN。
- APK 不打包大型 GLB/glTF 模型、模型依赖贴图和地形 PBR 贴图；资源由同机 Termux 服务提供。
- 按运行时实际需要的路径加载，不应把整个资源目录复制进 APK，也不应启动时无条件下载整个资源包。
- APK 文件的发布/下载规则是另一件事：发布时仍优先提供 GitHub Release 的原始 APK，不提供 ZIP 内 APK。不得把 APK 发布规则与游戏资源加载规则混淆。
- 这是用户明确批准的长期架构约束，所有资源加载代码、资源准备脚本、资源服务器、manifest、Gradle 打包规则和 CI 验证都必须遵守。

### 16.2 当前代码中已核实的实现

目标分支 `stable/reactor-nativefps-baseline` 当前读取到的文件：

- `app/src/main/java/com/terracore/reactor/LocalAssetSource.java`，blob `44ab3fe7704d52a1e98b66c31f192c7d70af9775`
- `app/src/main/java/com/terracore/reactor/FilamentGameView.java`，blob `6f86853e5ee8c938da05809aa7386baa53a36489`
- `tools/local_asset_server.py`，blob `929d4139abefe8b93695e1b85c474b11a21c68ec`
- `tools/prepare_local_assets.py`，blob `611173b48fd1fb6e9f3a164646869b58fe647664`
- `app/build.gradle`，blob `a1800eb068c1cf9fc830bf9d8b1b57803e4dd5e2`
- `app/src/main/AndroidManifest.xml`，blob `a846d37b73f6aa28277a27a77cf43d6ec9eac95d`

已核实：
- `LocalAssetSource` 固定使用 `http://127.0.0.1:8080`，只把 `models/` 和 `environment/terrain/` 识别为外部资源路径；其他资源仍从 APK assets 读取。
- 外部资源读取要求在非 UI 线程执行；连接超时 1500ms、读取超时 15000ms；manifest 最大 8MiB；FilamentGameView 单资源读取上限为 64MiB。
- manifest 含资源大小和 SHA-256；客户端校验文件长度和 SHA-256，写入应用私有缓存目录 `files/local-resource-cache/`，通过 `.part` 临时文件下载并在校验后改名；单个资源最多重试两次。
- FilamentGameView 的模型、Quiver Tree glTF/bin/贴图和 rocky terrain PBR 贴图都经 `readAsset()` → `LocalAssetSource.read()` 路径读取。当前代码明确请求的地形贴图为 rocky_terrain_02 的 diff、nor_gl、arm 三张 2K PNG。
- `local_asset_server.py` 动态生成 manifest，遍历资源根目录中的 `models/` 和 `environment/terrain/`，为文件计算 SHA-256；HTTP 服务绑定 `127.0.0.1`，默认端口 8080。
- Android manifest 声明 INTERNET 权限，并允许 cleartext HTTP；这是当前开发期 localhost 方案的一部分，发布安全策略仍需单独审查。

### 16.3 已发现的缺口与风险（尚未修复）

1. `prepare_local_assets.py` 不是手机 Download 目录导入器。它只从仓库的 `app/src/main/assets/`、`assets/model-pack/`、`assets/model-candidates/` 复制资源；不会扫描或读取用户的 `Download/`。
2. 该脚本使用 `shutil.copytree(..., dirs_exist_ok=True)` 和 `shutil.copy2()` 直接覆盖同名目标文件；没有 SHA-256 冲突保护，也没有 dry-run / `--apply` 安全门。它不会清理目标目录中已有的旧文件。**在完成安全重构前，不要让用户执行该脚本来覆盖现有资源目录。**
3. 脚本中的 `REQUIRED` 清单不是运行时资源调用的完整权威清单；例如 FilamentGameView 还明确请求 `models/ak47.glb`、`models/stone_pickaxe.glb`、`models/stone_axe.glb`，但它们没有出现在该 `REQUIRED` 列表中。需要从实际 Java/C++ 加载路径生成或验证完整资源闭包。
4. 当前 server manifest 只枚举 `models/` 和 `environment/terrain/`，但会将这些目录下所有符合条件的文件纳入，不是按游戏实际运行时依赖白名单生成。
5. 客户端 manifest 存放在静态字段中，进程内没有刷新机制；资源服务器内容变更后，当前进程可能继续使用旧 manifest。
6. 每个资源使用固定同名 `.part` 文件，尚未看到按资源路径加锁/合并并发请求的机制；同一资源并发加载可能产生临时文件竞争。缓存命中会重新计算 SHA-256，成本也需在 Android 上评估。
7. server 使用 `SimpleHTTPRequestHandler` 提供文件，manifest 对 symlink 做了 root containment 检查，但普通文件 GET 的 symlink 访问边界仍需单独审计。后续应确保 HTTP 请求只能读取资源根目录内且属于允许目录的文件。
8. `LocalAssetSource.read()` 将整个资源读入 byte[]；64MiB 单文件上限仍可能带来较高瞬时内存峰值。应检查 Filament 异步加载流程、资源释放和并发加载队列。
9. APK Gradle 排除规则虽然写有 `assets.exclude 'models/**'` 和 `assets.exclude 'environment/terrain/**'`，但 CI 实际构建的 APK 仍包含 `assets/models/m1911.glb`。必须查明该文件来自哪个 asset source / Gradle task，再修正打包排除，不能仅凭 Gradle 配置文本认定外置成功。 仓库中还确认存在源文件 `app/src/main/assets/models/m1911.glb`（blob SHA `6d8a72a2a9a70984b28eee5ba86c6395c2da5eea`）；它是当前最直接的来源候选，但在追踪 Gradle asset merge 输入前，不应断言它就是 APK 内文件的唯一来源。
10. 用户 Termux 资源根目录盘点表明大多数下载资源仍位于 `ReactorNativeFPS-Assets/Download/` 暂存结构；资源准备脚本没有将其映射到运行时路径。下一步必须逐项核对来源、SHA-256、glTF 外部依赖闭包和运行时目标路径；禁止重复下载、覆盖或删除 Download 原件。

### 16.4 最新可确认 CI 结果

- Android workflow Run #1448，run ID `51953539363`，对应检查上下文中的提交 `3faa09477c69a8debfe266e5a0ecaecfbe73fac5`。
- ARM64 APK 编译步骤成功（`BUILD SUCCESSFUL`）。
- 随后的 `Verify APK and packaged approved models` 步骤失败。日志明确指出：`Runtime model must be externalized, not packaged: m1911.glb`。
- 失败发生在模型列表首项检查，故后续其他模型、地形贴图、树木、HDRI 等 APK 内容检查没有全部执行，不能推断它们均已通过。
- APK 签名验证/准备直链和 GitHub Release 发布步骤均被跳过；本次没有新发布的 APK，不能提供该 run 的 APK 下载链接或宣称 CI 通过。
- Actions 日志：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51953539363

### 16.5 下一步执行顺序

A. 查清 `m1911.glb` 为什么绕过 Gradle exclude 进入 APK；修复后增加通用打包断言，确保所有大型模型和地形资源均不在 APK 中，同时保留真正必需的 Filament materials/IBL、VFX 和许可文件。
B. 从 FilamentGameView、MainActivity 及 native loader 中枚举所有运行时资源路径，建立唯一的 runtime manifest/allowlist；逐个核对文件、大小、SHA-256 和 glTF buffer/image URI 依赖。
C. 安全重构资源准备工具：默认 dry-run，只有显式 `--apply` 才写入；以 Download 为候选来源时采用明确映射；同名同 hash 跳过、hash 不同报告冲突并停止；绝不删除或覆盖 Download 原件。
D. 修复服务端请求路径约束、manifest 版本/刷新策略、并发下载临时文件竞争、缓存原子写入和失败诊断。
E. 检查加载线程与 Filament ResourceLoader 生命周期，避免 UI/render thread 阻塞、重复加载和 64MiB byte[] 带来的内存峰值。
F. CI 验证 APK 确实不含所有外置资源，并验证资源 manifest 与 runtime allowlist 一致。
G. 同一台 Android 手机上启动 Termux loopback server，再安装 APK 真机验证：缺服务、缺资源、hash 不符、服务重启、缓存命中、并发加载、冷启动和连续游戏场景。
H. 所有验证必须分开报告：代码检查、CI、APK 发布、真机安装/加载测试；不得把 CI 编译成功说成资源系统真机可用。

本次只完成规则记忆与代码/CI 审计并更新交接文档；尚未修改资源加载源码、Gradle、服务器或资源准备脚本，尚未执行 Termux 资源复制，尚未通过 CI 或真机验证。


## 17. APK 资源白名单与本机资源服务器规则（2026-12-26）

### 用户明确的资源加载规则

- 测试 APK 与 Termux 资源服务器运行在同一台 Android 手机上。
- APK 不打包大型运行时模型、glTF 外部 buffer/贴图或地形贴图；游戏按需通过 `http://127.0.0.1:8080/` 从本机 loopback 资源服务器请求。
- 禁止使用公网 IP、MeFrp 或公网隧道传输这些资源。
- APK 文件下载/发布规则与游戏运行时资源加载规则是两件事，不得混淆。

### M1911 APK 打包问题审计

- 失败基准：Actions run #1448，run ID `51953539363`，commit `3faa09477c69a8debfe266e5a0ecaecfbe73fac5`。ARM64 APK 编译成功，但步骤“Verify APK and packaged approved models”失败，明确报告 `Runtime model must be externalized, not packaged: m1911.glb`；后续签名和 Release 发布步骤跳过。
- 已确认 M1911 文件仍在仓库 `app/src/main/assets/models/m1911.glb`，Git blob `6d8a72a2a9a70984b28eee5ba86c6395c2da5eea`，大小 18,585,580 bytes。它应保留为外部资源源文件，不应进入 APK。
- `LocalAssetSource` 将 `models/**` 作为外部资源路径，并且 `prepare_local_assets.py` 会从 `app/src/main/assets/` 复制资源到本地服务器目录；服务器 manifest 只列出 `models/**` 和 `environment/terrain/**`。因此保留仓库源文件并通过本机服务器提供，不需要删除模型。
- 原 Gradle 配置将生成的 `build/generated/modelPackAssets` 再加入 APK assets source，并用 `assets.exclude 'models/**'` / `assets.exclude 'environment/terrain/**'` 排除；实际 APK 验证证明该配置没有阻止 M1911 进入最终 APK。

### 本次源码修改

- 修改 `app/build.gradle`：移除仅用于 APK 打包的 `prepareModelPackAssets` Copy task、生成模型目录作为 APK assets source 的配置，以及相关 preBuild 依赖。
- 改为明确 APK 内置资源白名单：`audio/**`、`filament/**`、`hdri/**`、`licenses/**`、`textures/**`、`vfx/**`。模型目录和地形目录不在 APK assets source 白名单内；Filament 生成的 `filament/**` 仍保留。
- 本次只修改 Gradle 打包配置；没有删除或改动 M1911、其他模型、地形贴图或 Termux Download 文件。

### 提交与验证状态

- 分支：`stable/reactor-nativefps-baseline`。
- 最终 Gradle 配置提交：`5ff7e89997e80921492d22716860c6a99476e0eb`（`fix: close Android asset source configuration`）。
- 已从 GitHub 重新读取 `app/build.gradle`，确认当前分支文件包含上述资源白名单配置。
- 对应 Actions run #1452，run ID `51955628843`，commit 与上述提交一致；本次记录时状态为 queued/pending，尚无 job 结果。不得宣称 APK 已构建成功、M1911 已从 APK 移除或 Release 已发布，必须等待该 run 的 APK 内容验证。
- 另一个中间配置提交 `f0bc7fb75f8851760da559ff21cb1f29540a8bbd` 已被后续提交修正；不要把该中间提交当作最终配置。

### 后续必须完成

1. 检查 run #1452 完整结果，特别是 APK 验证步骤；若失败，读取具体日志继续修复。
2. 只有 APK 验证通过后，才确认模型已外置，并检查 APK 内仍保留 HDRI、Filament IBL/材质、building textures、licenses 和 VFX。
3. 检查资源准备脚本对本地资源目录的准确映射、GLTF .bin/贴图依赖闭包、资源清单完整性；不覆盖、不删除用户 Download 原件。
4. 按项目 APK 交付规则，仅在成功 CI 和 Release 原始 APK 资产存在并核对 SHA-256 后提供下载；绝不使用 ZIP Artifact 代替原始 APK。
5. 真机尚未验证 APK 对 `127.0.0.1:8080` 的资源请求、缓存与加载性能。


## 18. APK 极简启动与资源引导策略（2026-12-26，用户最新明确要求）

### 用户最终规则（优先于此前 APK 白名单）

APK 只保留“能启动、能显示下载进度、能校验资源”的最小可运行集。除启动/资源引导链路明确必需的内容外，其余全部移除 APK，尤其不得因为现有白名单而继续打包游戏内容。

- APK 的职责：启动应用、呈现基础启动/下载界面、连接同机 loopback 资源服务器、显示真实资源下载进度、验证资源大小和 SHA-256，并在资源准备好后启动游戏。
- 外部资源来源固定为同一台 Android 手机上的 Termux 服务器：http://127.0.0.1:8080/；禁止公网 IP、MeFrp 或公网隧道。
- 模型、glTF 外部 buffer/贴图、地形贴图、HDRI、Filament IBL/material、建筑贴图、音频、VFX 等游戏内容原则上全部外置；只有启动引导链路经过源码依赖审计证明必须内置的资源可以例外。
- 不得把“目前在 assets 目录”“Filament 插件生成”“过去曾列入 Gradle 白名单”当作必须打包的理由。
- 保留运行游戏所必需的程序代码/原生库与 Android 平台组件，不等于允许把游戏内容资源打进 APK。需明确区分可执行代码/运行库与可外置内容资源。
- APK 最小化不等于删除仓库中的原始资产；源文件继续保留在仓库/资源准备源目录，并由资源服务器按需提供。不得删除或覆盖用户 Termux Download 原件。
- APK 文件发布/下载规则与运行时资源加载规则分开：发布仍只使用成功 CI 发布的原始 APK，不用 ZIP Artifact。

### 本次核对到的现状

- 当前 app/build.gradle 的 Gradle 白名单仍包含 audio/**、filament/**、hdri/**、licenses/**、textures/**、vfx/**。这明显宽于用户最新定义的“最小启动/进度/校验集”，不能作为最终方案。
- 当前 LocalAssetSource 仅把 models/** 和 environment/terrain/** 视为外部资源；其他路径仍从 APK AssetManager 读取。因此不能仅删除 Gradle 资源就结束工作，必须先迁移所有游戏资源读取路径到 loopback server，并确保启动阶段不会提前初始化/读取游戏资源。
- 当前 prepare_local_assets.py 会整体复制 app/src/main/assets/ 到资源服务器根目录，再复制 model-pack/candidate 资源；这会把启动代码不需要的资产和许可文件一并带过去，也不会把用户 Download 目录作为优先来源。后续必须重构为明确的资源清单/映射与依赖闭包，默认 dry-run，显式 apply 才写入。
- 当前 local_asset_server.py 的 manifest 只收录 models/** 和 environment/terrain/**，需要扩展为统一、明确的外部运行时资源 manifest（包含 HDRI、Filament IBL/material、建筑贴图、音频、VFX 等实际被游戏读取的资源），并且不得把不再使用的资源纳入。
- 当前 MainActivity.onCreate() 会先显示大厅；点击开始后创建 GameRenderer、FilamentGameView 和完整 HUD/设置/性能监控层，随后 LoadingView 由 Filament 侧加载过程驱动。这不是独立的最小资源引导阶段。需审计并重构为启动/资源检查/下载/校验成功后才初始化完整游戏运行时，且保持单 Activity/单窗口。
- 当前 CMake 目标包含 Jolt、meshoptimizer、Recast、Detour 和完整 native gameplay；这些是程序代码/运行库，不是可直接按“资源文件”删除的资产。若目标确实要求 APK 仅为独立 downloader，则必须另行设计下载后的可执行模块加载方案；不得擅自把原生游戏代码当作普通资源删除。

### 本次状态

- 已将此规则写入长期记忆。
- 本轮完成了当前 Gradle、MainActivity、LocalAssetSource、资源准备脚本、资源服务器和 Android workflow 的初步审计。
- 本轮尚未改动源码/Gradle/资源服务器；没有删除任何资源；没有运行新 CI；尚未真机验证。
- 下一步先列出所有运行时 AssetManager/Filament/native 资源路径及其依赖，划分“启动最小内置集”与“游戏外部资源集”，然后一次性同步修改 LocalAssetSource、启动状态机、资源准备工具、server manifest、Gradle APK assets source 和 CI 检查。
- 最终 CI 必须解压 APK 并逐文件断言：除经证明必要的最小引导资源外，APK 不含任何模型、地形、HDRI、IBL、material、建筑贴图、音频、VFX 等游戏内容；同时验证外部 manifest 对应的资源文件与 glTF URI 依赖全部齐全。

## 19. 极简启动 APK、外置资源与 R8 保护实施记录（2026-12-26）

### 用户要求
- APK 只保留启动、资源服务器连接、下载进度显示、资源大小/SHA-256 校验所需的最小程序集；所有游戏内容资源外置到同一台手机的 Termux loopback 服务器 `http://127.0.0.1:8080/`。
- 最终 APK 增加代码混淆/压缩与篡改分析成本。必须明确：APK 加密不能可靠阻止反编译；DEX/native 代码运行时可被分析，运行时解密资源也可被提取。R8 混淆、去调试信息、签名和资源完整性校验只能提高成本，不能承诺绝对防破解。

### 本次已提交的代码修改
目标分支：`stable/reactor-nativefps-baseline`。

1. `app/build.gradle`
   - APK assets source 改为 `assets.setSrcDirs([])`，不再把模型、环境、Filament 材质/IBL、HDRI、贴图、音频、VFX 或许可证文件打包进 APK。
   - Filament 插件仍把生成资源输出到仓库 assets 资源目录，供外部资源准备流程收集；该目录不再作为 APK assets source。
   - debug/release 均启用 R8 `minifyEnabled true` 与 `shrinkResources true`，应用 debug variant 显式 `debuggable false`；NDK 设置 `debugSymbolLevel 'none'`。
   - 保留 arm64-v8a 和 Filament 运行库依赖。程序代码/native runtime 不因内容资源外置而删除。
2. 新增 `app/proguard-rules.pro`
   - 保留 Android Activity/Application 入口、JNI native 方法符号及 Filament JNI 绑定所需类型/元数据；其余应用代码交由 R8 优化和混淆。
3. `LocalAssetSource.java`
   - 外置命名空间扩展为 `models/`、`environment/`、`filament/`、`hdri/`、`textures/`、`audio/`、`vfx/`。
   - 资源路径必须属于上述外置命名空间；不再回退到 APK AssetManager 读取任意内容。
   - 保留 loopback HTTP、manifest、文件大小限制、SHA-256 校验、缓存和失败重试；新增资源服务器 manifest 预检入口。
   - 新增每个文件的实时下载字节回调。
4. `MainActivity.java`
   - 开始游戏后先显示 LoadingView，再在后台线程检查本机资源服务器 manifest；预检失败时显示错误并返回大厅，不创建 Filament runtime。
   - 预检成功后才创建 GameRenderer/FilamentGameView，仍保持单 Activity。
   - HUD VFX 和音频加载改为后台线程通过 LocalAssetSource 获取，不在 UI 线程访问网络；加载 UI 能显示当前资源文件真实已下载/总字节。
   - 已停止调用旧的公网 SFX 下载路径；旧私有辅助方法仍需后续清理审计。
5. `tools/local_asset_server.py`
   - 仍只绑定 `127.0.0.1`，新增对 models/environment/filament/hdri/textures/audio/vfx 命名空间的 manifest 和 GET 服务；路径限制在资源根目录内。
6. `tools/prepare_local_assets.py`
   - 默认改为 dry-run；只有显式 `--apply` 才写入。
   - 同 SHA 文件跳过；目标同名但 SHA 不同则报冲突并停止，不覆盖现有文件。
   - 不删除文件；不修改用户 Download 原件。
   - 当前仍主要从仓库 assets/model-pack/model-candidates 收集资源；尚未完成用户 Termux Download 的逐项优先映射。
7. `.github/workflows/android.yml`
   - APK 验证改为检查无任何 `assets/` 内容、保留必要 ARM64 Filament native libraries，并要求 R8 mapping 文件存在。
   - 原有 workflow 仍构建 debug variant；debug variant 已关闭 debuggable，但仍使用 Android Gradle 默认 debug signing identity，不等同于正式 release keystore 签名。

### 提交链（均在目标分支通过 GitHub Contents API 产生）
- `65e270947e12f056c9458769285d082064eb97c9` — minimal assets source + R8 build configuration。
- `ed8ac3382b824ed7fd37439d16fe6a2ab696efcb` — add ProGuard/R8 rules。
- `872ec0b6171f09f9f65e96a2402fbe7ffe7cf3c3` — LocalAssetSource external namespace expansion。
- `0a9d361ca4c292d5af837ed64ebe7cb608b1d732` — loopback server namespace expansion。
- `4fd89f17d541d0a2305ae5127270620bf14bb97c` — asynchronous loopback HUD VFX/audio loads; remove active calls to public SFX URLs。
- `822c60dce5630c00db542b6ae97c75556301290a` — non-destructive dry-run asset preparation。
- `a585909ea4e46de889cd65b55b83a73287abe779` — expose manifest preflight。
- `bb129c84336e5a405f72c9bbbcc180f8a9c04eeb` — gate Filament runtime creation on successful local manifest preflight。
- `283125daf235bdbfd309140779a07e14a5994e91` — CI APK contents/R8 verification update。
- `52495cff7604af78b34a8d318b979a5de0e6752b` — per-file actual download byte progress callback/UI。
- `41a57b4b802717c92a7ebedbcfe3fbf5402103a8` — disable debug attach and strip native debug symbols.

### CI 状态（本次检查时）
- #1460 / run ID `51956504857`，对应 dry-run 脚本提交，已 cancelled。
- #1461 / run ID `51956547590`，对应 APK 验证步骤更新提交，已 cancelled。
- #1465 / run ID `51956661228`，对应下载进度提交，查询时 pending，之后复查显示 cancelled。
- 最新提交 `41a57b4b802717c92a7ebedbcfe3fbf5402103a8` 暂未查询到对应 workflow run。
- 因此目前没有成功 CI、没有新 APK、没有 APK 下载链接或 SHA256，也没有真机测试结论。不能把上述代码提交等同于 APK 验证通过。

### 重要未完成项 / 风险
1. 必须尽快取得一次完整 CI 结果。重点核实 Gradle Filament plugin 是否仍把生成目录自动注入 APK assets source；CI 的 `assets/` 黑名单是最终证据。
2. 本轮只实现 manifest 预检和单文件下载字节进度，未实现全量资源总进度/断点续传；资源仍按游戏初始化调用按需下载。
3. `MainActivity` 中旧 LegacyGameView/旧 GameRenderer.loadModels 路径仍有 AssetManager 读取代码；虽当前启动路径不创建 LegacyGameView，但需检查 R8 是否移除及是否存在其他调用。
4. 当前 server manifest 收集指定目录下所有文件，尚未以运行时调用清单裁剪未使用资源；需核对 glTF 外部 buffer/image 依赖闭包和所有 Filament 材质/IBL路径。
5. `prepare_local_assets.py` 仍未优先使用 `~/ReactorNativeFPS-Assets/Download/` 中用户已下载的资源；后续需基于已有 SHA 和明确映射扩展，不能猜映射。
6. 资源 manifest 目前由 HTTP loopback 提供，SHA-256 只能校验文件与当前 manifest 一致；若攻击者能控制本机服务器/manifest，仍可替换两者。未来可引入离线签名 manifest（私钥仅在资源发布端，APK 内置公钥），但不能把嵌入 APK 的对称加密密钥当作不可提取秘密。
7. APK 本身不是加密容器。R8 只混淆/压缩 DEX；native 代码仍可被反汇编。当前 debug variant 使用默认 debug signing identity，不是可长期维护的正式发布签名；正式签名需要用户安全提供/配置 release keystore 和 GitHub Actions secrets，不能把密钥提交进仓库。
8. 当前 MainActivity 的资源预检失败会显示错误并在短暂延迟后恢复大厅；需真机确认 UI/生命周期无异常。
9. 最终验收必须包括：CI 构建、解压 APK 逐项确认无 assets、R8 mapping/manifest debuggable 检查、签名验证、raw APK Release 资产与 SHA256、同机 Termux server 安装启动/下载/缓存/hash mismatch 实测。未通过前不发布完成结论。

### 下次执行顺序
A. 重新核实目标分支 HEAD 和 Actions 最新运行；修复 workflow/Gradle 构建问题，保证至少一次完整 CI。
B. 检查 APK 实际 zip 内容，确认 Filament Gradle plugin 没有绕过 `assets.setSrcDirs([])` 注入资源。
C. 清理 legacy AssetManager/公网音频下载代码；建立准确 runtime asset path inventory。
D. 完成 Download 源目录优先映射与 glTF 依赖闭包安全复制。
E. 将 manifest 生成改为确定性文件集；必要时增加签名 manifest 验证。
F. 如需长期正式分发，配置专用 release keystore（秘密只保存在 GitHub Secrets），构建 non-debuggable release APK。
G. 完成同手机 Termux 服务器真机验收后，才发布/交付 raw APK。


### 19.1 后续修正与最终核对（2026-12-26）
- 在回读 GitHub 源码时发现两处通过 API 写入的转义换行被保存为字面量 `\\n`，可能导致 Java/Python 语法错误；已分别修复：
  - `LocalAssetSource.java` 修复提交：`93cd5a3e8f5e05c49fce45c5ae61f72a91b21192`。
  - `tools/prepare_local_assets.py` 修复提交：`5739c99f16e5624cc5f648b684979a97984b7d34`。
- 再次读取源码确认：资源下载进度回调和 MainActivity UI 接口存在；准备脚本默认 dry-run、显式 `--apply` 才写入；Gradle APK assets source 为空；R8 和 shrinkResources 已开启；debug variant 已设置 `debuggable false`；NDK debug symbols 设置为 none。
- 最新 CI workflow 增加客户端/服务器资源命名空间一致性、loopback 地址和准备脚本非破坏性检查，提交：`a8a56cf7cb8fd9e7a0349e34d40681dbdb55da63`。
- 对 `a8a56cf7cb8fd9e7a0349e34d40681dbdb55da63` 查询 push workflow runs 时未返回 run；对前序 #1465/#1466 检查均为 cancelled，且 jobs 列表为空。当前仍无完整 CI 构建证据。必须继续调查 Actions 为什么未启动/被取消，并确保至少一次完整成功构建。
- 当前最新代码虽已提交，但尚未证明 Filament Gradle 插件生成目录不会被其他 task 重新注入 APK；只能由实际构建后解压 APK 验证。


---

## 20. 外置资源、最小 APK、R8 与 Termux 验收推进（2026-12-26）

### 20.1 本轮核对基准

- 工作分支：`stable/reactor-nativefps-baseline`。
- 本轮开始时 HEAD：`c4eb805c653e0b19f0e65a36599fa6190fb62cb8`。
- 本轮多次通过 GitHub Actions 验证代码，最新源码提交需以本节末尾及 GitHub branch ref 为准。
- 本轮没有访问用户手机文件系统；不能把 Termux Download 实际复制、资源服务器启动或 APK 真机安装描述为已完成。

### 20.2 已完成源码修改

1. **彻底移除旧 AssetManager 游戏资源路径**
   - 删除 `MainActivity.GameRenderer.loadModels()` 中对 `context.getAssets().open()` 的旧模型、地表贴图和 HDRI 加载。
   - 删除已废弃的 `LegacyGameView`，它是上轮移除旧 renderer callback 后导致编译失败的残留调用方；该类在源码中没有其他引用。
   - 删除旧的公网 `loadRemoteSfx()` 音频下载方法。
   - `FilamentPreviewActivity` 的 M1911/油桶预览模型改为后台线程调用 `LocalAssetSource.read()`，下载/校验后再回主线程交给 Filament。
   - 已对目标分支全部 13 个 Java 文件做检索：没有残留 `getAssets()`、`AssetManager`、`openRawResource`、`loadRemoteSfx` 或 `LegacyGameView`。
   - `FilamentGameView` 运行时模型、quiver glTF buffer/image、地形贴图、Filament materials/IBL、建筑贴图、VFX 均经 `LocalAssetSource`。

2. **Download 优先资源映射**
   - 重写 `tools/prepare_local_assets.py`：默认 dry-run；`--apply` 才写入；优先从 `~/ReactorNativeFPS-Assets/Download/` 按明确路径或唯一 basename 找源；否则回退仓库已审核资源。
   - Download 中出现同名多文件时停止并报告歧义，不随意选择。
   - 已为樱花树、椰子树、箭袋树 glTF/BIN/贴图配置明确 Download 路径；七个已验证植被文件均已加入 PINNED_DOWNLOAD：樱花树、椰子树、quiver glTF、BIN 和三张 JPG，并校验 SHA-256 和大小。
   - glTF `buffers` 和 `images` URI 依赖闭包会递归解析，检查相对路径安全、源文件存在、目标路径不越界；依赖缺失或冲突时停止。
   - 目标文件已存在且 SHA 不同则停止，不覆盖；相同 SHA 跳过。脚本不删除或修改 Download 原件。
   - 默认资源根目录仍为 `~/ReactorNativeFPS-Assets`，Download 子目录保持原样。

3. **Filament 生成资源改为外置输出**
   - `app/build.gradle` 的 Filament materials 输出目录和 IBL 输出目录已从 `app/src/main/assets/filament` 移至 `app/build/generated/externalRuntimeAssets/filament/`。
   - APK `sourceSets.main.assets` 仍为空；模型、HDRI、材质、IBL、贴图、音频、VFX 不应进入 APK。
   - 资源准备脚本支持从生成目录复制 Filament 输出，并在 `--require-generated` 下强制检查：
     - `materials/bullet_hole.filamat`
     - `materials/stone_building.filamat`
     - `materials/building_preview.filamat`
     - `ibl/ibl_ibl.ktx`
     - `ibl/ibl_skybox.ktx`
   - 需要先执行 Gradle Filament 生成/Android build，再执行资源准备脚本；不能在 generated 目录缺失时把资源包称为完整。

4. **音频资源盘点修正**
   - 用户此前的 Download 扫描没有列出任何 WAV/MP3/OGG 音频文件；仓库 app assets 当前只确认有 `audio/gunshot.wav`。
   - MainActivity 不再尝试加载并不存在的 `reload.mp3`、`dry_fire.mp3`、`footsteps.mp3`、`mining.mp3`、`chopping.mp3`、`building_hit.mp3`，避免启动时制造缺失资源错误。
   - 这些声音没有被伪造；后续如有真实授权音频资源，再通过外置映射接入。
   - 桃树仍是独立树种，但没有确认到桃树模型；不能把樱花树替代成桃树。

5. **Termux 资源服务器验收脚本**
   - 新增 `tools/termux_resource_smoke_test.py`。
   - 只连接 `http://127.0.0.1:8080`；检查 manifest 版本/路径/size/SHA-256、运行时必需文件、全部 JSON glTF buffer/image 依赖。
   - 默认逐个下载并 SHA-256 验证必需资源；`--all` 可验证 manifest 中所有文件。
   - 此脚本已提交，但尚未在用户手机上运行。

6. **R8 与 APK 验收**
   - Debug/Release 均开启 `minifyEnabled true` 与 `shrinkResources true`；Debug `debuggable false`；NDK debug symbols 为 `none`。
   - CI 除检查 mapping 文件存在外，还检查 R8 mapping 中至少一个 Reactor 类名确实被改名。
   - CI APK 检查要求无 `assets/` 游戏资源目录，保留 ARM64 Filament JNI 库，并运行 `apksigner verify --verbose --print-certs`。
   - R8 是 DEX 压缩/混淆，不是加密；APK 无法做到绝对防反编译。Native 代码仍可反汇编，运行时资源也可能被提取。
   - 当前 workflow 构建的是 Debug variant，签名由 Android debug keystore 提供。尚未配置用户专属 Release keystore / GitHub Secrets；不能将 debug 签名称为正式发布签名。

### 20.3 相关提交

- `7245bd6bca8a452c5306394662592dfd2c71f2f9` — 移除旧 GameRenderer 资源读取代码（随后进一步删除 LegacyGameView）。
- `34a9acdfc3ddc0d0577a15464809b82b4bbba624` — 删除废弃 LegacyGameView。
- `0c026cdec7ce9a6f266465de24408a3b6c4e1873` — FilamentPreviewActivity 改为外置资源加载。
- `4bf1a6656b991a7910fff963513726c18eb22473` / `a9e468a72cae286692f57dcb3eedf553820dafd8` — Download 优先映射与 glTF 依赖闭包。
- `05c36091a77c8f47a37193880ff876b30c51c9b7` / `95a7f4724793bbbe56b66767431ce60728857238` — Filament 生成输出移出 APK assets。
- `616751fb8ef3b156b11e7282b110a0a7b94e957a` — 对用户已核实的樱花树、椰子树和箭袋树资源增加大小/SHA256 固定校验。
- `4de243c6327afc469182ab66126af964406a45e0` — 更新外置资源命名空间单元测试。
- `48f1abd7e8060cc6d241a1b4de30a067c3180a09` / `852adaf8f4cd7f7e3c28c40dbe636ccb4f6bc901` — 扩展运行时必需资源集与生成资源检查。
- `302b4f58b5fefcfa6aec9008a199e8790942b774` — 新增 Termux loopback 资源/依赖验收脚本。
- `bf43936ef127a7b50a987247f83688ab9d36d2a3` / `3fdaadc9205b1b8f3645d0b23573467b0a529cde` — CI 检查所有 Java 资源入口、脚本语法与 dry-run 规则。
- `02213458b7c18bff16bd4fce4ab4b96fcefebf3f` — 精确测试单反斜杠路径穿越拒绝。

### 20.4 CI 失败原因与修正记录

- Run #1472（ID `51956905625`）失败在 JVM 单元测试：旧测试仍断言 Filament IBL/materials 不属于外置资源命名空间。已更新测试为新规则。
- Run #1473（ID `51957228033`）Java 编译失败：`LegacyGameView` 仍把已不再实现 GLSurfaceView.Renderer 的 GameRenderer 传给 setRenderer。已删除整个无引用 LegacyGameView。
- Run #1486（ID `51957578714`）旧 dry-run 检查仍期待字符串 `DRY RUN ONLY`，与新脚本输出不一致。已更新 CI 断言。
- 多个中间 push run 因同一 concurrency group 的新提交而取消；取消不能算成功。
- 本节更新时最新代码仍未取得完整成功 CI、APK 解包验收、R8 mapping 验收和签名验收。需以最新 commit 的 Actions run 为准。

### 20.5 仍未完成的验收

1. 等待最新提交的 Actions 完整执行：JVM tests、资源准备 dry-run、Filament materials/IBL 生成、ARM64 APK build、APK 内容检查、R8 mapping 混淆检查、apksigner 验签、raw APK Release 发布。
2. 检查 Release 中原始 APK 和 SHA256；禁止用 ZIP artifact 替代 APK。
3. 用户手机端需要在 Termux 中先构建 Filament generated assets，再 dry-run 检查，确认无冲突后才运行 `--apply`；启动 `127.0.0.1:8080` 服务并运行 `termux_resource_smoke_test.py`。
4. 安装 CI 发布的原始 APK，启动游戏并观察真实下载进度；检查 Termux server 日志、Android logcat、模型/材质/IBL 加载结果。远程仓库工具不能代替用户手机实测；在用户执行并反馈结果前不得声称真机验收通过。
5. 正式 Release 签名需要用户自行安全配置 keystore 与 GitHub Actions Secrets；不得将 keystore 或密码提交到仓库。


### 20.6 外置 Filament 资源交付与端到端服务器测试补充

- `tools/prepare_local_assets.py` 新增 `--generated-filament-dir`，允许使用预先下载/解压的 Filament `materials/` 与 `ibl/` 目录，不要求用户在手机上重新编译 Filament。
- CI 在 ARM64 APK build 后单独打包 `ReactorNativeFPS-Filament-Assets.tar.gz` 及 SHA-256，作为 GitHub Release 的独立资源文件；它不进入 APK，也不是 APK ZIP。
- Termux 解压目标：`~/ReactorNativeFPS-Assets/filament/`，目录下应直接有 `materials/` 和 `ibl/`。
- 资源准备示例（先 dry-run；检查无缺失/冲突后才加 `--apply`）：
  ```sh
  cd ~/ReactorNativeFPS
  DEST="$HOME/ReactorNativeFPS-Assets"
  python tools/prepare_local_assets.py --destination "$DEST" --download "$DEST/Download" --generated-filament-dir "$DEST/filament" --require-generated
  python tools/prepare_local_assets.py --destination "$DEST" --download "$DEST/Download" --generated-filament-dir "$DEST/filament" --require-generated --apply
  ```
- Termux 启动服务后运行 `python tools/termux_resource_smoke_test.py`；该脚本检查必需资源下载及 SHA-256、manifest 路径和所有 JSON glTF 外部依赖。可选 `--all` 全量校验 manifest 文件。
- CI 新增端到端步骤：在临时资源根目录真实执行 `prepare_local_assets.py --apply`，启动只监听 `127.0.0.1:8080` 的本地服务，再运行同一个 smoke test；该步骤用于证明资源服务器、manifest、glTF 依赖与资源哈希链路可运行，不替代手机实测。
- 本节更新时：较早的 run #1496（ID `51957998762`，代码 commit `02213458b7c18bff16bd4fce4ab4b96fcefebf3f`）JVM tests 已通过，正在执行 ARM64 APK build；包含 Filament 独立资源包与服务器端到端测试的新提交 run #1502（ID `51958565114`）排队等待。必须等待最新提交的 run 结束并核对最终 Release，不能把 #1496 的部分进度当作最终成功。


### 20.7 Android 16 target SDK 与 loopback 网络安全修正

- Run #1496（ID `51957998762`）已通过 JVM tests，但 ARM64 APK 构建在 `lintVitalDebug` 失败：`targetSdk 28` 命中 `ExpiredTargetSdkVersion`。Native C++ 和 R8 阶段已执行；APK 仍未产出。
- 已将 `compileSdk` 与 `targetSdk` 升至 36（Android 16）。
- 已将 Android Gradle Plugin 升至 8.10.1，Gradle 升至 8.11.1；CI 安装 Android SDK Platform 36。AGP 8.10 支持 API 36，最低 Gradle 8.11.1（依据 Android 官方兼容表）。
- 已新增 `app/src/main/res/xml/network_security_config.xml`：
  - base-config 默认禁止明文 HTTP；
  - 仅对 `127.0.0.1` 的 loopback 域规则允许明文；
  - Manifest 引用该配置，并将 `usesCleartextTraffic` 设为 false。
- CI 已新增断言检查 API 36、AGP 8.10.1 和 loopback-only 明文策略。
- 最新代码提交 `28708591503ce24a522f2ffdd192409277235209` 对应 Actions run #1509（ID `51958792910`），当前排队等待。旧 run #1503（ID `51958653069`）仍是 targetSdk 28 代码，不可作为最终验收。


### 20.8 CI 工作流修复记录

- 追加 APK 黑名单检查时，工作流文件发生重复尾部片段，导致 Runs #1512–#1514 创建失败但没有 jobs。已将 `.github/workflows/android.yml` 清理为 554 行，并确认只保留一个 APK 验收步骤和一个 Release 发布步骤。
- 已新增 `paths-ignore: gpt.md`，纯交接文档更新不再触发完整 Android 构建。
- 已将 `concurrency.cancel-in-progress` 设为 true，新分支提交会取消旧版本构建，避免旧 targetSdk/旧资源规则阻塞最新构建。
- 最新源码/工作流提交：`2d518a4a055f46606c7d96c920ae621b7dee49b8`。
- 最新有效工作流 run #1516，ID `51959223774`。工作流已正常创建单一 build job；checkout、资源审计、glTF 引用检查和脚本语法检查通过；KTX2 工具验证进行中。后续单元测试、Android SDK 安装、ARM64 build、外置资源服务器端到端 smoke test、APK/R8/签名检查尚待完成。


### 20.9 Run #1516 最新进度

- Run #1516（ID `51959223774`，head `2d518a4a055f46606c7d96c920ae621b7dee49b8`）工作流结构正常，单一 build job 已执行。
- 已通过：checkout、仓库资产审核、glTF 引用检查、资源脚本语法、KTX2 pipeline、Kenney VFX/license、场景与游戏逻辑静态/单元检查、BuildingWorld 测试、树木扫描测试、meshoptimizer microbenchmark、Java/Android SDK 初始化、Android SDK Platform 36/Build Tools 35 安装、Gradle 8.11.1 初始化、loopback namespace 与 dry-run 资源计划检查、JVM unit tests。
- 当前状态：PNG 无损优化步骤进行中；ARM64 APK build 尚未开始。
- APK 解包、R8 mapping 实际混淆、apksigner 验签、Filament 资源包打包、CI 本地 HTTP 端到端 smoke test、Release 上传均未执行/未通过。尚无可下载 APK。
- 真机 Termux 资源映射和安装后启动测试仍需用户设备执行；本会话不能远程访问用户手机的本地文件系统或安装界面。


### 20.10 Native 资源读取入口审计补充

- 对 `app/src/main/cpp/` 的 30 个 C/C++ 头文件与源文件逐批检索 `AAssetManager`、`AAsset_open`、`AAsset_read`、`AAssetManager_fromJava` 和 `AssetManager`，没有发现 Native AssetManager 资源读取入口。
- 与前述 13 个 Java 文件的零命中结果合并，当前仓库运行时代码不再保留 Android APK AssetManager 游戏资源加载路径；游戏资源入口集中到 Java `LocalAssetSource` 与 loopback manifest。


### 20.11 ARM64 APK 首次成功构建与资源准备回退修正

- Run #1516（ID `51959223774`）在 Android API 36 / AGP 8.10.1 / Gradle 8.11.1 下，JVM tests、PNG 无损优化、`assembleDebug` 均成功；ARM64 Debug APK 已在 CI runner 内真实生成。
- 后续资源准备验证失败的根因：CI 使用空 Download 测试目录时，`choose_download()` 对预设 Download 路径缺失直接抛出 FileNotFoundError，未回退仓库中审核过的源资源。
- 已修复：预设 Download 路径缺失时返回 None，按规则回退仓库资源；真实 Download 命中时仍做 SHA-256 固定校验。Download 同名歧义和目标 SHA 冲突仍然失败停止。
- 最新代码 commit `44f98c236f29f290f0ff50b2e870e1983e6c1c6b` 对应 run #1517（ID `51959815713`），当前排队等待。
- #1516 的 APK 尚未通过后续 APK 内容黑名单、R8 mapping 实际混淆、apksigner、资源包/服务器端到端测试，也没有发布；不能交付 #1516 的临时构建文件。


### 20.12 Run #1517 当前执行状态

- 最新 branch HEAD：`a72e22695c305bdeade4bdfd6829932ae0e7621a`（包含交接文档更新；`gpt.md` 已加入 `paths-ignore`，文档提交不触发构建）。
- Run #1517（ID `51959815713`）已正常启动；截至本次核对，checkout、资产/模型审计、glTF 引用检查、KTX2 pipeline、游戏逻辑测试、树木扫描、meshoptimizer benchmark、Java/Android SDK 初始化、SDK Platform 36 安装、Gradle 初始化和 loopback/Download dry-run 检查均通过。
- JVM unit tests 正在执行；PNG 无损处理、ARM64 build、资源 server smoke test、APK 黑名单、R8 mapping、签名和 Release 仍未完成。


### 20.13 Termux 参数错误与 Run #1517 APK 检查修正

- 用户在本地 Termux 执行准备命令时，旧 checkout 的 `prepare_local_assets.py` 只显示 `--repo/--destination`，拒绝 `--download/--generated-filament-dir/--require-generated`。确认远端分支脚本已支持这些参数；本地仓库需要先同步最新分支，不能要求用户直接执行旧版本命令。
- Run #1517 的 ARM64 APK build、AssetManager 检索、Filament 外置资源包、glTF 依赖闭包以及 loopback server + SHA-256 smoke test 均成功。
- Run #1517 在 APK 黑名单检查失败，唯一命中为 Kotlin coroutine debug metadata 文件 `DebugProbesKt.bin`，它不是游戏内容资源。此前全 APK 范围的 `.bin` 扩展名匹配过宽。
- 已修正检查范围：仅对 APK `assets/` 和 `res/raw/` 下的模型/二进制 buffer/材质/IBL/HDR/音频扩展名执行黑名单检查；同时保留“任何 assets/ 目录条目都不允许”的更严格启动壳规则。
- 修正提交：`5debd0617941f179b7812e9ca0d11c68149b6a00`；等待新的 CI run 进行完整 APK/R8/签名验证。
- 用户 Download/ 原件从未被脚本删除或修改。用户本地运行前必须先 `git pull --ff-only origin stable/reactor-nativefps-baseline` 并查看 `python tools/prepare_local_assets.py --help`。


### 20.14 用户确认树木白名单与 APK CI 修复（2026-12-27）

- 用户更正树木资源要求：只保留樱花树、箭袋树、椰子树；桃树不应存在，不需要下载、补齐或纳入白名单。
- 用户贴出完整 ~/ReactorNativeFPS-Assets/Download 清单，确认樱花树、箭袋树 GLTF/BIN/三张贴图、椰子树 GLB 均已在 Download 目录；用户确认其他模型齐全。未授权删除或覆盖 Download 原件。
- 检查 tools/prepare_local_assets.py：已有三种树的显式 Download 路径、固定文件大小/SHA-256 校验及箭袋树 glTF 依赖闭包；脚本默认 dry-run，只有 --apply 才复制。
- 检查发现 .github/workflows/android.yml 曾有尾部重复拼接、APK 黑名单 shell 行损坏，以及树木白名单仍含 peach_tree.glb。已提交修复：
  - 3138b73d427dba54f9ccd12bb9117f1a65ae4e35：清理重复尾部、修正 APK 检查并移除 Peach 白名单项。
  - b1e4bfba19113be5598749bf8181f4abb5e49884：尝试修正 loopback job 块边界，但仍发现 run: | 与首条 shell 命令粘连。
  - 6f8768a076d5e6d66e7ba4290999af79eff79fe6：重新切分 workflow，run: | 块现在按独立行写入；当前需以该提交对应 Actions run #1522（ID 51977198040）的最终结果为准。
- Run #1520（ID 51977071615）因 workflow 仍有语法问题而失败且没有 jobs；不可作为构建结果。#1522 已触发并处于 queued 状态，尚无成功构建或可交付 APK 证据。
- 目前不能把旧 android-latest APK 作为当前代码包交付。交付条件：#1522/后续最新 HEAD CI 全部通过，真实 ARM64 APK 构建、解包确认 APK 无 assets/ 游戏资源、R8 mapping 有实际混淆、apksigner 验签、loopback manifest/SHA-256 smoke test、Filament 资源包和 raw APK Release 资产均验证通过。Termux 手机端真实启动与下载仍需用户设备实测。


### 20.15 Run #1522 完整成功与最新 APK 发布（2026-12-27）

- Run #1522（ID `51977198040`）对应 workflow 修复提交 `6f8768a076d5e6d66e7ba4290999af79eff79fe6`，最终 `status=completed`、`conclusion=success`；唯一 build job 的全部步骤成功。
- 通过项包括：资产/模型白名单审计（樱花树、箭袋树、椰子树）、glTF 外部依赖、KTX2 pipeline、游戏逻辑与树木扫描测试、JVM tests、ARM64 Debug APK 构建、Download 映射安全、Filament 外置资源包、loopback HTTP + SHA-256 端到端 smoke test、最小 APK / R8 实际混淆验证、apksigner 验签，以及 GitHub Release 原始 APK 发布。
- 最新分支 HEAD 已前进到文档提交 `3a64ded44c7a0ba778f1634a6bb08499bf0aa518`（只更新 gpt.md，父提交为 workflow/CI 代码提交 `6f8768a...`）；本次 CI 的构建源码基准仍是 `6f8768a...`。
- Release tag：`android-latest`，目标 commit `6f8768a...`。已发布原始 APK：`ReactorNativeFPS-Android-ARM64-Debug.apk`，大小 11,947,661 bytes，GitHub asset SHA-256：`772170693581febcd3803a586263b0e6f74c3cea50bb8734395e4475000e3334`。
- APK 直链：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- APK SHA256 文件：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk.sha256
- 独立 Filament 资源包：`ReactorNativeFPS-Filament-Assets.tar.gz`，大小 1,570,848 bytes；SHA-256：`7702839b25e1be73218ff0347af515d9d11dc579cf75f05e05a7fd5da0efd80a`。
- 资源包直链：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Filament-Assets.tar.gz
- 资源包 SHA256 文件：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Filament-Assets.tar.gz.sha256
- Release 仍标记为 Debug / prerelease，不是用户专属正式 Release 签名版本。CI 验证成功不等于用户 Android 设备安装、资源下载或进入游戏实测成功；设备端仍需安装 APK、准备 Termux 外置资源目录、启动 127.0.0.1:8080 服务并实测启动/加载流程。
- 已知启动后进入“正在预热着色器”时的历史 Filament `ResourceLoader::asyncCancelLoad()` SIGSEGV 尚未由本次 CI 或静态检查证明修复；设备端需重点复测并收集日志。


### 20.16 APK 交付目标纠正：本体运行时内置 + 大型游戏内容外置（2026-12-27）

用户明确要求的目标不是“零 assets 的空壳 APK”，而是：**本体 APK 包含游戏运行必需组件/资源，模型、地形贴图、音频、VFX 等大型游戏内容从外部拉取**。本节取代 20.1–20.6 中“APK 不允许有任何 assets / Filament 资源必须外置”的旧规则；旧 APK #1522 不符合本节新目标，不得作为新目标交付。

#### 新资源分类

- APK 内置：Android/Java/C++/JNI 游戏代码、Filament/Jolt 等运行时库、R8 混淆后的应用代码、Android UI/配置，以及 Filament 初始化所需的 5 个生成运行资源：
  - `filament/materials/bullet_hole.filamat`
  - `filament/materials/stone_building.filamat`
  - `filament/materials/building_preview.filamat`
  - `filament/ibl/ibl_ibl.ktx`
  - `filament/ibl/ibl_skybox.ktx`
- 外部下载：`models/`、`environment/`、`textures/`、`audio/`、`vfx/` 中的游戏内容；继续使用同设备 Termux `127.0.0.1:8080`、manifest、size 和 SHA-256 验证。
- HDRI 原始源文件仅作为构建 cmgen IBL 的输入，不是运行时下载资源；许可证文本也不进入外部游戏资源清单。
- APK 的 assets 不再要求为空；CI 必须验证 APK assets 文件集合**恰好**等于上述五个 Filament 必需文件，且全部非空。禁止将 GLB/glTF/BIN、大型贴图、HDRI、音频和其他大型游戏内容打入 APK。
- 不再单独发布 `ReactorNativeFPS-Filament-Assets.tar.gz`；Filament 必需运行资源已随 APK 交付。Release 只发布 raw APK 和其 SHA-256 文件。

#### 已提交的实现变更

- `63616a87a5c1316db4d9943f1959a0b67be829f1`：Gradle assets source set 指向 `app/build/generated/externalRuntimeAssets`，将生成的 Filament runtime 文件纳入 APK。
- `b0ea912281a3b45ef0d66572705bfb2c6e50fc5d`：`LocalAssetSource` 区分 APK 内置 `filament/materials/`、`filament/ibl/` 与外部游戏资源；内置资源由 APK AssetManager 读取，其他资源仍走 loopback manifest/SHA-256。
- `9b2e588db01a0fd2a541c9dfee356a1c7bd8c3bf`：更新 LocalAssetSource 单元测试，确保 Filament bootstrap 属于 packaged 而非 external namespace。
- `c8b70a27d9f03d37f2a2c613b5bf22f19426f484`：本地服务器仅暴露模型、环境、贴图、音频、VFX 外部资源命名空间。
- `a95d49e8a93c905871cc84ffbf7cb8d83494a918`：Termux smoke test 去除 Filament/HDIR 外部依赖。
- `198ea75d290f09666214fde6ad578c90a91bb42e`：资源准备脚本只准备大型游戏内容，不再复制/要求生成 Filament runtime；移除 `--require-generated` 与 `--generated-filament-dir` 参数。Download 原件仍只读，默认 dry-run，`--apply` 才复制。
- `c292d939ad1eca7a866a2e2ba7b85cd2fc1cceaa`：启动加载提示改为外部游戏资源检查；本体可先启动并显示大厅，按开始游戏时才要求本机外部资源服务。
- `aafc4c3e08a4c9730dee4044afc70a4c184d654d` / `d12e40d4d802a505ab7a97f97fa54f3a00719a05`：重写 Android workflow 的 APK 资源 allowlist、Filament 内置资源检查、外部游戏资源端到端测试、R8/签名和 raw APK 发布；后一个提交修正 shell grep/printf 转义。

#### 当前 CI 状态与交付边界

- 当前分支 HEAD：`d12e40d4d802a505ab7a97f97fa54f3a00719a05`。
- 新目标对应 CI #1532，run ID `51978818965`，检查时状态 `pending`；链接：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51978818965 。必须等待最终完整成功并核验 Release APK 内容，不能把 #1522 旧 APK 当成新目标。
- 中间 workflow 提交 `aafc4c3...` 对应 #1531；最终应以 #1532 的 head SHA 和 CI 结果为准。
- 本次新 workflow 将在 APK 内检查五个 Filament 文件精确 allowlist；外部资源 server smoke test 只检查 models/environment/textures/audio/vfx。
- 新 APK 生成后必须核对：APK 中五个必需 Filament 文件存在且非空；没有大型游戏内容；ARM64 Filament JNI 库存在；R8 确实混淆；apksigner 验证成功；Release raw APK 与 SHA256 匹配。
- 真机安装、Termux 资源准备和游戏启动仍未验证。历史 `ResourceLoader::asyncCancelLoad()` SIGSEGV 仍需设备端重点复测；不能因 CI 成功就称该崩溃已修复。
- 新 Termux 准备命令不再带 `--require-generated` 或 `--generated-filament-dir`。先 dry-run：
  ```sh
  cd ~/ReactorNativeFPS
  DEST="$HOME/ReactorNativeFPS-Assets"
  python tools/prepare_local_assets.py --destination "$DEST" --download "$DEST/Download"
  ```
  检查没有缺失和冲突后再加 `--apply`。不要删除或覆盖 Download 原件。


#### 20.16.1 Workflow 去重修正

- 检查 Actions #1532 的 job step 列表时发现，workflow 尾部重写误保留了原有 JVM test / PNG 优化 / ARM64 build，又追加了一套重复步骤；该 run 已被新提交自动取消，不作为验证结果。
- 已删除重复的第二套 JVM test、PNG 优化和 APK build 步骤，保留一套既有测试/构建，再执行本节新的资源分类、APK 内容 allowlist、外部下载 smoke test、R8 和签名验收。
- 修正提交：`54662ecb78898adc0adbf8d2e94c6307964c78ba`。
- 新的 CI #1533（run ID `51978906359`）对应此 commit，检查时状态 queued。之前 #1532（`51978818965`）因重复构建步骤已 cancelled。
- 当前分支 HEAD：`54662ecb78898adc0adbf8d2e94c6307964c78ba`；后续只以 #1533 或更新 HEAD 的最终完整 CI 结果为准。


#### 20.16.2 本体 APK 加入玩家开局装备模型（2026-12-27）

进一步审查 `FilamentGameView.loadGameScene()` 发现，开局工具与 AK-47 会在场景初始化时无条件读取，因此用户所说“本体 APK 包含游戏运行必备物品”不仅指引擎库和 Filament 材质，还应包含这些实际装备模型。新规则进一步扩展为 **8 个内置 assets 文件**：

- Filament 必需运行资源 5 个（见 20.16）。
- `models/ak47.glb`：由 `assets/model-pack/ak-47.glb` 复制生成。
- `models/stone_axe.glb`：由 `assets/model-pack/fiexed_-_stone_axe_free.glb` 复制生成。
- `models/stone_pickaxe.glb`：由 `assets/model-pack/pickaxe_-_stone_ageprimal.glb` 复制生成。

实现方式：Gradle `prepareBootstrapAssets` Copy task 在 `preBuild` 前把三个 starter 模型放入 `build/generated/externalRuntimeAssets/models/`；同一个 generated assets root 与 Filament 输出一起进入 APK。LocalAssetSource 对这三个精确路径优先从 APK 读取；其他世界模型、树木、动物、地形/建筑贴图、音频和 VFX 仍走 Termux 外置资源服务器。资源准备脚本和 smoke test 已将这三个 starter 模型从外部必需清单移除。

相关提交：
- `d232e8d80fd49cce0c0903959d6690ffab3235fa` — Gradle 初步接入 starter 模型 Copy task。
- `c9e76a404ed6cf9665b3c5a2c39edbe5fae03401` — LocalAssetSource 将 starter 装备识别为 APK 内置资源。
- `23195bdf01ab387af093c3590f0aa13817cdf5df` — 单元测试覆盖 AK-47、石斧、石镐内置路径。
- `c9325a4f181e164b48f9d2d32b738559143ae5c2` — 外部资源准备脚本不再复制 starter 模型。
- `d5ae2f0432b4e6fa48eae1f4d4845eff1786a092` — Termux smoke test 不再要求 starter 模型出现在外部 manifest。
- `240686d746d3552c9ad178de39b165bd7120f6d2` — CI APK allowlist 加入三种 starter 模型。
- `575556048679d53e00eb2189d3fa2235d6777559` — 将 Copy task 移到 android DSL 外并修正 Gradle 注释。
- `9ad21c5fb8c39fe9cd0034b11bcdc24c9347ac18` — CI 显式校验三个 starter GLB 源文件存在且 GLB header 正确。

当前目标分支 HEAD：`9ad21c5fb8c39fe9cd0034b11bcdc24c9347ac18`。对应 CI #1541，run ID `51979366385`，检查时 queued：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51979366385 。此前 #1533–#1540 都因后续提交更新而取消，不作为 CI 结果。必须等待 #1541 的最终构建、APK 精确 8 文件 allowlist、外部资源端到端下载、R8、签名和 Release 全部成功。

旧 #1522 APK 仍不符合此新目标。新的最终 APK 体积会比纯启动壳增加 starter 模型与 Filament 运行资源大小；不能预先假定具体文件大小，必须以 CI 实际产物为准。


#### 20.16.3 Starter 模型 Copy task 路径修正

- 复核 Gradle 子项目路径后发现，`app/build.gradle` 中相对路径 `assets/model-pack/...` 会被解析为 `app/assets/model-pack`，而实际模型在仓库根目录 `assets/model-pack`。
- 已改为 `rootProject.file('assets/model-pack/...')`，确保 Gradle Copy task 从仓库根目录读取三个 GLB starter 源文件。
- 修正提交：`11a48d9656f804885d10476e4168c3687b874375`。
- 当前 branch HEAD：`11a48d9656f804885d10476e4168c3687b874375`；新 CI #1542（run ID `51979433682`）状态 pending：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51979433682 。#1541 是前一 commit 的 run，不应当作最终验证。


#### 20.16.4 内置装备的外部命名空间排除修正

- CI #1542（run ID `51979433682`，head `11a48d9656f804885d10476e4168c3687b874375`）在 JVM 单元测试 `LocalAssetSourceTest.recognizesExternalRuntimeAssets` 失败，断言行 21：`isExternalAssetPath("models/ak47.glb")` 仍返回 true，因为通用 `models/` 前缀规则未排除内置 starter 模型。
- 已修正 `isExternalAssetPath`：先检查 `isPackagedRuntimeAssetPath`，内置 Filament 资源及 AK-47/石斧/石镐均明确返回非外部；其他 models 继续使用外部 namespace。
- 修复提交：`2c75d7734c4d1d62bfd9064a2b35736d0383e542`。
- CI #1542 其余前置检查通过，但因 JVM test 失败，PNG 优化、APK build、精确 8 文件 allowlist、资源端到端、签名与 Release 均 skipped；不得记作 APK 构建成功。
- 新 CI #1543，run ID `51979909375`，head `2c75d7734c4d1d62bfd9064a2b35736d0383e542`，检查时 queued：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51979909375 。


#### 20.16.5 CI #1543 的 Maven Central 限流与失败 Job 重试

- CI #1543（run ID `51979909375`，head `2c75d7734c4d1d62bfd9064a2b35736d0383e542`）的 JVM 测试步骤并未真正运行测试：Gradle 配置阶段解析 Android Gradle Plugin classpath 依赖时，Maven Central 返回 HTTP 429 Too Many Requests（例如 Kotlin stdlib 2.1.0、httpmime 4.5.6、commons-io 2.16.1、ASM 9.7.1）。因此这次失败属于外部依赖仓库限流，不是新的代码断言失败；PNG 优化、APK build 和后续验收均 skipped。
- 已通过 GitHub Actions 的 rerun-failed-jobs 接口成功触发 #1543 失败 job 重试（attempt 2），不改变代码提交；等待重试的 JVM 测试和后续 APK 构建结果。
- 内置资源分类修复提交 `2c75d7734c4d1d62bfd9064a2b35736d0383e542` 保持当前代码基准。若 Maven Central 再次 429，先使用有限次数失败 job 重试，不为外部临时限流改动项目依赖版本。


#### 20.16.6 APK 构建成功但发现额外 cmgen 输出，改为精确 assets include 白名单

- CI #1543 attempt 2 的 JVM tests、PNG 无损优化和 ARM64 APK build 均通过；随后 step 26 精确 APK allowlist 失败。实际 APK assets 集合为预期 8 个文件外加 `assets/filament/ibl/sh.txt`。
- 已从 `FilamentGameView` 读取路径确认运行时使用 `ibl_ibl.ktx` 与 `ibl_skybox.ktx`，不读取 `sh.txt`。为避免无用文件进入 APK，Gradle `sourceSets.main.assets` 改为显式 include 精确 8 个文件：5 个 Filament materials/IBL + 3 个 starter GLB；生成目录里的其他 cmgen 输出不再打包。
- Gradle 修正提交：`c8bf6c0bb1e067fba8d489eeae7f59d0156e7770`。
- CI 静态检查同步验证 Gradle include 列表提交：`d3b3d31a75550dfe0d5dfc88503b73032f0123ce`。
- #1543 attempt 2 未执行 APK 后续资源端到端/R8/签名/发布步骤，因为 step 26 allowlist 未通过；尽管 ARM64 APK 确实生成，不能作为合格交付。
- 最新 CI #1545（run ID `51981235718`）对应最新 workflow/Gradle include 规则 commit `d3b3d31a75550dfe0d5dfc88503b73032f0123ce`，检查时 pending：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51981235718 。#1544 是前一 Gradle 规则提交的 run，已被新提交取消。


#### 20.16.7 Filament cmgen 的 sh.txt 作为 IBL 辅助数据纳入本体 APK

- CI #1545 的 ARM64 APK build 成功，但精确 8 文件 allowlist 检查仍失败；实际 APK 包含 9 个文件，唯一额外项为 `assets/filament/ibl/sh.txt`。Gradle SourceDirectorySet include 过滤没有排除该由 Filament 工具链产生的文件。
- 检查 `FilamentGameView.loadFilamentEnvironment()` 当前只显式读取 `ibl_ibl.ktx` 与 `ibl_skybox.ktx`；`sh.txt` 是同一 cmgen IBL 输出目录中的小型球谐辅助数据，不属于大型游戏内容。为保持生成 IBL 资源闭包完整，决定将其作为 APK 内置 IBL 辅助数据，而不是继续尝试依赖 SourceSet include 排除。
- 本体 APK 精确白名单现为 **9 个文件**：3 个 .filamat + 2 个 KTX + 1 个 sh.txt + AK-47/石斧/石镐 3 个 GLB。
- Gradle include 补充提交：`6d545c2a4dd2cf04ce3ac8e3a28db676e470ed24`。
- CI expected allowlist / 打印信息补充提交：`4e6add04c307acd0ba0f80e981ff4bd0e8d1afbf`。
- #1545 因旧 8 文件 expected list 不含 sh.txt 而失败；#1546 对前一提交的 run 被后续提交取消。新 CI #1547，run ID `51982048937`，head `4e6add04c307acd0ba0f80e981ff4bd0e8d1afbf`，检查时 queued：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51982048937 。


#### 20.16.8 混合式 APK 目标最终 CI 成功并发布（2026-12-27）

- CI #1547（run ID `51982048937`，attempt 1）最终 `completed/success`，head commit `4e6add04c307acd0ba0f80e981ff4bd0e8d1afbf`。Actions：https://github.com/Hivber/ReactorNativeFPS/actions/runs/51982048937
- 成功验证：资产/模型白名单、glTF 引用、KTX2、游戏逻辑与树木扫描、JVM tests、PNG 无损优化、ARM64 Debug APK build、精确 9 个 APK assets allowlist、外部 loopback 资源服务器端到端下载、manifest 62 项、4 个 glTF 依赖、22 个 SHA-256 下载、R8 实际混淆 57 个 Reactor 类、ARM64 Filament JNI、apksigner 验签和 raw APK Release 上传。
- APK assets 精确包含 9 个文件：
  1. `filament/materials/bullet_hole.filamat`（55,815 bytes）
  2. `filament/materials/stone_building.filamat`（418,151 bytes）
  3. `filament/materials/building_preview.filamat`（57,928 bytes）
  4. `filament/ibl/ibl_ibl.ktx`（2,095,456 bytes）
  5. `filament/ibl/ibl_skybox.ktx`（1,572,932 bytes）
  6. `filament/ibl/sh.txt`（885 bytes）
  7. `models/ak47.glb`（1,828,928 bytes）
  8. `models/stone_axe.glb`（1,748,656 bytes）
  9. `models/stone_pickaxe.glb`（3,024,992 bytes）
- 其他世界模型、樱花/箭袋/椰子树、动物、世界道具、地形/建筑贴图、音频、VFX 仍由 Termux loopback 外置资源系统提供；资源服务器 smoke test 通过。
- Release tag `android-latest` 已由本次成功 workflow 上传新的 raw APK。目标 commitish：`4e6add04c307acd0ba0f80e981ff4bd0e8d1afbf`。
- APK 文件：`ReactorNativeFPS-Android-ARM64-Debug.apk`；大小 19,527,716 bytes（约 18.62 MiB）；GitHub Release asset digest SHA-256：`37a0dfa7b086a7bb38e18f8d3482ad8538e43c7dfe756e2960b848c47802a9dd`。
- APK 下载：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- SHA-256 文件：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk.sha256
- 签名为 Android Debug signer（非用户专属正式 Release keystore）；apksigner v1/v2 验签成功，zip 完整性测试通过。
- 旧 release 仍保留之前纯外置方案上传的 `ReactorNativeFPS-Filament-Assets.tar.gz` 和对应 sha 文件；它们是历史遗留资产，新 APK 已内置 Filament runtime/IBL，不再需要该旧压缩包。不要把它当作当前必需资源包。
- CI 成功不代表手机已安装或真机运行成功。用户端仍需安装新 APK、使用更新版 `prepare_local_assets.py` 对 Download 做 dry-run 后按结果 `--apply`、启动 Termux loopback server 并测试实际下载/启动。历史 `ResourceLoader::asyncCancelLoad()` SIGSEGV 仍需真机重点复测。

## 21. PC 整机选购记录（2026-12-28）

本节记录用户明确选择的第一候选整机；这是用户的 PC 采购决策记录，不代表 ReactorNativeFPS 开发机已购买或已到货。

### 第一选择：微星 MSI 宙斯盾 S2 AI

用户指定的候选配置：
- CPU：AMD Ryzen 7 9800X3D。
- GPU：NVIDIA GeForce RTX 5070 Ti 16GB。
- 内存：32GB DDR5。
- SSD：1TB。

主要用途：Unity 普通 3D 游戏开发、VRChat（桌面模式及 PCVR，涉及高精度 Avatar）、少数朋友使用的 Minecraft Server（原版或轻量插件）。用户倾向购买品牌预装整机，不希望自行组装，关注整体性价比。

### VR 头显状态

- 用户目前尚未确定/提供 VRChat 头显型号，状态记为“未知”。
- 不得擅自假设为 Quest 3、PICO 4、Valve Index 或其他型号。
- RTX 5070 Ti 16GB 暂作为均衡基准；在头显型号、分辨率、刷新率及串流方式明确前，不应断言一定需要升级 RTX 5080，也不应对具体 PCVR 画质作保证。

### 采购核验事项

- 当前列出的 32GB DDR5 + 1TB SSD 是用户明确指定的候选规格，不要自动改写成 64GB + 2TB 已购配置。
- 下单前核对京东商品实际可选规格、内存是否双通道（优先 2×16GB）、主板/电源具体型号、散热、机箱空间、保修及升级政策；商品实时成交价需以京东页面为准。
- 当前仅为第一选择/采购意向；尚无购买、收货或实测记录。


## 22. 信息来源优先级与冲突处理（2026-12-28）

用户明确规定，涉及 ReactorNativeFPS 的项目事实、实现状态、需求和决策，信息来源优先级为：

1. **实际代码 / 仓库当前状态**：最高优先级。以目标分支当前 HEAD 中的源码、配置、资源、测试和可验证 CI 结果为准；文档或记忆不能覆盖实际实现。
2. **仓库根目录 `gpt.md`**：第二优先级。作为项目决策、历史背景、工作交接和待办记录；必须结合当前代码核实，不能把文档计划当成已实现功能。
3. **ChatGPT Memory（记忆）**：第三优先级。仅作为摘要、检索线索和跨对话提醒；不得凌驾于代码或 `gpt.md`。

发生冲突时，先检查当前目标分支和相关实际文件，再核对 `gpt.md`；记忆只用于提示可能需要查找的内容。若发现 `gpt.md` 与实际代码不一致，应以代码为准，并在后续文档更新中修正文档。若记忆与 `gpt.md` 不一致，应以 `gpt.md` 为准，并在适当时更新记忆。禁止仅凭旧对话、记忆摘要或未核实的历史提交声称当前实现状态。


## 23. 本体 APK / 外部内容资源交付目标复核（2026-12-28）

本次重新按用户明确目标复核：**本体 APK 包含游戏运行必需组件与开局必备物品；大型游戏内容从外部资源服务拉取。** 当前代码已存在混合式实现，不能将其误称为“零 assets 空壳 APK”。

### 当前代码核查（目标分支当前 HEAD）

- 本次审计基准 HEAD：`318f5f828bfc81bbcc11ef540961589bfafef4b2`（随后仅追加本节文档与 CI 验收修复）。
- `app/build.gradle` 将生成的 Filament runtime assets 和三件开局装备打入 APK；当前配置精确 include 9 项：3 个 Filament `.filamat`、2 个 IBL KTX、1 个 cmgen `sh.txt` 辅助文件，以及 AK-47/石斧/石镐 3 个 GLB。
- `LocalAssetSource.isPackagedRuntimeAssetPath()` 将 Filament materials/IBL 和三件开局装备映射到 APK AssetManager；其他 `models/`、`environment/`、`textures/`、`audio/`、`vfx/` 走 `127.0.0.1:8080` manifest、size/SHA-256 校验和应用私有缓存。
- `FilamentGameView.loadGameScene()` 在世界初始化时读取世界模型、动物模型、掉落模型和 Quiver Tree glTF 的 BIN/贴图依赖，并读取内置石镐/石斧/AK-47。
- `MainActivity.startGameplay()` 在后台线程检查本机 manifest；资源服务不可用时显示提示并回到大厅。实际下载在资源读取时发生，并通过进度监听回报。
- `tools/prepare_local_assets.py` 负责将大型内容映射到资源目录，默认 dry-run，`--apply` 才复制；Download 原件不删除、不覆盖。服务器只绑定 loopback，manifest 只暴露批准的外部命名空间。
- APK 内置资源与外部资源分层总体符合用户目标；本轮没有改动 APK 资源分类或模型清单，也没有更改树种白名单（樱花树、箭袋树、椰子树；桃树不纳入）。

### 本轮发现并修复的 CI 验收缺口

- Java `MainActivity.GameRenderer` 明确执行 `System.loadLibrary("reactor_native")`；CMake target 名为 `reactor_native`，其中包含 C++17 游戏核心并静态链接 Jolt、meshoptimizer、Recast/Detour。
- 原 workflow APK native 检查只验证 Filament JNI 库，未显式验证游戏自己的 `libreactor_native.so`，属于本体 APK 验收缺口。
- 已修改 `.github/workflows/android.yml`：新增 Java `System.loadLibrary("reactor_native")` 声明检查，并将 `reactor_native` 加入 ARM64 APK native library 必需清单。
- 修复提交：`318f5f828bfc81bbcc11ef540961589bfafef4b2`。
- 本次只修 CI 验收，不代表新 APK 已构建或已发布；必须等待该提交对应 workflow 完整成功，并确认 raw APK 内容与 SHA256。

### 尚待核实/设备端验收

1. 本轮未在 Android 真机安装运行新 APK；Termux 资源服务器、首次完整下载、场景加载和资源缓存仍需设备实测。
2. 需要继续观察历史 Filament `ResourceLoader::asyncCancelLoad()` SIGSEGV；CI 静态检查不能证明该崩溃已修复。
3. 当前游戏开始流程要求本机资源服务器 manifest 可访问；服务器未启动时会回到大厅并提示用户启动 Termux。不能描述为可离线完整进入世界。
4. 本轮没有变更 APK 的 9 项 assets allowlist、外部资源清单、资源准备脚本或 Release tag。

## 24. 暂停加载所有外部 GLB/glTF 模型（2026-12-29）

用户明确修正范围：**只停用 .glb / .gltf 模型文件的加载，不停用贴图，不删除任何模型文件，也不影响建筑摆放系统。** 本次按“保留资源、停用运行时导入”执行。

### 当前代码变更

- FilamentGameView 增加 ENABLE_IMPORTED_GLTF_MODELS = false，作为外部导入模型的总开关。
- 世界道具/树木 GLB/glTF 的 CPU 几何扫描与 Filament 模型实例化均跳过；动物 GLB、动物掉落模型、开局石斧/石镐/AK-47、作弊掉落模型的加载/实例化也由该开关关闭。
- 动物模拟状态、库存/装备选择、战斗状态等原生逻辑没有删除；因无对应模型实例，相关对象当前不会显示模型外观。
- 保留程序化地形生成与地形渲染、建筑放置/预览/已放置建筑的程序化几何、建筑 PBR 材质和贴图、弹孔贴花贴图、KTX IBL/天空盒、其他 PNG/JPG 等纹理加载。
- 地形仍由现有程序生成网格构建；buildTerrainGlb() 生成的是运行时临时地形几何容器，不是从资源目录读取的外部模型文件。不得将其误判为重新加载了外部 GLB 模型。
- 所有模型源文件、APK 既有资源文件、Termux Download 原件和资源 manifest 均未删除或修改。LocalAssetSource 的模型路径映射仍保留，但当前主游戏场景不再请求这些模型路径。
- 加载进度文案由“正在读取世界模型”改为“正在初始化世界地形”，资源上传阶段改为“正在上传地形与材质资源”。

### 代码提交与验收状态

- 2c2bfaf286c1c4084360155c4010e056e95e461e：增加总开关并停用主要模型加载路径。
- 4f8b515e882ae0ac3aa7ddfb33fd5778166c4313：补齐世界道具模型实例化循环的关闭条件。
- 7ea9b440977385c119ba9d84795c92ca5f5aed47：修正加载进度文案。
- 当前目标分支代码已更新；本次文档不代表 CI 或真机运行已成功。
- 最新源码提交对应 Android CI 需要检查完成状态；尚未验证 APK、设备启动、建筑摆放、贴图加载及无模型模式下的完整玩法。
- 重要风险：当前世界道具/树木原生生成依赖导入模型扫描注册的 bounds/ground anchor；模型扫描关闭后，这些需要 GLB bounds 的世界道具不会生成/显示。建筑放置是独立的程序化渲染路径，预期保留，但必须通过 CI 和真机测试确认。
- 后续验收必须确认：APK 可构建；游戏可进入场景；地形和 PBR/IBL 纹理正常；建筑预览、放置、碰撞和已放置建筑渲染正常；运行日志没有 GLB/glTF 外部模型读取；模型文件仍完整保留。

## 25. 恢复玩法逻辑开发与无 GLB 模式审计（2026-12-29）

### 用户最新决定
- 用户表示“继续”，恢复 ReactorNativeFPS 的后续工作；当前优先方向为完善游戏玩法与逻辑。
- GLB/glTF 模型的自制、下载、获取和导入计划继续暂停；不恢复模型加载，不删除或清理已有模型、贴图及其他资源。
- 不进行引擎重写；继续保留 Java + C++17 + JNI + Filament + Jolt 等现有架构。
- 后续工作先审计已有实现，再修复真实缺陷，避免重复实现已存在系统。

### 本次源码核查基准
目标分支：`stable/reactor-nativefps-baseline`。
本次读取的文件 blob：
- `app/src/main/java/com/terracore/reactor/FilamentGameView.java` — `0164d64bab9c7617e385edad6bc81419ee42634b`
- `app/src/main/java/com/terracore/reactor/MainActivity.java` — `0434ad126f191ec60c07459416aa338c9c204475`
- `app/src/main/cpp/reactor_native.cpp` — `598a288d4e69fa16ae28870ec7191208c8ee84c1`
本次未取得可验证的目标分支 HEAD commit SHA；以上为文件 blob SHA，不应误写成 commit SHA。

### 已有玩法逻辑（源码存在，尚不等于完整验收）
- C++ 原生模拟已有饥饿/口渴消耗、饥渴伤害、生命恢复、消耗品使用。
- 背包已有堆叠插入/提取、格子移动/交换/合并、拆分、丢弃到世界及拾取逻辑。
- 已有基础制作配方、弹药制作、资源采集与耗尽奖励、容器战利品。
- 已有武器射击/装弹/切换冷却、动物伤害与掉落、火箭爆炸、建筑伤害。
- 已有地基/墙体 socket、支撑关系、建筑碰撞体、建筑存档恢复。
- 已有玩家、世界实体、动物、掉落物和建筑的本地持久化数据路径。
以上需继续做端到端验证，不能仅凭函数存在声称玩法正确。

### 本次发现的首要阻塞
- `FilamentGameView.java` 当前 `ENABLE_IMPORTED_GLTF_MODELS = false`。
- `loadGameScene()` 因此跳过所有 `PROP_FILES` 的 GLB/glTF CPU 几何扫描。
- C++ `preparePropModels()` 依赖已扫描的 GLB collider boxes / ground anchor 来设置 `propModelInfo[].ready`。
- `addPropRegion()` 对 `propModelInfo[modelIndex].ready == false` 直接跳过生成。
- `nativeSetWorldSeed()` 调用 `generateWorldProps()`，因此在无 GLB 扫描模式下，依赖这些模型边界的资源节点、容器和其他世界道具可能全部不生成；`findTargetProp()`、采集、交互和拾取也就没有有效目标。
- 这与用户“暂停 GLB 模型，但继续完善玩法逻辑”的目标冲突，是下一阶段应先处理的逻辑阻塞。
- 修复方向：将世界实体的玩法定义（实体类型、交互类型、采集次数、掉落表、碰撞/交互范围、地面锚点）从 GLB 几何扫描结果中解耦；不重新启用 GLB 加载。若需要可见目标，后续单独评估最小程序化占位几何，不能擅自恢复导入模型。
- 本次仅审计，尚未修改游戏源码、未运行测试、未触发或验证 CI、未生成 APK、未进行真机测试。

### 下一步优先顺序
1. 修复无 GLB 模式下世界实体/资源/容器生成与交互的逻辑依赖。
2. 为世界实体生成、采集奖励、容器一次性开启、背包满载、丢弃/拾取和存档恢复补充可自动运行的原生测试。
3. 再按用户确认的玩法优先级审查生存数值、背包/制作、建造、战斗和世界存档。
4. 每项修复单独核对 Android ARM64 CI；CI 成功与真机验证分别记录。


## 26. 世界玩法实体与 GLB 几何解耦修复（2026-12-29）

### 本次代码修改
文件：`app/src/main/cpp/reactor_native.cpp`
提交：`28fc53e4ed4ea7244c00bc74cce7eeeed6c8f4b6`

- 将 `PropModelInfo.ready`（玩法实体逻辑边界可用）与新增 `hasImportedGeometry`（确实存在已导入 GLB 几何）分离。
- 新增 `setGameplayFallbackPropModelInfo()`：为世界资源节点、容器、补给箱、灌木/地表道具及树木建立基于目标尺寸的逻辑交互边界；不读取、不加载、不生成 GLB。
- `preparePropModels()` 仍优先采用真实导入几何扫描结果；没有 GLB 几何、边界无效或树木 ground anchor 缺失时，使用玩法逻辑边界，不再让实体因缺少模型扫描而被整体跳过。
- `addPropRegion()` 可按逻辑边界生成世界实体；`findTargetProp()`、采集、容器交互和世界物品拾取可使用这些逻辑边界。
- 实际 GLB 渲染、依赖导入模型的 Jolt 道具碰撞体、以及道具子弹遮挡仍要求 `hasImportedGeometry` 为真；没有可见模型时不会制造不可见物理障碍。
- 桃树生成继续要求真实导入几何（`hasImportedGeometry`），遵守其资源文件尚未确认可用的既有约束。
- 世界生成增加实体统计日志：总数、逻辑边界就绪数、可采集节点数、容器数、实际导入几何数；若逻辑实体未全部就绪或采集/容器类别缺失则输出 ERROR。
- 玩家状态恢复前调用 `preparePropModels()`，使 GLB 停用状态下的逻辑元数据可用，避免存档校验把世界实体误判为无效。
- 没有恢复 `ENABLE_IMPORTED_GLTF_MODELS`，没有删除或更改任何模型、贴图或外部资源文件。

### 当前验证
- GitHub Actions Android APK workflow：Run ID `52536836302`（run #1552），对应源码提交 `28fc53e4...`。
- 已完成并通过的 workflow 步骤 1–17：资产与 glTF 引用检查、工具脚本语法、KTX2 管线、场景/Filament 初始化、CPU-only 树木扫描约束、玩家与世界存档静态检查、工具挥击/容器交互静态检查、建造系统 C++ 测试、BuildingWorld 测试、保留树种扫描测试、网格优化 microbenchmark、Java 环境设置。
- 截至本次记录，Android SDK 环境安装步骤正在执行；ARM64 APK 构建、APK 校验/发布尚未完成。
- 当前没有真机安装或游戏内交互验证。CI 静态检查通过不能代替真机确认资源节点是否实际生成、能否采集/开箱。
- 该修复提供逻辑交互边界而非视觉占位模型；GLB 停用时资源实体仍没有对应模型外观，这是用户暂停模型工作后的预期限制。

### 下一步
1. 等待 Run `52536836302` 完成，检查 SDK 安装、JVM 测试、ARM64 APK 构建、APK 内容和签名验证。
2. 若 CI 成功，记录原始 APK 直链和 SHA256（仅在实际产物可读取时）；不声称真机通过。
3. 后续玩法审计优先检查：容器一次性开启/库存满载的 loot 事务正确性、资源采集与掉落计数、背包拖放/拆分/丢弃/拾取边界、世界存档恢复与实体 ID 稳定性。


## 27. 背包事务与动物肉掉落修复（2026-12-29）

### 本次代码修改
文件：`app/src/main/cpp/reactor_native.cpp`
源码提交：`0dfc539252f9e2c5fc543541c00069e52e6241dd`
回归检查工作流提交：`750723d10c376750ccffbc808c2b193df16e0bde`

- 新增 `InventoryLootEntry`、`inventoryCanInsertBatch()` 和 `inventoryInsertBatch()`，先在背包副本上模拟整个奖励清单，确认所有物品均有空间后才统一写入，避免同一容器奖励的多种物品分别检查时重复占用空格容量。
- 容器奖励现在先完整检查背包容量；空间不足时容器保持关闭且不发放任何一部分物品，玩家整理背包后可以重试，不再出现已开箱但部分奖励被丢弃。
- 弹药奖励按 240 发储备上限计算实际增加量；储备已满且容器没有其他奖励时，容器不会被错误标记为已开启。
- 动物肉掉落支持部分拾取：背包只接受可容纳的数量，世界掉落保留剩余数量；只有剩余量为零才删除掉落实体。
- Android workflow 的“timed tool swings and container-only interaction”检查增加背包批量事务、容量不足保持关闭、肉掉落剩余量的静态回归断言。

### CI 状态
- 早先 run `52536836302`（run #1552）被后续提交的 concurrency 规则取消，不能作为通过或失败。
- 源码 run `52537694508`（run #1553）也因随后的 workflow 回归检查提交而取消。
- 当前最终验证 run：`52537740946`（run #1554），对应 workflow 提交 `750723d10c376750ccffbc808c2b193df16e0bde`，包含源码提交 `0dfc539...` 的全部变更；截至本次记录为 `in_progress`；步骤 1–23 已完成（包括 JVM unit tests 和逐像素一致性验证的无损 PNG 优化），步骤 24 ARM64 Debug APK 构建正在执行。
- 尚无本轮 APK 成功构建、签名校验、Release 发布或真机验证结果。

### 下一步
1. 等待 run `52537740946` 完成并检查所有测试、ARM64 APK 构建、APK 内容与签名校验步骤。
2. 如果构建通过，检查原始 APK Release 资产并记录 SHA256；不把 CI 通过当作真机验证。
3. 继续审计资源采集奖励溢出、背包拆分/丢弃/拾取边界和世界存档往返一致性。


## 28. 本轮 ARM64 APK 构建与 Release 验证（2026-12-29）

### 最终 CI
- Workflow：Android APK，Run ID `52537740946`，Run #1554。
- 触发提交：`750723d10c376750ccffbc808c2b193df16e0bde`。
- 结果：`completed / success`。
- Android ARM64 Debug APK 构建成功；JVM tests、资源命名空间/下载 SHA-256 测试、APK 内容/ARM64/R8 检查、签名验证、原始 APK Release 发布步骤均成功。
- Run #1552（`52536836302`）和 #1553（`52537694508`）因同分支后续提交触发 concurrency 取消；它们不是失败，最终以 #1554 成功为准。

### 已验证 Release 资产
Release：`android-latest`  
页面：https://github.com/Hivber/ReactorNativeFPS/releases/tag/android-latest  
目标源码/工作流提交：`750723d10c376750ccffbc808c2b193df16e0bde`

原始 APK：
- 文件：`ReactorNativeFPS-Android-ARM64-Debug.apk`
- 下载：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- 文件大小：19,513,720 bytes
- GitHub Release API 提供的 SHA-256：`1c505d19309640862397deda04d489f631b20c979164fd68c903215400730abc`
- 同时存在 `ReactorNativeFPS-Android-ARM64-Debug.apk.sha256` 伴随校验文件。

### 验证边界
- 已确认 CI 成功、APK 已构建、签名验证步骤成功、Release 原始 APK 与 SHA-256 元数据已发布。
- 尚未在用户 Android 设备上安装、启动或进行实际采集/开箱/背包/存档交互验证；不得称为真机验收通过。

### 下一步持续开发
1. 修复资源采集时基础奖励/最终奖励因背包剩余容量不足而被静默丢失的问题：保留未装入背包的剩余数量为可拾取世界物品。
2. 检查背包拖放丢弃、部分拾取、满载和异常输入边界。
3. 检查世界存档往返后实体 ID、容器 opened 状态、资源采集进度和动物掉落剩余数量的一致性。
4. 生存消耗节奏当前代码为饥饿每 18,000 tick 减 1（60 FPS 下约 5 分钟）、口渴每 10,800 tick 减 1（约 3 分钟）、饥饿或口渴归零后每 1,800 tick 伤害 1 点（约 30 秒）；是否调整属于玩法平衡决策，先收集其他玩法事实再向用户确认目标节奏。


## 29. 资源采集奖励溢出保护（2026-12-29）

### 本次代码修改
文件：`app/src/main/cpp/reactor_native.cpp`
源码提交：`7eb9165c0cd39830a97fc7ce2150a283d2bd5355`
回归检查工作流提交：`6373328bab97c7ba21475f459cb175737078aa35`

- 新增 `spawnWorldInventoryDrop(item, amount, x, z)`，将未能放入背包的资源数量保留为可拾取世界物品（现有 modelIndex 15 逻辑掉落实体），并纳入现有世界存档数据。
- 普通采集命中先记录请求数量与实际入包数量；若背包只能容纳部分奖励，剩余数量生成世界掉落，不再静默丢失。
- 资源节点耗尽时，最终 3–6 个额外奖励同样先尝试入包，剩余数量作为第二个世界掉落保留。
- 生成掉落实体被放在资源节点朝向玩家的一侧；在删除已耗尽节点、完成所有对原 `WorldProp&` 的访问后才追加到 `worldProps`，避免 vector 扩容使引用失效。
- 若世界实体达到上限、坐标非法或物品 ID 无效，记录 ERROR；不能声称溢出已被保留。
- Android workflow 的 CPU-only tree / harvesting 检查增加 `spawnWorldInventoryDrop` 与 `bonusRemainder` 静态回归断言。

### CI / APK 状态
- 前一版本源码与逻辑修复已通过 Run `52537740946`（#1554），并发布过 ARM64 APK；该 APK 不包含本节新增的采集奖励溢出修复。
- 源码提交触发的 Run `52538637733`（#1555）因后续 workflow 文件提交触发 concurrency 而取消；Run `52538658923`（#1556）因后续存档/拾取代码提交触发 concurrency 而取消；后续由 Run #1558 统一验证更新后的代码。
- 待当前 CI 成功后，重新检查 `android-latest` Release 的 APK SHA256 和大小；之前的 APK 校验值不能用于代表新版本。

### 下一步
1. 等待 Run `52538637733` 完成，检查采集 overflow 静态断言、JVM 测试、ARM64 编译、APK 校验与 Release 发布。
2. 继续检查背包拖放、丢弃、拾取的边界情况和世界存档往返一致性。
3. 当前仍无真机安装和游戏内交互验收证据。


## 30. 世界物品部分拾取与存档实体 ID 完整性（2026-12-29）

### 本次代码修改
文件：`app/src/main/cpp/reactor_native.cpp`
源码提交：`bcd21291eb31412f75c47021932495a290338e85`
回归检查工作流提交：`87e72640b5722725b90fbb05c2d9eb557c4bf6b5`

- 世界物品掉落（modelIndex 15）支持部分拾取：背包容量不足时先收取可容纳数量，更新掉落剩余量；剩余为零才删除实体。
- 世界掉落的 item ID 和剩余数量继续使用现有 `WorldProp.harvestHits` / `harvestHitsRequired` 字段，因此沿用现有世界存档序列化与恢复格式，无需改动 save schema 版本。
- 世界存档恢复新增 `seenPropIds`、`seenAnimalIds`、`seenDropIds`，拒绝同类别内重复 ID，避免重复实体 ID 导致渲染映射、拾取目标和存档恢复冲突。
- 恢复时拒绝已耗尽到 `UINT32_MAX` 的 ID 空间，避免计算 next ID 时回绕。
- workflow 静态回归检查新增：世界物品剩余量更新，以及 prop/animal/drop 三类实体 ID 唯一性检查。

### CI 状态
- Run `52538658923`（#1556）在存档/拾取修改提交后被 concurrency 取消；不能作为通过或失败。
- Run `52539153137`（#1557）也被随后的 workflow 测试文件提交取消。
- 当前最终验证 run：`52539177633`（#1558），触发 workflow 提交 `87e72640...`，包含源码提交 `bcd21291...`；截至本次记录为 `in_progress`；步骤 1–18 已完成，Android SDK 组件安装步骤 19 正在执行。存档唯一 ID、部分物品拾取、采集 overflow 等回归静态检查步骤 10–12 均已通过。
- 当前 `android-latest` APK 仍是前一已成功构建版本，尚不包含本节新增的部分拾取和存档 ID 检查；待 #1558 成功发布后再刷新 APK SHA256/大小记录。

### 下一步
1. 等待 Run `52539177633`，检查唯一 ID 静态断言、部分拾取检查、JVM 测试、ARM64 APK 构建、签名和 Release 发布。
2. 后续继续检查本地世界存档的真实往返恢复顺序、库存满载时的所有拾取事务，以及建筑和世界状态恢复的端到端一致性。
3. 生存消耗时间参数属于玩法平衡，不在没有用户目标时擅自改变。


## 31. 世界存档 uint32 实体计数器恢复修复（2026-12-29）

### 审计发现
- 检查了 `MainActivity.AudioBridge.savePersistentState/restorePersistentWorldState` 与 `FilamentGameView.loadGameScene` 的调用顺序。
- 当前启动顺序为：初始化 native 游戏状态 → 设置确定性 world seed 并生成逻辑实体 → 恢复建筑和世界快照；玩家生存/背包状态在 native 初始化后独立恢复。
- 世界快照只有在 `nativeWorldInitialized` 为真时才会生成；world save header 19 个 int、每类实体字段数与 Java 的 4-byte little-endian 编解码长度检查一致。
- 发现一个真实边界缺陷：实体 ID 计数器是 `uint32_t`，保存时写入 `jint`；旧恢复代码先对有符号 `jint` 做 `std::max(1, state[n])`，当计数器高位为 1（大于 INT32_MAX）时会被误判为负数并重置到 1，可能重复使用旧实体 ID。

### 本次修复
- C++ 源码提交：`0e7bd555a79ba38d4a2755a00d16fc5b4a7ec434`
- Android workflow 回归检查提交：`12bcf07a3e289ca7bebe705ed1ffade4d32dc578`
- 将三个保存的 next-ID 字段先按位转换为 `uint32_t`，再与最大已存在 ID + 1 取无符号最大值；不再经过有符号 `std::max(1, jint)`。
- 对接近 uint32 上限的实体 ID 和已耗尽的 next-ID 计数器进行拒绝，避免加一或后续分配回绕。
- workflow 的存档检查新增三个无符号字段转换与恢复表达式断言。

### CI
- 当前 run：`52540625715`（#1560），由 workflow 提交 `12bcf07a...` 触发，包含源码提交 `0e7bd555...`。
- 截至本次记录：`in_progress`，待检查存档回归步骤、JVM 测试、ARM64 编译、APK 内容/签名和 Release。
- Run #1558（`52539177633`）已确认 `completed / success`，其 APK 不包含本节新修复。

### 验证边界与后续
- 已核对代码调用顺序和序列化字段布局；本次尚未做设备上的真实退出/重启/读档往返测试。
- 下一步继续检查世界存档对无效字段、重复 ID、旧版本和 seed 不匹配的失败回退行为，并完成当前 CI。


## 32. 建筑存档 ID 完整性修复（2026-12-29）

### 审计发现与修复
- 检查 `nativeRestoreBuildingState` 后发现：建筑存档恢复原先只检查 ID 非零，没有检查重复 ID；并且 `nextBuiltPieceId=maxId+1` 在计数器接近 uint32 上限时可能回绕后重置为 1。
- C++ 源码提交：`6f6fd0aba0046eb2e8ea887656bc7d7a5908e845`
- Android workflow 回归断言提交：`df3c65799ad63254ed7367ab0079abc6e96d0f82`
- 恢复阶段新增 `seenBuildingIds`，重复建筑 ID 会拒绝整份建筑快照。
- 在 collider staging 和替换 live building set 之前，拒绝耗尽的建筑 ID 空间；next ID 使用无回绕的 `maxId+1u`。
- 保持现有建筑存档 schema v1–v4 兼容；没有更改文件格式或破坏已有合法存档。

### CI
- unsigned world entity ID 修复 run `52540625715`（#1560）因后续提交触发 concurrency 被取消。
- 建筑 ID 修改后的 Run `52541128333`（#1562）因随后增加世界掉落语义校验而被更新的工作流替代；不能作为最终验证结果。
- 当前应以包含最新 world-drop 校验的 workflow 提交 `2e7c69e1...` 所触发的新 run 为准；截至本次记录，GitHub 尚未返回该 commit 的 workflow run。
- 本轮没有新的 APK 可宣称已包含本节修复。

### 下一步
1. 确认包含建筑 ID 检查的 workflow run 已启动，并核对静态断言、ARM64 构建、签名和 Release。
2. 继续审计背包拖放命令队列和世界存档恢复失败时的原子性。
3. 真机重启/读档仍待设备验证。


## 33. 世界存档掉落物与采集进度语义校验（2026-12-29）

### 审计发现与修复
- 世界掉落实体复用 `WorldProp` 字段：`modelIndex==15`，`harvestHits` 保存稳定物品 ID，`harvestHitsRequired` 保存剩余堆叠数量。
- 旧恢复逻辑只检查这两个字段在 0–1000 范围内；损坏或旧版本异常快照可能恢复出无效物品 ID、超过物品堆叠上限的掉落，导致物品永远无法拾取。
- 资源节点的 `harvestHitsRequired` 代表耗尽所需次数，`harvestHits` 代表当前进度；旧校验没有排除已经耗尽却仍存在的资源节点。
- C++ 源码提交：`2347817387a332a70c2cedc8b5ebb2f30192cf0c`
- Android workflow 断言提交：`2e7c69e17fa8b870986f36ba6f4e7f5353011da0`
- 对 `modelIndex==15` 的存档记录新增物品 ID 有效性、数量大于零及不超过对应堆叠上限的检查。
- 对可采集资源节点新增耗尽进度检查；已耗尽但仍留在实体列表中的节点会使该快照整体拒绝，避免读档后出现重复/不可预测资源状态。
- 恢复仍采用 staging vectors，所有验证通过后才 swap 进 live world；校验失败不会覆盖当前生成的确定性世界。

### CI
- 当前最终验证 Run `52541580407`（#1564），由 workflow 提交 `2e7c69e1...` 触发，包含源码提交 `23478173...`、建筑 ID 检查 `6f6fd0ab...` 和 unsigned ID 修复 `0e7bd555...`；截至本次记录为 `in_progress`；步骤 1–19 已完成（包含最新存档语义/实体 ID 静态断言），Gradle setup 步骤 20 正在执行。
- 之前 Run #1558 成功发布的 APK 不包含本节修复。

### 下一步
1. 确认最新 run，检查静态存档断言、JVM tests、ARM64 编译、APK 签名和 Release。
2. 继续审计 inventory command queue 的时序与满载/掉落行为；目前 UI 在 ACTION_CANCEL 时会清理拖动状态，原生端按模拟 tick 顺序重新验证命令源格。
3. 真机重启读档、满背包拾取和建筑碰撞恢复仍待设备实测。


## 34. 加载中断时防止覆盖旧存档（2026-12-29）

### 审计发现
- Filament 初始化会先把 native player state / building list 重置为默认空状态，随后才恢复 SharedPreferences 中的玩家状态；世界生成后才恢复建筑和世界快照。
- 若用户在 loading 阶段切后台/触发 `onPause`，旧的保存路径可能在恢复旧存档之前读取这些默认状态，并把空建筑列表/默认玩家数据提交到 SharedPreferences，覆盖此前有效存档。
- 世界实体快照已有 `nativeWorldInitialized` guard，但建筑快照此前没有，因此尤其可能造成旧建筑数据丢失。

### 本次修复
- C++ 源码提交：`28579fc4d27cb222e34dedf586581314b4551d9d`：`nativeGetBuildingState()` 在世界尚未初始化时返回 null；Java 收到 null 时保留原有 `building_state_v1`。
- Java 玩家状态提交：`fe2f1c1ca05a130318f8d6026e23f03eab36ba19`：新增 `persistentStateReady`；只有玩家存档恢复成功或确认不存在旧存档后，才允许周期/生命周期保存。损坏或校验失败的旧玩家存档不会被默认状态静默覆盖。
- 进一步发现世界 seed 初始化与 `restorePersistentWorldState()` 之间也存在一个可被主线程 `onPause` 插入的时间窗。Java 世界状态提交：`256cc86d2fddc3360d52d951b561bdab6e6595a8`：新增 `persistentWorldReady`；建筑/世界快照只在旧建筑与世界存档均已恢复成功，或确认都不存在后才允许写入。无效旧快照保留，不会被刚生成的默认世界覆盖。
- 重新初始化保护补充：Java 提交 `bb3c72ad20a5c0f3272a8bd00bf9dba32a196fd3` 在每次 native 初始化前显式重置 player/world readiness，避免同一 Activity 重进游戏时沿用上一次的 ready 标志；workflow 提交 `fe0f9d204ed4e7030408e308311c5ffc2c8afd0b` 检查重置调用顺序。
- workflow 回归断言提交：`551bb6b8a5185804214853aa413c98bec90a8c56`、`facccad8175a534e564373ca5a3e0d02c1458aa0` 与 `fe0f9d204ed4e7030408e308311c5ffc2c8afd0b`：检查建筑快照 native 初始化 guard、玩家/world readiness gate、restore-finally 状态提交和每次初始化前重置。
- 新逻辑只推迟不安全保存，不更改存档 schema。

### CI
- Run #1564（`52541580407`）、#1567（`52542367238`）和 #1569（`52542652605`）均因后续 save lifecycle 修改触发 concurrency 而取消；不是代码测试失败。
- 最终验证 Run `52543128241`（#1571）已于 2026-12-29 完成，结果 `completed / success`；head/workflow 提交 `fe0f9d204ed4e7030408e308311c5ffc2c8afd0b`，包含 Java 重复初始化 readiness reset `bb3c72ad...` 及此前全部存档修复。步骤 1–30 全部成功，包括 JVM tests、无损 PNG、ARM64 构建、资源下载/校验、APK 内容与签名、Release 发布。
- 之前 Run #1558 的 APK 不含本节修改。

### 补充核验
- 检查了 `FilamentGameView.onPause()` 和 `savePersistentState()`：暂停与保存任务按顺序投递到同一 renderHandler，保存通过 CountDownLatch 等待 render thread 完成；周期保存也在 render thread 内执行。因此正常路径下 native snapshot 不会与模拟 tick 并发读取。
- readiness gate 仍保留，覆盖 Activity 尚未完成初始化、重复初始化和世界恢复失败等生命周期边界。

### 下一步
1. 确认新 Android CI 启动并完成 JVM tests、ARM64 build、签名和 Release。
2. 继续审计加载中断/后台恢复、世界快照失败回退、建筑和世界状态一致性。
3. 设备端反复启动/后台/强制结束后读档仍需要真机验证。


## 35. 保存生命周期修复 ARM64 APK 发布（2026-12-29）

### 最终 CI
- Run #1571 / Run ID：`52543128241`
- 状态：`completed / success`
- Head SHA：`fe0f9d204ed4e7030408e308311c5ffc2c8afd0b`
- 所有 30 个工作步骤成功，包括 JVM unit tests、无损 PNG 逐像素验证、ARM64 Debug APK 构建、外部资源下载与 SHA-256 端到端测试、APK 内容/ARM64/R8 检查、签名和 Release 发布。

### 已核验 Release
- Tag：`android-latest`
- Release 目标提交：`fe0f9d204ed4e7030408e308311c5ffc2c8afd0b`（与 run head SHA 一致）
- APK：`ReactorNativeFPS-Android-ARM64-Debug.apk`
- 下载：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- 文件大小：19,517,346 bytes
- GitHub Release API digest：`sha256:952202d82eac467f3e7f6ff34c03e5a78712f60ccc3e6367c4f105dc9a9fe793`
- 伴随 `.sha256` 文件已发布。
- Release 还保留前期 `ReactorNativeFPS-Filament-Assets.tar.gz` 资产；本轮发布成功更新的是原始 ARM64 APK 与其校验文件。

### 验证边界
- CI 编译、签名、APK 检查和 Release 资产已成功。
- 未在用户 Android 设备上安装或实测。存档生命周期修复仍需真机反复测试：加载中返回/后台、暂停后恢复、强制结束重启、建筑和资源掉落恢复。


## 36. GLB 暂停模式下世界实体可见性与碰撞边界（2026-12-29）

### 当前源码事实
- `setGameplayFallbackPropModelInfo()` 为没有导入几何的道具提供逻辑边界、地面锚点、交互尺寸，并将 `ready=true`；因此世界资源/容器仍可生成，`findTargetProp()` 可使用逻辑 bounds 进行目标检测，采集/开箱逻辑不依赖 GLB 扫描。
- 但 `drawWorldProps()` 明确跳过 `!hasImportedGeometry`；`rebuildJoltWorld()` 也跳过 `!hasImportedGeometry`。在 `ENABLE_IMPORTED_GLTF_MODELS=false` 下，fallback-only 世界道具会逻辑生成/可被射线目标检测，但不会被渲染，也没有对应 Jolt 静态碰撞体。
- 这是当前“暂停导入模型”模式的明确限制；不能把它描述成世界道具已可见或拥有完整物理阻挡。它不影响本轮存档/背包逻辑的源码检查，但会限制真机玩法验收。

### 后续处理原则
- 继续保持 GLB 导入关闭；不恢复下载、扫描或导入流程。
- 若后续要在无 GLB 模式下进行可玩的场景验收，应单独设计程序化可见代理和逻辑碰撞代理，使 render/collider 不再依赖 imported geometry 标志；这属于独立的可见性/碰撞方案，不在本轮擅自接入。


## 26. Heightmap Level Generator integration (2026-12-29)
- User requested applying the previously selected Heightmap Level Generator to ReactorNativeFPS.
- Upstream: https://github.com/m-w-marker/heightmap-level-generator (MIT); it is a WebGPU browser authoring/export tool, not an Android runtime dependency.
- It exports 16-bit heightmaps, splatmaps, road/town/water masks, water levels, color maps, layout JSON and GLB. Runtime GLB import remains paused.
- Verified current code: world_terrain_generator.cpp/.h is compiled but is not wired into landscape.cpp; landscape.cpp still builds a fixed 129x129 mesh over [-100,100] using legacy terrain(), and landscapeHeight()/collision samples that same legacy function. Filament receives the existing mesh via Java migration.
- No Heightmap Level Generator export files currently exist in the target branch. Thus no map is yet applied and no integration success should be claimed.
- Added docs/HEIGHTMAP_GENERATOR_INTEGRATION.md describing the export contract, metadata/coordinate handling, canonical shared height sampling, save compatibility and acceptance tests.
- Next implementation: import validated 16-bit heightmap + metadata + masks/layout; make one canonical terrain source drive mesh, player/building/vegetation/animal queries and Jolt collision. Preserve seeded procedural fallback, world save source hash/version, and keep GLB loading disabled.
- Generator's upstream browser UI documents WebGPU and desktop Chrome/Edge-class support. User operates from Android without a computer, so generating the initial map may require an exported map artifact from a compatible WebGPU environment; do not fabricate one or claim generation occurred.


## 37. 背包操作队列拒绝时保留选择状态（2026-12-29）

### 审计发现与修复
- 审计了背包触摸事件：ACTION_CANCEL 会清除拖动状态；拖出背包面板会排队丢弃整叠物品；格子移动由模拟 tick 消费命令，并在执行时重新验证源格；合并、交换、拆分均由原生库存函数处理。
- 发现 UI 忽略 `nativeQueueInventoryMove/Drop/Split` 的 boolean 返回值：命令队列满或源格已变化导致命令拒绝时，UI 仍清除选中状态，让玩家误以为操作已提交。
- Java 源码提交：`ee043fbdd69dfa8b2aa25b08554f84fec8a26904`
- Android workflow 回归断言提交：`7e28def4846a39052cd2eb835b539d619423d0da`
- 拖动移动/丢弃只有在命令成功入队时才清除选择；队列拒绝时保留源格选择/高亮。
- 点击移动和拆分同样只有成功入队才清除选择；拆分条件不满足时保留选中物品。
- 不增加 Toast，不改变背包事务或物品数量语义。

### CI / APK
- 上一个已成功发布 APK 是 Run #1571（`52543128241`），不包含本节背包 UI 选择状态修复。
- Run #1572（`52544854426`）和 #1573（`52544897880`）因后续 push/concurrency 取消；不是测试失败。
- 最终验证 Run #1574（`52544908013`）已于 2026-12-29 完成，结果 `completed / success`；head SHA `0d619dc861465864304a6318014dcef2e4888803`，包含本节 UI 源码提交 `ee043fbd...` 和 workflow 断言 `7e28def4...`。步骤 1–30 全部成功，包括 JVM tests、无损 PNG、ARM64 构建、外部资源下载/校验、APK 内容与签名检查和 Release 发布。

### 后续
1. 检查新 CI 的背包 UI 断言、JVM tests、ARM64 build 和 Release。
2. 设备实测背包满载、命令队列拒绝、拖放和拆分仍待真机。


## 38. Heightmap Level Generator 工具集成契约文档（2026-12-29）

### 已提交文档
- 文件：`docs/HEIGHTMAP_GENERATOR_INTEGRATION.md`
- 提交：`0d619dc861465864304a6318014dcef2e4888803`
- 选定上游：`m-w-marker/heightmap-level-generator`，MIT；定位为地形作者工具/导出器，不是 Android 游戏运行时依赖。
- 文档约定输入包括 16-bit 灰度高度图或 .r16、metadata、splatmap/masks、道路/城镇/河湖 layout JSON；明确禁止在 GLB 导入暂停期间把导出的 GLB 加入运行时。
- 规定引擎侧必须使用同一个双线性采样函数，统一 Filament 地形网格、玩家地面高度、建筑放置、植被、动物导航和 Jolt 高度场；保存必须记录源文件 hash 和 generator 版本。
- 文档列出导入校验、坐标/行序、同 seed 确定性、碰撞/渲染采样一致性等验收标准。

### 当前真实集成状态（未完成）
- `world_terrain_generator.cpp/.h` 已编入 native target，但目前只提供 seeded FastNoiseLite 高度采样，尚未接入 `landscape.cpp`。
- `landscape.cpp` 仍使用固定 129×129、-100..100 米的旧 `terrain()` 生成网格；`landscapeHeight()` 和 `landscapeCopyCollisionHeights()` 仍采样旧地形。
- 当前分支尚无该上游工具导出的 heightmap、metadata、masks 或 layout；没有地图实际应用。
- 不得声称 Heightmap Level Generator 已完成运行时集成，也不得在用户未决定前替换当前程序化地形。
- 这份文档提交触发 Run #1574；该 run 也包含背包队列拒绝时保留选择状态的修复。

### 后续
- 先完成当前 Run #1574 和 APK 发布。
- 如果后续要实际接入高度图，按该文档逐步实现和验证；保留现有程序化地形作为确定性 fallback，不改动 GLB 导入暂停决定。


## 39. 背包队列反馈修复 ARM64 APK 发布（2026-12-29）

### 最终 CI
- Run #1574 / Run ID：`52544908013`
- 状态：`completed / success`
- Head SHA：`0d619dc861465864304a6318014dcef2e4888803`
- 所有 30 个工作步骤成功，包括背包 UI 回归断言、JVM tests、无损 PNG、ARM64 build、外部资源下载/校验、APK 内容与签名检查、Release 发布。

### 已核验 Release
- Tag：`android-latest`
- Release 目标提交：`0d619dc861465864304a6318014dcef2e4888803`（与 run head SHA 一致）
- APK：`ReactorNativeFPS-Android-ARM64-Debug.apk`
- 下载：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- 文件大小：19,517,343 bytes
- GitHub Release API digest：`sha256:30b7832386ceaa0b77764fad0f13d700a5717617dd6cbcdec119ceedaa759f08`
- 伴随 `.sha256` 文件已发布。
- 本版包含背包队列拒绝时保留源格选择状态的 Java UI 修复；同时包含前述存档 ID、掉落物校验、玩家/世界存档 readiness gate 等全部代码修复。
- Release 保留已有 Filament Assets tar.gz；本轮更新的是原始 ARM64 APK 与校验文件。

### 验证边界
- CI build、签名、APK 检查和 Release 均成功。
- 尚未在用户 Android 设备上安装或实测；尤其背包拖放/拆分/队列拒绝、加载中断与重启读档、资源掉落及建筑恢复仍待真机验收。


## 40. 开放世界荒野地形范围更正（2026-12-29）
- 用户明确：ReactorNativeFPS 是开放世界生存游戏，不存在城镇。
- 第38节中提及城镇/城市道路布局的描述仅是上游工具通用导出格式，不属于本项目需求；以本节和更新后的 `docs/HEIGHTMAP_GENERATOR_INTEGRATION.md` 为准。
- 本项目地形只围绕自然荒野：山地、丘陵、平原、森林、海岸、沙滩、河流、湖泊、岩石地貌，以及自然资源和野生动物分布。
- 不生成城镇、城市、定居点网格、城镇遮罩或城市道路网。当前也不默认添加人工道路；若未来提出少量荒野小径/遗迹，需另行确认。
- 已更新接入文档，忽略 town masks 和 urban road layouts；不改动游戏代码、资源或 GLB 暂停决定。


## 41. 2026-12-29 — First-stage cinematic rendering integration attempt

- Active renderer verified: the unified gameplay scene uses `FilamentGameView.java` (Filament 1.75.0 / OpenGL). The old GLES renderer/terrain shader in `landscape.cpp` is not the active unified Filament game path; do not treat edits there as gameplay renderer integration.
- Existing terrain rendering already consumes base-color, tangent-space normal, ARM metallic/roughness/occlusion textures and procedural vertex-color variation. Existing scene setup already includes HDRI IBL, ambient occlusion, directional sun shadow maps, bloom and a transient muzzle point light.
- Implemented in `FilamentGameView.java` commit `dfdc0ffd8a923da4712f4ff1a1edc452ecab7b50`: native ACES tone mapper; GTAO with bent normals and higher-quality filtering; PCSS soft-shadow mode with bounded penumbra search; 1.1-degree sun angular radius; Filament height/distance fog with IBL-tinted in-scattering.
- Added `docs/RENDERING_EFFECTS_INTEGRATION.md` in commit `11e11f0424a3bba5a28f15878da5106d88d6b49c`, documenting active renderer and precise implementation boundaries.
- Not claimed complete: full volumetric ray-marched fog; vegetation subsurface scattering; planar water reflections; underwater caustics; Fresnel water rim; general emissive light bounce. There is currently no water surface geometry/material or reflection render target. Screen-space reflection would not be equivalent to planar reflection.
- Validation: GitHub Actions workflow-runs query for the renderer code commit returned zero runs. No Android build result, shader runtime result, frame-time measurement or device visual verification is available yet. Do not describe this integration as build-passing or device-verified.
- Next work: obtain a real CI build result or trigger the configured Android workflow; fix compile/runtime issues; then implement water surface/reflection/caustics and foliage subsurface materials as separate render features, with mobile GPU cost measured.


## 42. Filament runtime assets move to loopback resource delivery (2026-12-30)

### Implemented on stable/reactor-nativefps-baseline
- App `LocalAssetSource` now classifies `filament/materials/` and `filament/ibl/` as external resources. The three `.filamat` materials and two runtime IBL KTX files are no longer read from APK assets; existing `FilamentGameView.readAsset()` calls now resolve them through the same manifest, download, size, SHA-256 verification and private cache path as other external assets.
- Termux resource server and manifest namespace now allow `filament/materials/` and `filament/ibl/`.
- `prepare_local_assets.py` stages generated outputs from `app/build/generated/externalRuntimeAssets/filament/{materials,ibl}` into the Termux resource root when present. Existing Download sources remain untouched; destination conflicts are not overwritten.
- `termux_resource_smoke_test.py` now requires and SHA-256 verifies the three material binaries and two IBL KTX resources.
- APK asset allowlist now embeds only the three starter equipment models. Filament outputs remain generated by the pinned Filament 1.75.0 build tools but are excluded from APK assets.
- Android workflow now packages the generated `filament/` directory as `ReactorNativeFPS-ExternalRuntimeAssets.zip` and publishes it alongside the raw APK. Extract the archive so that `filament/materials/` and `filament/ibl/` are direct children of `~/ReactorNativeFPS-Assets/`, then start the Termux loopback server.

### Validation status
- Source changes committed in a sequence ending at commit `c0f04e4f04a26cc2702209b4241a374d79f752df` (followed by an APK allowlist alignment commit; query branch HEAD for the final SHA).
- No GitHub Actions result has yet been checked for these commits. Do not claim CI/build/release success until the new workflow completes.
- User's current checkout has no root `gradlew`; CI uses installed Gradle 8.11.1. Do not instruct the user to run `./gradlew` in this checkout.
- Runtime test on the user's phone remains pending. Existing server may still be serving a pre-change asset root; after the CI release, install the new APK and extract the published external asset ZIP into the server root before testing.

### Next steps
1. Verify the final workflow source, especially both APK asset allowlists and the external pack ZIP creation/release entries.
2. Check Actions run triggered by this commit; repair any actual failures and rerun until green.
3. Only after a successful release, provide the user the new APK and external asset ZIP, then guide a concise Termux smoke test against `127.0.0.1:8080`.
4. Confirm the Android app actually downloads and caches the five Filament assets on-device; CI loopback tests alone do not prove device runtime behavior.


## 43. Loopback server scope correction: GLB models and image textures only (2026-12-30)

- User explicitly confirmed the resource boundary: the Termux loopback server may provide only GLB model files and image texture files. It must not serve audio, VFX, Filament material binaries, IBL/KTX, HDR, `.gltf`, `.bin`, or any other runtime resource.
- All non-GLB/non-texture runtime resources must be packaged inside the APK. This includes audio, VFX images/effects, Filament `.filamat` materials, generated IBL KTX files, HDR source data, license/support files, and non-GLB model dependencies such as `.gltf`/`.bin`. The three bootstrap GLBs remain packaged as an intentional startup exception; other GLB files and image textures are delivered by the loopback server.
- The app-side external-path classifier, Termux server request filter, generated manifest, preparation script and smoke test must enforce the same extension allowlist: `.glb`, `.png`, `.jpg`, `.jpeg`, `.webp`, `.tif`, `.tiff`, under the model/environment/texture namespaces. The manifest must never advertise unsupported extensions or audio/VFX/Filament namespaces.
- Remove the generated Filament external runtime ZIP from CI and GitHub Release. Filament materials/IBL are built by the existing pinned Filament 1.75.0 tooling and included in the APK alongside other non-GLB/non-texture runtime files.
- Section 42 above records the superseded implementation attempt and must not be followed where it conflicts with this correction.
- Validation required: run the Python syntax checks, policy-parity assertions, Android ARM64 build, APK asset-content comparison, loopback manifest/download SHA-256 test, APK signing and Release publication. Do not claim any of these passed until the current CI run reports success; device runtime verification remains separate.
- No model whitelist or asset-source files are to be deleted or renamed as part of this policy correction.


## 44. Remove obsolete Filament runtime archives from the existing Release (2026-12-30)

- The existing `android-latest` Release was found to still contain legacy `ReactorNativeFPS-Filament-Assets.tar.gz` and its checksum. These files are obsolete under the corrected policy because Filament materials/IBL are now APK-packaged resources.
- The Android workflow now deletes those legacy archives (and any previously uploaded `ReactorNativeFPS-ExternalRuntimeAssets.zip`) from the existing Release before publishing the corrected APK. The Release should expose only the APK and its SHA-256 checksum after a successful run.
- This cleanup does not delete repository source assets or any GLB/texture content.


## 45. Route non-GLB/non-texture reads to APK assets (2026-12-30)

- Follow-up code-path audit found that changing the external classifier alone was insufficient: `LocalAssetSource.read()` previously rejected any path outside the external namespace unless it was one of the three starter GLBs.
- Corrected the provider so every safe path not classified as external is read through Android's packaged AssetManager. Only approved GLB/image-texture paths (excluding the three packaged starter GLBs) use the loopback manifest/download/cache path.
- This ensures audio, VFX, Filament materials/IBL, HDR and non-GLB model dependencies can actually be read from APK assets instead of being blocked by the old security guard.
- CI policy-parity assertion now checks the packaged fallback branch. Build and runtime validation are still pending; do not claim success before the current Actions run completes.


## 46. APK packaging excludes META-INF/androidx (2026-12-30)

- User requested removal of `/META-INF/androidx/` from the APK.
- `app/build.gradle` now excludes `/META-INF/androidx/**` through Android resource packaging rules.
- Android CI now inspects the built APK ZIP entry list and fails if any entry starts with `META-INF/androidx/`.
- This change is limited to packaged metadata; it does not change game assets, the GLB/texture loopback policy, or runtime dependencies.
- CI/build/release status for this change must be verified from the new workflow run; do not claim the path is absent from a published APK until the check passes.


## 47. 全部 GLB 模型改由 Termux 下载服务器提供（2026-12-30）

- 用户明确要求：模型从 APK 中全部移除，改由已有 Termux loopback 下载服务器提供；不再保留 AK47、石斧、石镐三个“启动模型”内置例外。
- 根因：`app/build.gradle` 的 `prepareBootstrapAssets` 除复制非 GLB/贴图资源外，还从 `assets/model-pack/` 无条件复制 AK47、石斧、石镐到 APK；`LocalAssetSource` 又通过 `isPackagedRuntimeAssetPath()` 将这三条路径排除在外部下载分类之外。与此同时，资源准备脚本的 `MODEL_PACK` 未将这三个启动模型加入服务器映射，导致不能只删 APK 拷贝而不补服务器准备逻辑。
- 修复：移除三个 starter GLB 的 Gradle APK 拷贝；同步清除单元测试中引用已删除的旧 `isPackagedRuntimeAssetPath()` 方法的两条 Filament 断言，避免测试源码编译失败；删除客户端内置模型例外，使三个路径与其他 GLB 一样走 manifest、下载、大小/SHA-256 校验和缓存；将三个 model-pack 源文件加入 `prepare_local_assets.py` 的 `MODEL_PACK` 与必需资源清单；将 Termux smoke test 纳入三个模型的必需下载/校验；CI 检查拒绝任何 `models/`、`environment/`、`textures/` 命名空间内 GLB/图片贴图进入 APK。
- 服务器仍只允许 GLB 和图片贴图扩展名；音频、VFX、Filament、HDR 等非模型/非贴图资源继续内置 APK。模型源文件保留在仓库与 Download，不删除、不重命名。
- 本节改动尚待 CI 验证 JVM 测试、资源准备 dry-run、Termux manifest/SHA-256 下载测试、APK 精确资源检查、ARM64 构建、签名与 Release。未完成前不得声称 APK 已实际不含模型，也不得声称手机端服务器已有三个 starter 模型。


## 48. 禁用模型加载器与模型下载功能，保留实现（2026-12-30）

- 用户明确纠正此前“模型全部转由 Termux 下载服务器提供”的执行方向：当前不是要让游戏从服务器继续下载模型，而是要**禁用模型加载器和模型下载功能**。
- 禁用范围包括运行时模型资源请求、服务器 manifest/下载请求、模型文件下载、下载完整性/SHA-256 校验流程，以及后续模型加载/实例化入口。不得仅从 APK 移除模型后仍由游戏自动下载。
- 这是功能停用，不是代码/资产删除：保留模型加载器、下载器、资源映射、服务器脚本、模型文件和相关配置，不做删除、清理或重构性移除；未来需要时可重新启用。
- 当前开发目标转为完善玩法逻辑及其他游戏功能。除非用户重新明确要求，否则暂停模型加载/下载链路的实现、接入和验证工作。
- 本节是对第47节“GLB 模型改由 Termux 下载服务器提供”运行时行为的明确新决策：第47节仅作为历史变更记录，不再代表当前目标。保留其代码变更现状，但应在后续功能开发中以本节的禁用要求为准。
- 本次只更新项目规则文档；尚未修改模型加载器/下载器的运行时启用状态。后续需要单独审计真实调用链并以最小改动禁用入口，确认无后台请求及模型加载，同时保留原代码。不得声称功能已在代码中禁用，直到完成该项审计与验证。


## 49. 核心玩法与无限地形生成器源码审计（2026-12-30）

审计基准：目标分支 `stable/reactor-nativefps-baseline`，HEAD `14b8343dc097691794b4243f1a412cc432a94a49`。本轮为 GitHub 源码静态审计；未修改游戏源码，未运行 Android/Native 测试，未进行真机验证。

### 核心玩法现状（以当前源码为准）
- 玩家控制：Jolt `CharacterVirtual`、跳跃/蹲伏及第一/第三人称路径已存在；但 `physics_world.cpp` 仍将角色 X/Z 坐标 clamp 到单张 HeightField 的边界，尚不能跨越有限地图边缘。
- 战斗/武器：原生代码已有射击、弹药/换弹、后坐力、近战工具挥动及建筑伤害入口；尚未形成完整的武器拾取/装备、命中判定、敌人受击死亡、掉落与持久化闭环。需要继续按当前源码逐项核对，不能把 HUD/按钮入口视为完整系统。
- 采集/背包：资源节点多次命中、耗尽移除、物品 ID/数量背包及命令队列存在。当前 `MainActivity.HudView` 已有拖动状态、目标格移动及拖出面板调用 `filamentQueueInventoryDrop()` 的代码；这覆盖早期文档中“没有拖拽”的旧描述，但世界掉落物模型目前依赖模型索引/模型实例路径，而模型加载器和下载功能已被用户要求停用，需后续检查是否有不依赖模型加载的逻辑占位/拾取路径。
- 生存：生命、饥饿、口渴及消耗/伤害逻辑已有；体温、辐射、耐力等扩展系统尚未见完整闭环。
- 建造：当前 JNI 放置流程以 `building_system` 为主，包含地基/墙 socket、地形高差/坡度、重叠/支撑判定与碰撞；`building_world` 更丰富的升级/维修/序列化域模块虽编译存在，但不能据此认定已接入游戏完整流程。
- 动物：已有简单游荡/逃跑/追击/攻击和导航接线；未发现完整敌对人类 NPC、复杂感知/掩体战术 AI。
- 存档：存在玩家、世界物件、采集状态、容器开启、动物/掉落及建筑相关持久化路径；尚不能证明完整世界差分、多个存档槽、迁移/损坏恢复覆盖。
- 重要交叉依赖：停用模型加载器/下载器后，必须确保玩法逻辑仍可独立运行；不能因视觉模型缺失而关闭物品 ID、采集、背包、建造、碰撞、存档等游戏状态系统。

### 无限地形生成器：明确结论
**当前没有实现无限世界。运行时仍是约 200m × 200m 的单块有限地形。**
- `landscape.cpp`：`GRID=129`，顶点覆盖 X/Z -100m 至 +100m；一个 VAO/VBO/EBO 和一次地形 draw；`landscapeHeight()`、网格导出和碰撞采样仍针对这张固定网格。
- `physics_world.cpp`：`physicsWorldSetTerrain()` 只创建一个 Jolt `HeightFieldShape`；玩家移动后仍 clamp 到 `gTerrainMinX/Z` 与 `gTerrainMaxX/Z`。没有按 chunk 管理的碰撞 handle、加载/卸载生命周期。
- `world_terrain_generator.h/.cpp`：FastNoiseLite 1.1.1 已加入 CMake，提供 seed + 世界坐标 `sampleHeight(double,double)` 的独立高度采样器，含大陆/丘陵/山脊/细节噪声；但没有调用者将其接入 `landscapeHeight()`、地形网格、Jolt 碰撞或存档。
- 精度风险：`sampleHeight(double,double)` 将 double 坐标传入 FastNoiseLite 的 `GetNoise`（float 参数），在很大绝对坐标上会发生 float 精度损失，地形细节可能量化/重复；真正无限世界应采用区块局部坐标 + 稳定整数区块坐标/原点偏移等精度策略，并测试远距离坐标。
- 未发现 `ChunkManager`、chunk 状态机/队列、异步生成与过期任务 epoch、CPU/GPU 缓存驱逐、视锥剔除、LOD/边缘拼接、区块碰撞添加移除、区块导航 tile 管理或区块差分存档实现。
- `generateWorldProps(seed)` 仍在固定的手工坐标区域生成世界物件；不是基于全局 chunk 坐标和 feature ID 的确定性按区块生成。跨区块重复生成/卸载重入/资源破坏状态一致性尚未实现。
- 仓库当前存在 `rocky_terrain_02` 与 `snow_02` 贴图资源，但它们不等于无限地形生成或运行时区块系统。
- 当前树木/世界物件有一定空间剔除代码，但不等于地形 chunk streaming 或完整 LOD。

### 缺少的验证
- `world_terrain_generator` 当前未发现专属测试文件；尚无固定 seed、负坐标、相邻 chunk 共享边、不同 seed、远距离精度及跨编译器稳定性测试。
- 没有 Android ARM64 地形生成基准、长距离连续移动测试、区块加载/卸载内存稳定性测试、跨区块 Jolt 碰撞测试或存档往返测试。
- 当前最新可见 Android CI #1591（run ID `52565203699`）对应提交 `36a53732c1f44e2475a0a636bd6783ca73e35acc`，仍为 `in_progress`；它不是无限地形验收，也不能证明本审计所列功能通过。

### 后续优先顺序（不立即改代码）
1. 先明确玩法系统与模型呈现解耦：模型加载/下载保持禁用，但逻辑物品、碰撞、采集、背包、建造和存档继续有效。
2. 补齐并验证核心玩法闭环：装备/武器状态、真实命中与伤害、敌人死亡掉落、容器双向库存、制作材料经济、建造消耗/领地、世界存档版本迁移。
3. 无限地形先做纯 CPU 生成器测试和坐标精度修正，再建立 Chunk Manager；之后按顺序接 Filament 地形渲染、Jolt chunk collider、植被/资源确定性分布、导航与区块差分存档。
4. 最后进行 Android ARM64 生成/内存/帧时间基准与长距离跨区块真机验收。不得把独立高度函数或 CI 编译通过描述成无限世界完成。



## 50. 模型加载/下载功能停用的调用链修复（2026-12-30）

- 用户确认当前目标是禁用模型加载器与模型下载功能，不删除加载器、下载器、资源文件、映射或服务器实现；开发重心仍为玩法和其他系统。
- 审计发现 `FilamentGameView.ENABLE_IMPORTED_GLTF_MODELS=false` 已经包住世界道具扫描/实例化、动物模型、石斧/石镐、AK47 与作弊掉落模型的 GLB 读取/创建路径；这些代码保留，不删除。
- 但原 `LocalAssetSource.read()` 仍允许任意 `models/` 路径走 manifest + HTTP 下载 + SHA-256 校验；未来调用或漏网调用可能重新下载模型。已增加中央硬门禁 `ENABLE_MODEL_ASSET_LOADING=false` 与 `isModelAssetPath()`，在 `read()` 入口拒绝 `models/` 命名空间及 `.glb/.gltf/.vrm/.vrma` 文件；manifest 解析也跳过模型条目。下载器、manifest、校验和资源脚本均保留以便未来恢复。
- `LocalAssetSourceTest` 增加模型停用开关、模型路径识别、模型相关 `.bin` 缓冲区阻断，以及地形/普通贴图仍可用的断言。原外部资源分类器仍保留 GLB/贴图识别能力，便于未来恢复；当前中央门禁阻止模型读取。
- 贴图、Filament 材质/IBL、VFX 等非模型资源路径保持原行为；Termux manifest 请求仍服务于外置贴图资源，不等于下载模型文件。模型文件本身不得产生 HTTP GET、缓存写入或 SHA-256 下载校验。
- 本轮提交：`4d7c2239b2e74ac7da9e4087c394e905f3710146`（`LocalAssetSource.java`）；`43397837a9c37f6119a9294d59a9e4af738f7ecc`（`LocalAssetSourceTest.java`）。本节文档更新为独立提交。
- 追加策略函数 `isModelAssetReadAllowed()` 并在 `read()` 入口实际使用；单元测试现在直接断言 GLB、GLTF、模型目录内 `.bin` 读取被拒绝，同时普通地形贴图和建筑贴图仍被允许。追加提交：`a1b6a1105d7a2bd62ad09819df5a667c5d797319`、`eb01c74f28c5ab4b849c23fc19dc98127f15a2e8`。

- 尚未运行 JVM/Android CI，也未进行网络抓包或真机验证；不得宣称运行时已通过测试。后续 CI 需确认测试、ARM64 构建成功；如需证明没有模型网络请求，应通过专门的调用路径测试/日志或设备网络验证。


---

## 12. Luanti 地形生成系统源码审计（2026-12-30）

### 12.1 审计范围与统计口径

- 上游仓库：`luanti-org/luanti`，分支 `master`；本次通过 GitHub 当前文件内容逐个读取，源码可能随上游提交继续变化。
- 核心目录 `src/mapgen/`：16 个 C++ 实现文件 + 16 个头文件，共 32 个文件。按逐行粗略排除空行和独立注释行统计，约 **8,327 行代码**；仅统计 .cpp 为约 6,893 行，头文件约 1,434 行。
- 另选 14 个支撑文件（`noise.cpp/.h`、`emerge.cpp/.h`、`map.cpp/.h`、`servermap.cpp/.h`、`voxel.cpp/.h`、`voxelalgorithms.cpp/.h`、`mapblock.cpp/.h`），合计约 **5,953 行代码**。
- 本次选取的 46 个文件合计约 **14,280 行非空、非独立注释代码行**。这不是 Luanti 全部世界系统的 LOC，也不包括数据库后端、游戏/mod Lua 内容、客户端网格生成、光照、环境实体等其他模块。统计方法是轻量文本扫描，不等同于 cloc 的完整 C/C++ 语法解析。
- 上次只统计三个文件所得的 1,917 LOC 只是局部子集，不能代表 Luanti 地形生成系统；以后引用时应以本次 32 文件核心目录统计为准，并注明口径。

### 12.2 核心目录模块职责

- `mapgen.cpp/.h`：地图生成器基类、生成器注册/创建、chunk/mapblock 生成通用流程、地表/生物群系/洞穴等通用阶段。
- `mapgen_v5/v6/v7.cpp`、`mapgen_carpathian.cpp`、`mapgen_valleys.cpp`、`mapgen_flat.cpp`、`mapgen_fractal.cpp`、`mapgen_singlenode.cpp`：多种可切换地形算法；不是一个噪声函数，而是多套地貌生成策略。
- `mg_biome.cpp`：生物群系定义、注册、选择与环境参数。
- `cavegen.cpp`、`dungeongen.cpp`：洞穴/大型洞穴与地下结构。
- `mg_ore.cpp`：矿脉/矿物分布。
- `mg_decoration.cpp`、`mg_schematic.cpp`、`treegen.cpp`：地表装饰、结构模板和树木生成。
- `noise.cpp/.h`：跨地形算法使用的噪声实现。
- `emerge.cpp/.h`：区块生成任务调度/worker 与区块生成请求链路。
- `map.cpp/.h`、`servermap.cpp/.h`、`mapblock.cpp/.h`、`voxel.cpp/.h`、`voxelalgorithms.cpp/.h`：体素地图数据、mapblock 生命周期、体素操作与地图管理支撑。

### 12.3 关键工程结论

- Luanti 文档列出的内置 mapgen 包括 v5、v6、v7、carpathian、valleys、flat、fractal、singlenode；多数基于 Perlin 噪声，v7 使用 2D/3D 噪声，valleys 生成顺地势流动的河谷。
- 它的完整世界生成不是单纯高度图：还包括体素地层填充、生物群系表层、洞穴/洞窟、矿物、地牢、装饰、树木、区块生成任务、mapblock 地图数据。
- Luanti 是体素/节点世界。其算法和任务边界可供参考，但不应把 VoxelArea/MapNode/体素网格作为 ReactorNativeFPS 的地形表示直接移植。

### 12.4 与 ReactorNativeFPS 当前源码的对照

本次检查目标分支 `stable/reactor-nativefps-baseline`，当时 HEAD 为 `ef25ff1e8402169217371a580f422557ee2e5758`：

- `world_terrain_generator.cpp`（blob `da414d5be42e1776bea38921538d7d659618ad0c`）：91 行，独立高度采样器；4 组 FastNoiseLite 噪声层（大陆、丘陵、山脊、细节）。
- `world_terrain_generator.h`（blob `487da2bf65c63f2788101b67e95d305754de6b15`）：37 行，定义 seed、generator version 和绝对世界坐标高度采样接口。
- `landscape.cpp`（blob `71cf33f60ba131a8b6acf3750d668fdf49064e22`）：126 行、约 16.3 KB，当前实际地形路径仍使用本文件内的旧 terrain/noise 函数；129×129 网格覆盖约 200×200m，构建单一 VAO/VBO/EBO 并绘制。
- `landscapeHeight()` 把 X/Z 映射并夹取到固定 [-100,100] 范围；`landscapeCopyCollisionHeights()` 输出同一固定网格的高度样本。
- `physics_world.cpp`（blob `4a4716dd7bd198d5748c66b2e0202d746e7db97e`）：当前通过 Jolt HeightFieldShape 创建地形碰撞，并把玩家 X/Z 夹取在有限地形边界。
- `world_terrain_generator.cpp` 已被 CMake 编译，但本次检索未发现它接管 `landscape.cpp` 地形网格/高度查询/碰撞的调用链。不能把独立高度采样器说成当前运行时地形系统。
- 当前仍未在 C++ 目录发现完整 ChunkManager/流式区块生命周期/区块 LOD/独立 terrain collider 生命周期/区块差分存档链路。

### 12.5 推荐的 ReactorNativeFPS 映射（设计参考，不代表已经实现）

- `WorldSeed + GeneratorVersion` → 现有 WorldTerrainGenerator 的确定性基础；进一步统一整数 chunk 坐标、全局特征 ID 与版本化参数。
- Luanti 多 mapgen → Reactor 的连续高度场地貌模块（大陆性、丘陵、山脊、山谷、海岸），输出高度/坡度/湿度/温度等场数据，而不是输出体素节点。
- Luanti Biome → 独立 BiomeGenerator，输出生态区、地表材质层和植被/资源生态规则。
- Luanti cavegen/dungeongen → 网格地形的洞穴需要独立 3D 体积/洞口/内部网格表示；不能直接假设 2D heightfield 能表达洞穴和悬挑。
- Luanti decoration/treegen/ore → 采用 seed + feature type + global cell/feature ID 的确定性散布；自然物破坏状态写入区块差分存档。
- Luanti emerge/mapblock → ChunkManager + 有界 worker queue + CPU-ready/GPU-ready/physics-ready 状态；Filament 管理多块地形 mesh/LOD，Jolt 管理每块独立 HeightField/碰撞体。
- Luanti voxel map persistence → Reactor 使用 seed + generator version + per-chunk delta；保留建筑、容器、掉落物、采集/破坏状态等玩法对象数据。

### 12.6 本轮状态

- 完成：Luanti mapgen 目录和所选支撑文件源码读取、粗略 LOC 统计、模块职责拆分、与 ReactorNativeFPS 当前地形实现对照。
- 未做：没有复制或移植 Luanti 代码；没有修改地形运行时；没有实现无限地形；没有运行 Android 构建/CI 或真机测试。
- 参考链接：
  - https://github.com/luanti-org/luanti/tree/master/src/mapgen
  - https://github.com/luanti-org/luanti/blob/master/src/mapgen/mapgen.cpp
  - https://github.com/luanti-org/luanti/blob/master/src/mapgen/mapgen_v7.cpp
  - https://docs.luanti.org/for-creators/mapgen/


## 13. Luanti 深入源码研究范围确认与首轮函数级分析（2026-12-30）

### 13.1 用户明确的研究边界

- 用户明确要求：**不要学习 Minecraft，只研究 Luanti**。Minecraft 不再作为 ReactorNativeFPS 的地形生成参考对象，不继续做 Minecraft 源码/算法对比。
- 后续研究以 Luanti 上游 `luanti-org/luanti` 的真实 C++ 源码为依据；先完成源码分析，再讨论适配。除非用户另行要求，不因研究而直接移植 Luanti 体素实现或改动 ReactorNativeFPS 地形运行时。
- 当前首轮深入审计范围：`mapgen.cpp`、`mapgen_v7.cpp`、`cavegen.cpp`、`mg_biome.cpp`；必要时继续追踪 `noise.cpp`、`emerge.cpp`、对应头文件及 ore/decoration/treegen 支撑实现。

### 13.2 本轮实际读取的 Luanti 源码

上游路径与当前读取到的 blob SHA / 文件总行数：

- `src/mapgen/mapgen.cpp`：1,169 行；blob `66c0f367ca97970323bd55d0c64634817220f209`。
- `src/mapgen/mapgen_v7.cpp`：575 行；blob `8e9aca01143664fc7c1bcf68e8601779a6030918`。
- `src/mapgen/cavegen.cpp`：913 行；blob `910dfad740880816c1673dc46b94479a3531ec98`。
- `src/mapgen/mg_biome.cpp`：333 行；blob `b1319fc90cd444093e81a353a810d1a670437895`。
- 文件行数包含空行、注释和代码，不是有效 LOC；不能把它们当成模块有效代码行数或整个 Luanti 系统总量。

### 13.3 已确认的函数级机制

**Mapgen 通用层（mapgen.cpp）**
- 通过内置 mapgen 注册表和工厂函数创建不同地形生成器；当前包含 v7、valleys、carpathian、v5、flat、fractal、singlenode、v6。
- 通用层维护世界 seed、水位、mapgen 边界、chunk 尺寸和生成 flags，并提供 block seed、地面高度查询、生物群系表层填充、洞穴/洞窟入口、液体更新等共享能力。
- `MapgenBasic::generateBiomes()` 并非只为表面贴一个 biome 标签：它沿每个 X/Z 列扫描体素，处理 stone/water/air 的交界，根据 biome 的 top/filler/water/riverbed 深度替换地层节点，并维护 biomemap。
- block seed 从世界 seed 与区块坐标派生，保证区块内生成使用可重复的伪随机种子；Reactor 可借鉴“全局区块坐标派生 seed”的确定性原则，但需采用适合大世界的稳定整数 hash。

**v7 地形层（mapgen_v7.cpp）**
- 构造阶段按功能创建多组 2D/3D 噪声：terrain_base、terrain_alt、terrain_persist、height_select、filler_depth；可选 mountain、ridge/river、floatland；洞穴/洞窟噪声参数也由 v7 参数配置传给通用层。
- 基础地形不是简单相加：先以 persistence 噪声调节 base/alt 两套地形噪声的细节，再用 height_select 在两者之间选择/混合；当 alt 高于 base 时直接采用 alt，以形成不同地貌区。
- 山脉采用 3D 噪声加随高度变化的 density gradient；山体是否存在由噪声密度与垂直梯度的阈值关系决定。
- 河道通过 2D 水域/宽度噪声定位横向河道，再结合 3D ridge 噪声与相对水位高度形成河槽/峡谷剖面。
- `MapgenV7::makeChunk()` 的主要阶段顺序已确认：生成基础地形和山体 → 更新高度图 → 计算 biome noise 并填充 biome 地层 → 噪声交叉隧道 → 可选洞窟 → 随机游走大洞穴 → 矿石 → 地牢 → decorations → biome dust → 液体更新 → 光照。
- 这说明 Luanti 将地形场生成与后续生态、地下、资源、装饰及光照阶段分开组织；Reactor 应借鉴阶段边界和可独立启停能力，而不是复制体素节点写入过程。

**洞穴层（cavegen.cpp）**
- `CavesNoiseIntersection` 使用两组独立 3D 噪声，在两个噪声等值轮廓交会区域开挖连续、平滑、网状隧道；构造时对 Y 方向做额外 overgeneration，以处理区块边界和洞顶遮光问题。
- `CavernsNoise` 使用独立 3D 噪声、阈值和高度限制生成较大洞窟空间。
- `CavesRandomWalk` 通过伪随机游走/方向变化形成隧道，包含小型与大型洞穴路径；并结合地表高度、biome 与液体规则控制开挖。
- Luanti 的洞穴生成直接修改体素体积。Reactor 的当前连续 HeightField 不能仅靠高度函数表达地下洞穴；若未来实现，必须另设 3D 洞穴体积/洞口与内部网格、碰撞和区块边界连接方案，不能把 2D 地表高度场误当作完整洞穴系统。

**生物群系层（mg_biome.cpp）**
- 原始 BiomeGen 同时计算 heat 与 humidity；每项由基础 2D 噪声与 blend 2D 噪声叠加。
- biome 选择遍历候选 biome，先过滤其 X/Y/Z 有效范围，再计算热量点和湿度点之间的平方距离；可按 biome weight 调整距离，选择最接近的生态参数点。垂直范围及 vertical blend 也参与候选判定。
- biome 还定义 top/filler/stone/water/river water/riverbed/dust 等地层和水体材料参数，并可与 decorations 等系统关联。
- Reactor 可借鉴 heat/humidity 环境场、范围过滤、加权生态距离与垂直过渡；材料输出应映射为 PBR 地表材质、植被/资源规则，而不是 MapNode。

### 13.4 与 ReactorNativeFPS 的适配约束

- Reactor 当前目标仍是连续三角网格地形 + Filament + Jolt，不改成 Luanti 体素世界。
- 可借鉴：确定性 seed、多个独立地貌场、2D/3D 噪声组合、Biome 环境场、阶段化 chunk pipeline、洞穴体积算法、可配置生成参数。
- 不可直接照搬：VoxelArea/MapNode/MapBlock 的数据布局、体素地层替换、体素网格渲染与 Luanti 特有地图对象管理。
- 本轮只完成源码读取和函数级分析；没有复制 Luanti 代码，没有修改 ReactorNativeFPS 游戏源码，没有实现无限地形，没有运行 Android CI/构建或真机验证。
- 后续继续深入 Luanti 的 noise 参数/采样、emerge 区块调度、ore/decoration/treegen 及其跨区块确定性与边界策略；之后再形成适配设计，不把设计建议描述成已实现功能。

参考：
- https://github.com/luanti-org/luanti/blob/master/src/mapgen/mapgen.cpp
- https://github.com/luanti-org/luanti/blob/master/src/mapgen/mapgen_v7.cpp
- https://github.com/luanti-org/luanti/blob/master/src/mapgen/cavegen.cpp
- https://github.com/luanti-org/luanti/blob/master/src/mapgen/mg_biome.cpp
- https://docs.luanti.org/for-creators/mapgen/


## 14. Luanti 噪声、区块调度、矿物与自然装饰源码审计（2026-12-30）

### 14.1 研究边界

- 本项目地形研究只参考 Luanti。Minecraft 不属于参考范围，不做其源码、算法或架构对比。
- 本节基于 `luanti-org/luanti` 上游 `master` 的实际源码读取。文件总行数、轻量行分类统计不等于正式 cloc/SLOC；统计只用于估算研究范围。
- 本节仍是源码审计与 Reactor 适配建议，不代表已经移植或实现这些系统。

### 14.2 本轮读取文件与规模

| 上游文件 | 总行数 | 非空、非独立注释行粗略计数 | blob SHA |
|---|---:|---:|---|
| `src/noise.cpp` | 751 | 549 | `c6c9e13c33ed8f881e8527fe84288f98d9f7f9a3` |
| `src/noise.h` | 242 | 172 | `920e8018cbda2d6e225d1050301f1245db2e3aaf` |
| `src/emerge.cpp` | 814 | 576 | `f32768d5d96d8865687bd5f2c10b67f50fb8bf77` |
| `src/emerge.h` | 242 | 163 | `e22f5a38c0c8b9679140c1ed04452c788eb6104e` |
| `src/mapgen/mg_ore.cpp` | 584 | 427 | `bad1c5ab706cd96d4c3db7ce2213d04d7d47c6ae` |
| `src/mapgen/mg_decoration.cpp` | 473 | 330 | `23a9c2dd9764f51ef63c5fb907d2497894b79102` |
| `src/mapgen/treegen.cpp` | 889 | 777 | `f59696bea1ba51e967be53effc2bf955cce1e30b` |
| `src/mapgen/mg_schematic.cpp` | 625 | 446 | `d671d659e1a327a15e5df49d80c2644a856d6dfa` |

以上 8 个支撑文件合计 4,620 行文件文本；按简单逐行过滤空行与独立注释行得到约 3,440 行。该过滤器无法精确解析跨行注释、行内注释和宏，因此不能将其标记为正式 SLOC。加上第 12、13 节已读取的 mapgen.cpp / mapgen_v7.cpp 等文件，研究范围已覆盖地形算法、噪声、区块调度、biome、洞穴、矿物、装饰、树木与 schematic 多个主要模块，但不是 Luanti 全部世界系统的总 LOC。

### 14.3 噪声与随机数实现（noise.cpp / noise.h）

- `PcgRandom` 使用 PCG 状态更新和输出置换；`range(min,max)` 对范围采样采用拒绝采样，避免直接 `next() % bound` 的模偏差。
- `noise2d_value` / `noise3d_value` 先对整数格点取伪随机值，再分别做双线性/三线性插值；可选 eased interpolation。
- `NoiseFractal2D` / `NoiseFractal3D` 以 octave 累加分形噪声，频率按 lacunarity 递增、振幅按 persistence 衰减，并支持 spread、offset、scale 和 absvalue。
- `Noise::noiseMap2D/3D` 为整块采样区域分配/复用 value、result、noise lattice 缓冲区；每个 octave 生成格点并插值成连续采样数组，而非对每个顶点重复独立地计算完整噪声。
- `updateResults` 为有/无 persistence map、absvalue 等情况分开循环，源码注释说明这种结构是为避免循环内分支并提高性能。
- `resizeNoiseBuf` 会估算 lattice 缓冲区大小，并检查 spread/octave 组合，拒绝明显无效或过密的参数。
- Reactor 可借鉴批量采样、缓冲区复用、参数验证和不同生态场独立参数化；不应直接把 Luanti 旧版 value-noise 当成必须替换 FastNoiseLite 的决定。需要先在目标设备上做质量与耗时基准。

### 14.4 区块调度与并发（emerge.cpp / emerge.h）

- `BlockMakeData` 将全局 seed、chunk/block 范围、临时体素访问器、节点定义与液体变换队列作为生成任务输入/输出。
- `EmergeManager::enqueueBlockEmergeEx` 在队列锁内登记任务、合并相同 blockpos 的重复请求，并将新任务推给当前队列长度最短的 worker。
- `pushBlockEmergeData` 对总队列、请求 peer 队列及只读磁盘/允许生成请求分别执行限流；`BLOCK_EMERGE_FORCE_QUEUE` 才能绕过一般队列上限。
- `getBlockOrStartGen` 依次尝试内存中已生成区块、磁盘加载、创建新区块生成任务；磁盘读取不必在持有全局环境锁时完成。
- `EmergeThread::run` 执行：取队列项 → 检查内存 → 磁盘读取 → `Mapgen::makeChunk` → mapgen 环境回调 → `finishGen` 后处理 → 完成回调/地图修改事件。
- 每个线程使用自己的 Mapgen 实例；初始化时对 biome、ore、decoration、schematic 管理器及 biome generator 做 clone，避免多个 worker 共享可变的生成器工作状态。
- `getOptimalThread` 依据 worker 自身队列长度选择目标，而不是严格按 round-robin。
- 当前源码 `initMapgens` 的默认策略需准确理解：只有 singlenode 类型把 `should_multithread` 设为 true；其他内置 mapgen 默认不会仅因 CPU 核数多就自动启动多 worker，显式 `num_emerge_threads` 设置仍会影响线程数。自动线程数路径会参考处理器数、内存（注释明确提及 Android 低内存多核设备），保留两个核心给主线程及其他工作，并把自动数量上限限制为 4。源码注释也指出锁竞争会限制增加线程的收益。
- Reactor 适配价值：请求去重、有限队列、worker 负载均衡、独立任务上下文、清晰的完成状态和回调。不要照搬 Luanti 的单一全局锁/线程结构；Android 端还需把 CPU 生成、Filament GPU 上传、Jolt collider 创建拆成不同阶段和线程亲和约束。

### 14.5 区块 seed 与确定性

- `Mapgen::getBlockSeed` 以世界 seed 和区块坐标线性混合。
- `Mapgen::getBlockSeed2` 使用 X/Y/Z 和世界 seed 的无符号整数混合哈希，避免有符号溢出未定义行为。
- v7 等 mapgen 使用扩展后的 `full_node_min` 计算 blockseed；生成区域还会在目标区块周边额外 overgenerate，供跨边界的表层/洞穴等处理使用。
- Ore、Decoration、Tree 等子系统再从 blockseed 派生各自随机序列或子 seed；不同 ore 类型还使用不同常量偏移，减少各系统共享同一随机序列导致的耦合。
- Reactor 不能仅靠“每个 chunk 一个顺序 RNG”来保证长期稳定：若未来插入一个新资源类型，可能改变后续 RNG 消耗并使既有分布整体变化。建议设计为 `WorldSeed + GeneratorVersion + FeatureType + GlobalCell/FeatureID` 的稳定派生 seed；每种资源、树种、结构独立随机流，并以全局坐标确定 feature 所属 chunk。
- 跨区块大树/矿脉/结构应定义唯一 owner chunk 或全局 feature ID，并给生成器提供足够的 halo/邻区采样范围；渲染与碰撞边界应共享相同绝对坐标和边缘顶点规则。以上是 Reactor 的设计建议，不是 Luanti 当前所有 decoration 类型都已解决的通用结论。

### 14.6 矿物生成（mg_ore.cpp）

Luanti 实现多种 ore placement 形态，主要包括：
- Scatter：按区块体积/稀疏度计算 cluster 数，随机选择 cluster 起点，在 cluster 体积内按数量概率放置，并可由 3D 噪声阈值与 biome 白名单限制。
- Sheet：用 2D 噪声生成横向连续区域，再给每个 X/Z 柱分配高度范围，适合层状矿脉。
- Blob：在局部 3D cluster 内采样噪声，并叠加离中心距离衰减，形成不规则团块。
- 另外实现 Puff、Vein、Stratum 等不同空间分布模型。
- Reactor 可将这些思路映射为地表采集点、地下资源节点/矿脉和 POI 资源密度场；但当前若没有 3D 地下体积表示，不能把体素矿脉算法直接塞进 2D HeightField。资源生成还必须与资源节点持久化、采集耗尽、重生策略和 chunk delta 保存绑定。

### 14.7 Decoration 与树木（mg_decoration.cpp / treegen.cpp / mg_schematic.cpp）

- `DecorationManager::placeAllDecos` 按注册顺序逐项执行装饰规则，并为不同 decoration 派生不同 blockseed。
- `Decoration::placeDeco` 先检查 Y 范围，再把 X/Z 区域分成 sidelen 小区；可用噪声场控制局部密度，或使用 fill_ratio；低密度时通过概率决定是否放置一个对象。
- 选点后支持地表高度、液面、所有地板/天花板等放置模式；可限制 biome、place_on 节点、spawnby 邻居条件，并在生成成功时记录 decoration 通知。
- `DecoSimple` 放置简单节点/小型装饰；`DecoSchematic` 调用 schematic 体积模板；`DecoLSystem` 使用 L-system tree definition。
- `treegen.cpp` 的 L-system 以 axiom/rules 多轮重写字符串，再由 turtle 状态机执行前进、转向、俯仰、滚转和分支栈操作，生成 trunk/branch/leaves/fruit；种子可来自显式 seed 或树木位置。
- `mg_schematic.cpp` 管理三维模板数据、旋转、逐层概率、节点替换与放置；可作为大型自然结构/遗迹的概念参考。
- Reactor 已决定保留实际 GLB 树模型与资源白名单。Luanti treegen 的价值主要是学习“在哪里生成、生成密度、受何种 biome/地表条件约束、如何确保可复现”，不应因此把 GLB 树替换为体素 L-system 树，也不应把树干树叶节点数据移植进当前 Filament 资产管线。

### 14.8 对 ReactorNativeFPS 的明确适配方向（尚未实现）

1. 设计稳定的世界 seed / generator version / feature ID 派生方案，避免资源规则变更造成全地图随机序列漂移。
2. 设计 ChunkManager 请求队列：去重、有限队列、优先级、worker 负载、取消、失败重试和完成状态。
3. 分离 CPU terrain generation、自然对象候选生成、Filament 上传、Jolt collider 建立与存档 delta 应用。
4. 将 Luanti biome 的热量/湿度/垂直范围机制用于生态区与地表材质/植被密度；将 ore scatter/sheet/blob/vein 等作为不同资源分布模式的算法参考。
5. 对 GLB 树木按全局坐标和树种 feature ID 稳定散布；用地表高度、坡度、海拔、湿度、生态区、邻近水体及碰撞空间作为放置约束。
6. 为跨区块对象定义 owner/halo 规则；保存被采集/破坏对象的 chunk delta，不能仅依赖重新生成时的随机结果。
7. 保持连续网格地形 + Filament + Jolt；地下洞穴/矿脉若要实现，需要独立 3D 地下表示，不将 Luanti 体素 MapNode/VoxelArea 直接移植。

### 14.9 本轮完成情况与未做事项

- 已读取：noise.cpp/.h、emerge.cpp/.h、mg_ore.cpp、mg_decoration.cpp、treegen.cpp、mg_schematic.cpp 的当前上游源码；并追踪区块 seed 派生函数。
- 已完成：随机数/噪声机制、区块队列/线程策略、生成阶段、矿物分布、装饰条件、L-system 树木和 schematic 机制的函数级分析。
- 未做：没有复制或移植 Luanti 代码；没有修改 ReactorNativeFPS 游戏源码；没有实现 ChunkManager、无限地形、资源散布或树木散布；没有运行 Android 构建、CI 或真机测试。
- Luanti 官方 mapgen 文档说明其内置 mapgen 使用一致性噪声，并允许自定义 biome/ore/decoration；矿物 API 文档描述 scatter、sheet 等生成模式。
- 参考：
  - https://github.com/luanti-org/luanti/blob/master/src/noise.cpp
  - https://github.com/luanti-org/luanti/blob/master/src/emerge.cpp
  - https://github.com/luanti-org/luanti/blob/master/src/emerge.h
  - https://github.com/luanti-org/luanti/blob/master/src/mapgen/mg_ore.cpp
  - https://github.com/luanti-org/luanti/blob/master/src/mapgen/mg_decoration.cpp
  - https://github.com/luanti-org/luanti/blob/master/src/mapgen/treegen.cpp
  - https://github.com/luanti-org/luanti/blob/master/src/mapgen/mg_schematic.cpp
  - https://docs.luanti.org/for-creators/mapgen/
  - https://api.luanti.org/ores/

## 51. 原版世界内容边界与地形采样测试基线（2026-12-30；历史基线）

### 原版世界内容边界（用户最新明确）
- 原版开放生存世界只围绕自然荒野与自然生态展开；不生成任何人工遗迹、废弃掩体、研究设施、人工补给站或人工探索 POI。
- 用户进一步明确：当前不需要考虑 Mod，也不设计 Mod 扩展接口、Mod 注册表、Mod 世界生成钩子或 Mod 存档兼容。除非用户将来重新提出，否则地形代码只服务原版世界。
- 自然地貌仍可包含天然洞穴、地下洞窟、峡谷、天然岩拱、瀑布、特殊岩层；地下矿物/资源属于自然生成内容，不属于人工 POI。
- 这条内容规则不改变当前连续 HeightField + Filament + Jolt 的技术路线。

### 初始接入前的地形代码状态（历史快照；当前状态以第 52 节为准）
- 分支基准 HEAD：e191748321563cb5cd6b7141a842e0e1a17218ec；本轮地形测试提交见下方。
- 当时 world_terrain_generator.cpp/.h 已进入 CMake 编译，提供带 seed 的 FastNoiseLite 多层高度采样（大陆、丘陵、山脊、细节），但尚未被运行时地形函数调用。此状态已由第 52 节的提交改变。
- 初始审计时 landscape.cpp 使用旧的 terrain() 正弦/哈希噪声生成固定 129×129 网格；该旧高度函数已在第 52 节的运行时接入中移除。
- 初始审计时 nativeSetWorldSeed() 直接调用 landscapeBuildMesh()，无法在 mesh vectors 非空时按 Seed 重建；现已改为调用 landscapeSetWorldSeed()。
- Java 启动顺序仍为 native 初始化/准备地形 → 读取或创建世界 Seed → nativeSetWorldSeed → 获取地形顶点/索引并构建 Filament terrain asset；当前已在 Seed 设置时重建 CPU 网格，并由 Filament、Jolt 与地面查询共享。
- 新高度生成器包含低于零的海洋/低地高度，但当前没有与其配套的正式水面几何/水体碰撞/海岸材质闭环。不能只替换高度函数就宣称海洋、河流和海岸系统完成。
- 用户已明确当前不存在需要保留的旧存档；地形生成器接管时不做旧地形兼容、迁移或旧存档保护逻辑。
- 当前有限 200m 地图和玩家边界 clamp 仍未解决；不能把独立高度采样器或本轮测试称为无限世界。

### 本轮实际代码工作
- 新增 app/src/main/cpp/world_terrain_generator_test.cpp，覆盖：
  - 同一 seed + 同一绝对坐标的重复采样确定性；
  - 不同 seed 对地形场的区分；
  - 相邻位置的局部细节采样；
  - 独立生成器实例在相同全局边界坐标上的一致性；
  - NaN/Infinity 坐标拒绝。
- 在 .github/workflows/android.yml 增加独立 host C++17 测试步骤，直接编译 world_terrain_generator.cpp 和测试源文件；该测试在 Android NDK 构建前执行。
- 提交：96bf70a305380ec26e9910d4053659e0f84fe7fe（test: tighten terrain edge determinism checks，包含前一笔测试基线提交的最终修正）。
- 文件 blob：测试 fd048507d0672d7c7f2523a425a6a5333763d2f3；workflow d198da95a20f71660187a3b2d527f4805342b4b7。
- 已重新 fetch 验证分支 HEAD、测试文件和 workflow 内容一致。
- GitHub Actions Android APK Run #1597（ID 52685371415）已为该提交创建；检查时状态为 pending，尚不能声称测试/构建通过。
- 当时没有改动游戏运行时高度函数、地形网格或 Jolt 碰撞；后续运行时接入已记录在第 52 节。

### 下一步地形代码优先顺序
1. 先让本轮 host terrain tests 通过；若失败，修复采样实现或测试前提。
2. 明确水面/海岸系统与高度生成器的接口，避免将负海拔直接误认为已经实现水面。
3. 统一 Filament 网格、Jolt HeightField、玩家/建筑/动物/资源地面查询，确保同一高度和边界规则。
4. 再提升网格分辨率、自然地貌层次和区块化生成；无限世界必须等 chunk streaming、LOD、碰撞分块、卸载和差分存档完成后才可宣称。


## 52. Seed 地形生成器接管运行时（2026-12-30）

### 用户决定
- 当前不存在需要兼容的旧存档；不实现旧地形兼容、迁移或旧世界转换。新地形直接作为当前世界的唯一地形来源。
- 当前不考虑 Mod；原版只生成自然荒野、自然地貌、自然资源与生态，不生成人工遗迹/人工 POI。
- 世界 Seed 继续保留：创建世界时随机生成并持久化；相同 Seed 应复现相同地形。

### 本轮运行时接入
- `landscape.cpp` 引入 `WorldTerrainGenerator`，默认地形也由固定默认 Seed 的生成器提供，不再使用旧的正弦/哈希 `terrain()` 高度公式。
- 新增 `landscapeSetWorldSeed(uint64_t)`：重建 Seed 生成器、清空旧网格 CPU 缓冲、按新 Seed 重建网格，并标记 GLES GPU buffer dirty；真正的 VBO/EBO 上传延迟到 `landscapeDraw()`，确保在 GLES 渲染上下文线程执行。
- `nativeSetWorldSeed()` 现在先把世界 Seed 交给 `landscapeSetWorldSeed()`，再生成世界物件、构建动物导航、生成动物并重建 Jolt 世界。
- Filament 从 `landscapeCopyVertices/Indices` 取得 Seed 地形网格；Jolt 从 `landscapeCopyCollisionHeights` 取得同一 Seed 高度场；`landscapeHeight()` 继续按网格三角形插值，供地面放置/对象高度查询使用。
- 地形网格仍为 129×129、约 200m×200m 有限区域；这次只完成 Seed 生成器接管，不等于无限地形或 chunk streaming 已实现。
- 生成器仍包含负海拔低地，但水面几何、海岸线材质、水体碰撞与河流系统尚未接入；不得将其描述为已完成。
- 仍需 CI 编译验证和 Android 真机检查，尤其确认 Seed 设置时 GLES buffer 更新发生在有效 GL context/thread 上，并观察地形外观、Jolt 碰撞及建筑/资源地面贴合。

### 代码提交
- `479f4f58841b649481e9813de2b65868135cd7e9` — `feat: route runtime terrain through world seed generator`
- 修改：`landscape.cpp`、`landscape.h`、`reactor_native.cpp`、`.github/workflows/android.yml`。
- CI 新增静态门禁，检查运行时地形确实引用 WorldTerrainGenerator，native 世界 Seed 确实传入 landscape，并拒绝旧解析式高度公式。
- Android CI Run #1598（ID `52686031909`）因后续提交触发并发取消策略而被取消，不能作为构建结果；Seed 地形代码修正后的 Run #1600（ID `52686234069`）正在排队/执行，仍需检查最终结果。

### 后续工作
1. 等待 Run #1598 的 host terrain tests 与 Android 构建结果；失败则修复后再推进。
2. 真机检查 Seed 变更后的地形网格、Jolt 高度场、玩家脚下碰撞、树木根部/建筑地基贴合。
3. 评估 129×129 网格在当前 200m 地图的地形细节是否足够，再决定提高分辨率或引入 chunk。
4. 单独实现水面/海岸几何与自然河流；不得把负海拔地形本身视为水体实现。


## 53. 第一阶段自然地貌尺度升级（2026-12-30）

### 本轮目标
- 用户同意先完成第一阶段：大陆轮廓、平原、丘陵、连续山脉和自然山谷；先改善地形本身，再做河流、水体、植被生态和区块化。
- 仍以 Luanti 的自然地形生成理念作参考；保持 ReactorNativeFPS 连续高度场 + Filament + Jolt 架构，不改成体素世界。
- 当前运行时地图约 200m × 200m、129×129 网格。本轮没有改变地图尺寸或网格分辨率。

### 实际代码修改
- 调整 `WorldTerrainGenerator` 的频率带：大陆尺度噪声从 0.00022 调整为 0.0028；区域地貌 0.0065；丘陵 0.012；山脊 0.010；山谷场 0.008；细节 0.035。让噪声频段适配当前约 200m 的实际运行地图，而非在小地图上几乎不变化。
- 增加独立区域地貌场，分别调制 hill mask 和 mountain mask，减少单纯把所有噪声直接叠加的做法。
- 高度由低地基底、丘陵起伏、山脊抬升、山谷切削与局部细节共同组成；山谷切削使用平滑的三次幂权重。
- `kGeneratorVersion` 从 1 提升到 2，表示 Seed 对应的地形算法发生变化。用户明确当前不存在需要兼容的旧存档，因此不实现旧版地形迁移。
- 扩展 host C++ 测试：在当前约 200m 运行区域内按 129×129 采样，检查高度全部有限且整体起伏大于 1m，防止生成器退化为近似平面；保留相同 Seed 确定性、不同 Seed 区分、相邻采样和边界一致性测试。
- 本轮未改 landscape 网格、Jolt、Filament 材质、水面、河流或地表生态代码；尚未验证地貌视觉质量，不能声称自然地形效果已达最终品质。

### 代码提交与 CI
- 提交：`6c5f517ed2efac6cc6907eeda9e9e449982886d2` — `feat: shape natural landforms across runtime terrain footprint`。
- 修改：`world_terrain_generator.cpp`、`world_terrain_generator.h`、`world_terrain_generator_test.cpp`。
- 本提交触发的 CI 尚待执行/完成；需要检查 host terrain generator test 与 ARM64 APK 构建结果后再报告通过状态。

### 下一步
1. 先验证本提交 host C++ 测试及 Android ARM64 构建；若失败先修复。
2. 获取生成器在当前 200m 地图内的高度分布/坡度统计或真机画面，检查平原、丘陵、山脉和山谷是否真正可辨。
3. 若当前单张地图范围仍不足以表达大陆尺度，再设计更大世界坐标范围与 chunk/LOD；不靠进一步压低频率掩盖地图范围不足。
4. 地貌基础稳定后再开发河流/湖泊/海岸水面，之后再做生态区、植被和自然资源散布。


## 54. 外部资源服务离线时允许本体继续启动（2026-12-30）

### 用户反馈与调查
- 用户反馈启动时出现“本体已启动；外部游戏资源服务未连接，请在 Termux 启动 127.0.0.1:8080”，并要求绕过当前启动阻塞。
- 当前 `MainActivity.startGameplay()` 将 `LocalAssetSource.checkServer()` 的成功作为进入 `launchGameplay()` 的硬门槛；连接失败会把状态退回 LOBBY 并移除加载界面，因此即使本体可以使用已打包资源启动，也无法进入 Filament 初始化。
- `FilamentGameView` 的首帧门控是独立机制：进度达到 100% 仍需真实首帧回调才会结束加载；本次不伪造首帧、不跳过真实渲染就绪条件。首次渲染超时仍应检查渲染日志，不能将未渲染状态标记为成功。
- 模型加载开关当前为 false；模型读取/下载禁用策略保持不变。

### 本轮修改
- 修改 `app/src/main/java/com/terracore/reactor/MainActivity.java`：外部资源服务预检失败时记录 warning，显示“外部资源服务未连接；跳过资源预检，继续启动本体”，随后仍调用 `launchGameplay(menu)`。
- 资源服务在线时仍执行原有 manifest 预检；离线时允许本体继续启动。实际需要外部文件的功能仍可能不可用，不能把离线启动解释为外部资源已下载或完整可用。
- 保留 Filament 首帧真实回调和 StartupGate 约束；不以固定延时或假回调绕过首次渲染。

### 验证状态
- 本轮仅完成代码/交接文档提交后，仍需检查 GitHub Actions 的 host tests、Android ARM64 build 与 APK 发布结果。
- 尚无本轮修改后的真机启动/首次渲染验证。


## 55. 离线预检回退后的场景资源连接失败（2026-12-30）

- 用户在安装离线预检回退 APK 后反馈：`渲染初始化失败：ConnectException: Failed to connect to /127.0.0.1:8080`。
- 重新核对分支 HEAD：`8cd785c6367c36aba66c749677b84f80f4e67727`；`MainActivity.java` SHA `01e12f993125ae52d0a832be078be81a89db4574`；`FilamentGameView.java` SHA `0dc5ed3cc7d3cb3f4ea4bcbe1ce16d79e95fa8fa`；`LocalAssetSource.java` SHA `7c6790767a3804b47bc3a5d56ec4fd6a1b90210a`。
- 根因已定位：第54节改动只让 `MainActivity.startGameplay()` 在 `LocalAssetSource.checkServer()` 预检失败后继续调用 `launchGameplay()`；它没有让外置资源离线可用。
- `FilamentGameView.loadGameScene()` 随后通过 `readAsset()` 读取外置模型/纹理等资源；`LocalAssetSource.read()` 对外置资源仍会调用 `getManifest()`，而 `getManifest()` 在 manifest 未缓存于进程时必然请求 `http://127.0.0.1:8080/manifest.json`。下载缺失缓存资源也必须连接同一服务。
- 当前缓存校验依赖在线 manifest 的 size/SHA-256 元数据；manifest 仅保存在进程静态字段，没有持久化离线副本。因此即使已有文件缓存，进程重启后也不能保证服务关闭时离线读取缓存。
- 结论：该 ConnectException 是外置资源服务不可达，不是已经证实的 Filament GPU/着色器故障。当前 APK 不包含完整游戏资源，冷启动且无资源缓存时不能在服务关闭状态下完成完整场景初始化。第54节的“离线继续启动”只代表绕过预检，不能称为离线进入可玩场景。
- 当前未修改游戏代码，未运行新 CI，也未做真机复测。用户可先在 Termux 准备资源目录并启动服务：`git pull origin stable/reactor-nativefps-baseline`；`python tools/prepare_local_assets.py --destination ~/ReactorNativeFPS-Assets`；`python tools/local_asset_server.py --root ~/ReactorNativeFPS-Assets --port 8080`，保持进程运行后再启动游戏。
- 后续可选技术改进：将已验证 manifest 元数据持久化，并在服务不可用时优先使用本地已校验缓存；对尚未缓存的必需资源仍必须明确报告缺失，不能伪造离线加载成功。是否进一步实现此离线缓存能力，需结合用户实际希望支持的离线场景确认。


## 56. 恢复外部资源下载、GLB/glTF 模型加载与 Termux 服务启动（2026-12-30）

### 用户最新决定
- 用户明确要求恢复外部资源下载功能和模型加载，并要求同时启动 Termux 资源服务器。此决定覆盖此前第0节“禁用模型加载/下载”的旧规则；模型加载与下载当前应保持启用。
- 服务器地址固定为同设备回环地址 `http://127.0.0.1:8080`。外部资源仍须通过 manifest 的文件大小与 SHA-256 校验后写入应用缓存。

### 本轮代码变更
- `LocalAssetSource.java`：`ENABLE_MODEL_ASSET_LOADING=true`；manifest 不再过滤掉模型路径；允许 `models/` 下的 `.glb`、`.gltf`、`.bin` 及图像纹理作为外部资源。保留路径安全检查、下载大小限制、SHA-256 校验、缓存和进度回调。
- `FilamentGameView.java`：`ENABLE_IMPORTED_GLTF_MODELS=true`，恢复世界道具模型、动物模型和第一人称工具模型的几何扫描、Filament 资源创建及异步上传流程。
- `tools/local_asset_server.py`：允许提供 models 下的 GLB、glTF JSON、二进制 buffer 和图像纹理；环境/纹理目录仍只提供图像文件。
- `tools/prepare_local_assets.py`：资源准备器现在会将 models 下的 `.gltf` 与 `.bin` 依赖一起纳入目标目录，修复 Quiver Tree glTF 外部 buffer 无法由服务器提供的问题。
- 曾短暂新增 `tools/start_termux_asset_server.sh`，但后续确认用户已有完整 Termux 资源目录和既定启动方式；该冗余脚本已在提交 `fd7d14dd4fbe61542bb2b8b67b4b906071c19911` 删除，不应再要求用户运行它或重新准备资源。

### 当前限制与启动方式
- 云端 GitHub 操作无法直接启动用户手机上的 Termux 进程；本轮新增了启动脚本，但必须由用户在手机 Termux 中执行并保持会话运行。
- 上一版仓库交接中给出的 `start_termux_asset_server.sh` 启动命令已作废，改以第57节记录的既有 Termux 方式为准。
- 脚本默认资源来源为 `~/ReactorNativeFPS-Assets/Download`、仓库内既有模型包/候选资源和 APK 工程 assets。必须资源缺失时会报告缺项并退出；不得把空 manifest 误报为服务已就绪。
- 当前代码恢复不等于已确认手机资源目录齐全，也不等于 Termux 服务已经在手机上运行。

### 验证状态
- 本轮源码/服务器脚本已提交；CI、Android ARM64 构建、host tests 和真机模型加载尚待核验。
- 真机验收需确认 Termux manifest 能列出 GLB、glTF 与 bin 文件；首次下载显示真实进度并通过 SHA-256；重启应用后从缓存读取；Filament 世界模型、动物和工具模型可正常实例化。首帧门控不得绕过。


## 57. Termux 既有资源目录与正式服务器启动方式（2026-12-30，覆盖第56节错误建议）

### 用户确认的现状
- 用户明确指出：Termux 已安装，所有游戏模型和贴图已经存在于设备上；不需要重新下载模型/贴图，不需要再次执行资源准备器，也不需要迁移或重建资源目录。
- 既有资源根目录：`~/ReactorNativeFPS-Assets`。
- 模型/贴图资源位于既有资源目录（包括 `Download/`）；此前交接记录用户设备资源约 87 个文件、约 0.35 GB。该数量/容量属于此前记录值，若目录后来有变化，以设备实际内容为准。
- 游戏连接本机服务：`http://127.0.0.1:8080`。

### 正式启动方式（优先且唯一默认方式）
在 Termux 中执行：
```bash
cd ~/ReactorNativeFPS-Assets || exit 1
python -m http.server 8080 --bind 127.0.0.1
```
- 这是用户此前已使用的简单 Python HTTP Server 启动方式；直接从现有资源根目录提供文件，不运行 `prepare_local_assets.py`，不重建 manifest，不复制或重新下载资源。
- 保持 Termux 此前台进程持续运行；游戏在同一台手机上通过 `127.0.0.1:8080` 访问。
- 可在另一个 Termux 会话测试：`curl http://127.0.0.1:8080/test.txt`。此前记录 `test.txt` 是本地连通性测试文件；若实际目录不存在该文件，不应将其作为服务器启动失败的唯一判断，应改查资源目录中真实存在的文件。
- 旧配置还记录过 MeFrp 转发 `106.15.47.59:34304` → `127.0.0.1:8080`；该转发仅是可选外部映射，不是本机游戏连接所必需，使用前需以设备/隧道当前配置核实。

### 后续对话必须遵守
- 不再询问用户安装 Termux、重新下载/准备/整理已有模型贴图，或将 `tools/prepare_local_assets.py` 作为每次启动服务器的必要步骤。
- 不得把本轮临时新增的 `tools/start_termux_asset_server.sh` 作为正式启动方式；该文件已删除。
- 若服务器无法访问，优先检查 Termux 当前工作目录、8080 端口占用、Python HTTP Server 进程及真实文件路径；不要擅自改变用户既有资源目录。
- 资源清单/manifest 与当前客户端协议必须匹配。Python 标准 `http.server` 只提供静态文件，不会自动生成项目自定义的 `manifest.json` 或 SHA-256 元数据；若客户端确实要求自定义 manifest，应在不移动/重下载现有资产的前提下单独修复服务端清单生成/读取兼容性，不能假设普通静态服务器已提供该接口。
- 本节覆盖第56节中有关资源重新准备、启动脚本和 Termux 启动命令的建议；第56节的模型下载/Filament 加载代码恢复决定仍然有效。

### 当前状态
- 已删除误新增的启动脚本，避免后续误导用户。
- 已将本节写入项目交接文档；需要在提交后重新读取验证。
- Termux 进程仍须用户在手机本地启动；云端 GitHub 操作不能直接启动手机本地进程。


## 58. CI #1609 失败定位与修复（2026-12-30）

- Run #1609 / ID `52778599697` 对应提交 `fd7d14dd4fbe61542bb2b8b67b4b906071c19911`，最终结论为 failure。
- 唯一失败步骤：`Verify loopback resource namespace parity and non-destructive preparation`；Python 静态断言在第 10 行失败。该断言错误要求 Java 文件包含不存在且并非当前实现契约的 `supportedFile`；同一检查还错误要求服务器和准备脚本定义 `EXTERNAL_SUFFIXES`，而实际实现使用 `IMAGE_SUFFIXES` 与 `MODEL_SUFFIXES`。
- 已修复 workflow 静态检查，使其验证当前代码真实存在的 `isSafeRelativePath`、`IMAGE_SUFFIXES`、`MODEL_SUFFIXES`，不再依赖过期符号。提交：`d5d8b83710a9cc5960631b950c65e309e4f9f446`（`Fix stale loopback asset CI assertions`）。
- 新 CI Run #1610 / ID `52782062261` 已排队，状态尚未完成；不能据此宣称 CI 通过或 APK 已构建/发布。
- 该修复仅纠正 CI 静态检查与现有代码的契约不一致，不代表已解决 Termux `Download/` 目录到 APK 标准资源 namespace 的映射问题。用户既有 `python -m http.server 8080 --bind 127.0.0.1` 启动方式仍不会自动生成所需 SHA-256 manifest，也不会自动把 `Download/` 内容映射到 `models/`、`environment/`、`textures/`；后续需单独实现并端到端验证，且不得要求用户重新下载、复制或整理现有资源。


## 59. CI #1610：修正过期的模型加载单元测试（2026-12-30）

- CI Run #1610 / ID `52782062261` 已完成，结果为 failure。第58节修正的 loopback namespace 静态检查现已通过，之前所有资源/模型/地形/建筑静态检查也通过。
- 新失败点是 `LocalAssetSourceTest.modelLoadingAndDownloadsAreDisabled`：测试仍断言 `ENABLE_MODEL_ASSET_LOADING=false` 且模型读取被禁止；但用户最新决定已恢复 GLB/glTF 模型加载和 SHA-256 下载，当前 `LocalAssetSource.java` 实际设置为 true。这是过期测试与已确认产品行为冲突，不应通过关闭模型加载来迁就旧测试。
- 已修改 `app/src/test/java/com/terracore/reactor/LocalAssetSourceTest.java`：测试名改为 `modelLoadingAndDownloadsAreEnabled`，断言模型加载开关及 AK47、Quiver Tree bin、barrel 模型读取许可为 true；保留路径安全、外部资源 namespace 和禁止非运行时资源的测试。
- 本轮测试修改提交：`0ecc131161071e69acf2d58e07bb0467adae002c`。尚未有该提交的 CI 结果；必须等待新的 JVM tests、ARM64 APK 构建、外部资源下载+SHA-256 端到端验证和 Release 步骤完成后再报告结果。Termux Download/ 静态服务映射问题仍未解决，不得把 CI 测试通过等同于手机服务器已兼容。

## 60. CI #1611：模型加载测试修正后的验证进度（2026-12-30）

- 已确认第59节记录的测试修正已进入分支：LocalAssetSourceTest.modelLoadingAndDownloadsAreEnabled 断言 ENABLE_MODEL_ASSET_LOADING=true，并验证 AK47、Quiver Tree .bin、barrel GLB 与纹理路径允许读取。
- 提交：0ecc131161071e69acf2d58e07bb0467adae002c。
- CI Run #1611 / ID 52782769574 当前仍在执行；截至本次记录，前置资源/模型/地形/建筑/树木检查、mesh 优化基准、loopback namespace 静态检查、JVM 单元测试和 PNG 无损优化均已成功；ARM64 Debug APK 构建正在进行。
- APK 构建、外部资源打包策略、GLB/纹理排除、loopback 下载与 SHA-256 端到端验证、APK 签名和 Release 发布尚未完成。不得提供 APK 下载链接或声称构建成功。
- tools/prepare_local_assets.py 当前文件引用 DOWNLOAD_PATHS、ALIASES、MODEL_PACK、EXTRA、PINNED_DOWNLOAD、REQUIRED，但本次读取的完整文件文本中没有这些名称的定义；后续 CI 的 Verify runtime asset packaging policy and Download mapping 步骤会实际运行该脚本，应检查是否触发 NameError，并按实际仓库资源映射修复，不能跳过运行验证。
- Termux 兼容性仍未解决：用户现有资源在 ~/ReactorNativeFPS-Assets/Download/，现有启动命令为 python -m http.server 8080 --bind 127.0.0.1；此静态服务器不会自动生成 APK 所需 SHA-256 manifest，也不会将 Download/ 文件映射到 models/、environment/、textures/。后续必须在不移动、复制、重新下载或要求用户整理现有资源的前提下完成服务端兼容改造和端到端验证。

## 61. CI #1611 失败根因与资源映射白名单修复（2026-12-30）

- CI Run #1611 / ID 52782769574 最终 failure。前置资源与场景检查、loopback namespace 静态检查、JVM 单元测试、PNG 无损优化和 ARM64 Debug APK 编译均成功。
- 失败步骤为 Verify runtime asset packaging policy and Download mapping；tools/prepare_local_assets.py 在 main() 第117行引用未定义的 MODEL_PACK，触发 NameError。后续 APK 排除检查、loopback 下载/SHA-256、APK 内容/签名与 Release 发布均被跳过。虽然 ARM64 APK 编译步骤成功，但该 APK 未完成发布前验证，不可提供为正式下载。
- 已修复 tools/prepare_local_assets.py：补齐 DOWNLOAD_PATHS、ALIASES、MODEL_PACK、EXTRA、PINNED_DOWNLOAD、REQUIRED 定义；MODEL_PACK 仅包含当前运行时实际使用的 11 个白名单模型，EXTRA 仅包含运行时使用的 box、火箭筒和补给箱模型，不扫描/引入整个候选目录，避免把未使用的人工遗迹或建筑模型接入原版世界。Download 匹配支持 AK-47、石斧、石镐和木制储物箱的现有源文件名别名。
- 修复提交：0a6a535c8c17e4f96eda68316da13c0fd28db352（fix: restore explicit runtime asset mapping allowlist）。新 CI Run #1612 / ID 52784118554 已创建，状态 queued；必须确认后续脚本 dry-run、ARM64 构建、APK 外部资源排除、端到端下载校验和 Release 完整通过。
- 本轮没有改变 Termux 用户现有目录和启动命令；Download/ 到 APK 标准 namespace 的运行时服务器映射仍需单独实现和验证。不得要求用户重新下载、复制或整理已有资源。

## 62. CI #1612：资源准备器修复后的重新验证（2026-12-30）

- 修复提交 0a6a535c8c17e4f96eda68316da13c0fd28db352 已触发 CI Run #1612 / ID 52784118554；当前状态 in_progress。
- 截至本次检查，前置模型/资源/地形/建筑/树木检查、mesh 优化基准、Java 与 Android 环境准备已通过；当前处于 Android SDK 组件安装阶段，loopback 静态检查、JVM tests、ARM64 APK build、资源准备器实际 dry-run、APK 外部资源排除、loopback SHA-256 端到端测试及 Release 发布尚待执行。
- 本次不把 CI 进行中当作成功；需检查实际运行结果，尤其确认 MODEL_PACK NameError 已消失，并验证 REQUIRED 资源映射完整。


## 63. CI #1612 失败根因与 glTF .bin 校验修复（2026-12-30）

- CI #1612（run ID `52784118554`）最终失败；ARM64 Debug APK 编译、运行时资源映射、APK 中排除 GLB/贴图等步骤均通过。
- 失败步骤为 `End-to-end loopback external game-content download and SHA-256 test`。日志明确报错：`Unsafe or unsupported manifest path: models/vegetation/quiver_tree/quiver_tree_02.bin`。
- 根因：`tools/local_asset_server.py` 的 `MODEL_SUFFIXES` 已允许 `.bin`，但 `tools/termux_resource_smoke_test.py` 的 manifest `SUFFIXES` 未包含 `.bin`，导致 glTF buffer manifest 路径被客户端测试拒绝；这不是资源缺失，也不是 APK 编译失败。
- 已修改 `tools/termux_resource_smoke_test.py`：加入 `.gltf` 与 `.bin` 后缀，并将 `.bin` 限制在 `models/` 命名空间内，保留原有路径穿越与命名空间校验。
- 修复提交：`7775f711010880a0a143de7a850b508f45caa415`（`fix: allow glTF binary buffers in resource smoke test`）。
- 修复触发 CI #1613（run ID `52785404990`，commit `7775f711010880a0a143de7a850b508f45caa415`）：https://github.com/Hivber/ReactorNativeFPS/actions/runs/52785404990。最新查询状态为 `in_progress`；初始化、资产检查、glTF buffer/texture 引用检查和本地资源工具语法检查已通过，正在执行 KTX2 pipeline 验证；loopback 下载/SHA-256、APK build、签名和发布仍待执行。
- Termux 现有 `python -m http.server` 与自定义 manifest/虚拟映射协议仍需后续单独兼容；CI loopback 成功不等于用户手机端到端实测成功。
- 当前没有由此修复 commit 产生并验证的正式 APK 下载链接；不得提供旧 release APK 代替。


## 64. CI #1613 全流程通过并发布 ARM64 APK（2026-12-30）

- CI Run #1613 / ID `52785404990`，提交 `7775f711010880a0a143de7a850b508f45caa415`，最终状态 `completed / success`。
- 全部 32 个主要步骤通过：资源与模型审计、glTF buffer/texture 引用、工具语法、KTX2、Filament/native 初始化、树木扫描、地形与建筑测试、loopback namespace 检查、JVM 单元测试、ARM64 Debug APK 构建、运行时资源映射、APK 中排除 GLB/图像资源、loopback 文件下载及 SHA-256 端到端验证、APK 内容/ARM64/R8 检查、签名与 Release 发布。
- 第63节中 Quiver Tree `.bin` manifest 路径拒绝问题已通过提交 `7775f711010880a0a143de7a850b508f45caa415` 修复：smoke test 允许 `models/` 命名空间中的 `.gltf` 与 `.bin`，并继续执行安全路径校验。
- GitHub Release tag：`android-latest`；Release 页面：https://github.com/Hivber/ReactorNativeFPS/releases/tag/android-latest
- 已发布原始 APK（不是 Actions ZIP）：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- APK 大小：16,855,607 bytes；Release API 报告 SHA-256：`a3f928f1799b9bfa2586911d2c755afb496b1652dea9c828023fa29abfe43b36`。校验文件：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk.sha256
- APK 保留启动所需音频、VFX、Filament 材质/IBL、HDR 等非 GLB/非图像运行时资源，并内置初始 AK-47、石斧和石镐；GLB 模型与图像纹理由 Termux loopback 外部资源服务器提供。
- 重要限制：CI 的 loopback 下载与 SHA-256 端到端测试通过，证明 CI 测试服务器/客户端协议兼容；尚未证明用户手机上既有 `python -m http.server 8080 --bind 127.0.0.1` 的静态服务器能提供客户端要求的 `manifest.json` 和 SHA-256 元数据。手机端服务器兼容与真机安装、首次启动、模型加载仍须独立验证，不得将 CI 成功等同于真机验证成功。
- 下一步：用户可安装上述 APK；后续优先解决 Termux 现有 Download 目录与客户端 manifest/标准资源 namespace 的兼容，不要求用户重新下载、复制或整理资源；再进行真机启动、模型/纹理下载与首帧检查。

## 65. 取消 manifest 强制依赖，改为按需直接下载资源（2026-12-31）

### 用户决定
- 用户明确要求更改资源加载方式：游戏不再要求服务器提供或预先生成 `manifest.json`，而是按需从同设备 Termux HTTP 服务直接请求模型、glTF、buffer 和图像纹理。
- 不要求用户重新下载、复制、移动或整理已有资源；既有资源根目录为 `~/ReactorNativeFPS-Assets`，原始文件在 `Download/`。

### 本轮代码修改
- `LocalAssetSource.java`：移除 manifest 获取、解析和必需检查；启动预检改为对 `http://127.0.0.1:8080/` 发 HEAD 请求；外置资源按规范路径逐个 GET；保留路径穿越检查、响应大小上限、Content-Length 检查、下载进度、重试和应用私有缓存。
- 下载完成后客户端本地计算 SHA-256 并将指纹写入缓存 sidecar，缓存命中时重新计算比对，发现缓存损坏则重新下载。注意：该指纹只用于本地缓存完整性，不是服务器提供的可信哈希，也不能证明远端资源来源真实性。
- `tools/local_asset_server.py`：改为直接资源服务器。对游戏请求的标准资源路径，优先提供资源根目录中的同路径文件；否则使用 `prepare_local_assets.py` 中既有的显式别名/文件名索引，从现有 `Download/` 递归定位源文件并直接返回，不复制、不移动、不哈希、不生成清单。重复 basename 返回 409，缺失资源返回 404；`/manifest.json` 明确返回 404，因为新协议不再使用它。
- `tools/termux_resource_smoke_test.py` 与 Android CI workflow 已改为验证直接 GET、服务器 HEAD、缺失 manifest 不影响协议，以及 Download 子目录中的虚拟路径映射。
- `MainActivity.java` 启动提示和日志不再称为“资源清单校验”。

### 新的 Termux 启动方式
- 云端仓库操作不能启动用户手机上的进程。用户需先更新手机上的 ReactorNativeFPS 仓库，然后在 Termux 执行：
  ```bash
  cd ~/ReactorNativeFPS || exit 1
  git pull origin stable/reactor-nativefps-baseline
  python tools/local_asset_server.py --root ~/ReactorNativeFPS-Assets --port 8080
  ```
- 保持服务进程运行，再启动游戏。无需运行 `prepare_local_assets.py`，无需制作 manifest，也无需修改现有 Download 文件。
- 旧的 `python -m http.server` 命令不会执行仓库的 Download 虚拟映射逻辑；本次新协议要求运行上述项目服务器脚本。项目服务器直接按请求查找 Download 资源，不会执行资源准备/复制流程。

### 验证边界与后续
- 本次提交会触发 CI；必须检查 Python 工具语法、JVM tests、ARM64 APK build、直接资源 GET 端到端测试、APK 签名和 Release 结果后再报告。
- CI 测试通过不等于手机 Termux 真机验证通过；还需确认用户设备上仓库已更新、项目服务器可启动，且 APK 能按需获取实际资源。
- 不得将本地缓存 SHA-256 指纹描述为服务器端可信 SHA-256 校验；若以后需要来源真实性校验，需另行引入可信签名/哈希来源。

### CI 修正记录
- CI #1619（run ID 52788584833）在 Verify loopback resource namespace parity and non-destructive preparation 失败；原因仅为静态断言要求服务器源码直接包含 models/ 字面量，而服务器当时委托共享白名单函数判断 namespace。不是 Android 编译或资源下载测试失败；后续步骤因此被跳过。
- 已在 tools/local_asset_server.py 明确声明并检查 models/、environment/、textures/ 前缀，修复该 CI 断言，同时保留共享白名单校验。
- 修复提交：9c6e89c7d637d031712ddfdf1323b71503e9996c；CI #1620 / run ID 52789073487 已排队。必须等待 #1620 完整验证后才能提供新 APK 或声称通过。

### CI #1620 失败根因及直接下载流修复（2026-12-31）
- CI #1620 / run ID 52789073487 最终 failure，失败步骤为 End-to-end loopback direct game-content download test。原始日志显示 Python 3.14 的 `http.client.IncompleteRead: IncompleteRead(0 bytes read, 1828928 more expected)`，服务端已发送完整 Content-Length，但响应体未写出。
- 根因已定位：`tools/local_asset_server.py` 的 `Handler` 继承 `BaseHTTPRequestHandler`，却调用了仅由 `SimpleHTTPRequestHandler` 提供的 `self.copyfile()`。该调用不存在，响应头已发送后处理线程抛出 AttributeError，客户端收到 0 字节响应体。这是服务端实现错误，不是 Download 资源缺失或 APK 编译问题。
- 已改为导入 `shutil` 并使用 `shutil.copyfileobj(stream, self.wfile, length=1024 * 1024)` 流式发送文件，保留 Content-Length、HEAD/GET、路径限制及资源映射逻辑。
- 修复提交：`b81463cfe79d216d618b02137a83a67352aa6297`；CI #1621 / run ID `52790231586` 已启动，当前处于 KTX2 pipeline 验证阶段，前置资产检查、glTF 引用检查和 Python 工具语法检查已通过。CI 触发后的 gpt.md 记录提交为 `37aff4d8810cd868533413e188cd32503a55fe95`（仅文档，不触发新 CI）。需要验证大文件（本次失败请求预期 1,828,928 bytes）完整传输、所有 smoke test 路径、ARM64 APK build、APK 排除策略、签名和 Release。
- CI #1620 失败后没有可发布的新 APK；此前 Termux 服务器启动成功只证明监听与资源索引初始化，不证明 GET 响应体传输正确。用户手机当前服务器需在后续新提交 CI 通过后重新 `git pull`，再重启进程。



## 66. CI #1621 全流程通过并更新 ARM64 APK（2026-12-31）

- CI Run #1621 / ID `52790231586`，目标分支 `stable/reactor-nativefps-baseline`，提交 `b81463cfe79d216d618b02137a83a67352aa6297`，最终 `completed / success`。
- Build job 的所有步骤均成功，包括 KTX2、资源/模型与 glTF 引用检查、JVM 单元测试、ARM64 Debug APK 构建、APK 外置 GLB/图像资源策略、loopback direct GET 端到端测试、APK 内容/ARM64/R8 检查、签名校验和 GitHub Release 发布。
- 已修复 `tools/local_asset_server.py` 响应体未发送问题：`BaseHTTPRequestHandler` 不提供 `self.copyfile()`，改用 `shutil.copyfileobj(stream, self.wfile, length=1024 * 1024)`；大文件下载端到端测试现已通过。
- GitHub Release tag `android-latest` 已更新，target commit 为上述 `b81463c...`；Release 页面：https://github.com/Hivber/ReactorNativeFPS/releases/tag/android-latest
- 原始 ARM64 Debug APK（直接 APK，不是 ZIP）：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk
- APK 大小：16,855,600 bytes；GitHub Release API digest：`sha256:d86b4c5f3ba75ce19f5dd75ae6bb38348a649390c498895353d4376f3617dbe5`。校验文件：https://github.com/Hivber/ReactorNativeFPS/releases/download/android-latest/ReactorNativeFPS-Android-ARM64-Debug.apk.sha256
- Actions 页面：https://github.com/Hivber/ReactorNativeFPS/actions/runs/52790231586
- 设备端操作提醒：用户手机上的 Termux 仓库此前拉取到 `03c2788`，尚未包含本次服务器流修复提交 `b81463c`。安装此 APK 前/后，需在 Termux 的游戏仓库执行 `git pull origin stable/reactor-nativefps-baseline`，停止旧服务器进程，再从原有资源目录启动新版：`python tools/local_asset_server.py --root ~/ReactorNativeFPS-Assets --port 8080`。不需要重新下载、复制、移动或整理现有资源。
- 验证边界：CI 全流程与 CI 端到端下载已成功；尚未确认用户设备已安装该 APK、Termux 已更新并重启新版服务，也未完成真机首次启动/资源加载验证。不得将 CI 成功表述为真机验证成功。


## 67. 用户新增 UI、迷雾、卡顿与死亡流程强制要求（2026-12-31）

- 用户明确要求：HUD 状态栏中的生命值、口渴值、饥饿值不需要任何底灰色 UI；不得给这三类状态值添加灰色背景面板/底板。
- 用户明确要求：游戏内不应存在迷雾。后续应审计并移除雾效来源，不能用雾遮挡远景或掩盖场景加载边界。
- 用户报告存在明显卡顿。将其列为优先级性能缺陷，必须通过帧时间和 CPU/GPU/锁竞争/资源加载等实测定位，不能仅凭主观推测或降低分辨率掩盖。
- 用户报告死亡后无法复活。死亡状态机必须具备可用的复活/重生路径；死亡 UI 被明确评价为极其劣质，要求重新设计，而不是在旧 UI 上小修小补。
- 用户要求先全面参考网络上的游戏 UI，再决定并彻底重写项目 UI。执行时应研究与本项目功能相关的移动 FPS、生存游戏、开放世界游戏界面，至少覆盖 HUD、背包/容器、设置、暂停、加载、死亡/复活等场景；记录来源、设计模式、优缺点，再形成统一设计规范和原创实现。不得复制第三方专有美术或逐像素照搬。
- “参考网络上所有游戏 UI”作为全面调研要求理解，不应虚称穷尽互联网上每一款游戏；应尽可能广泛、相关且有出处地研究。
- UI 视觉仍遵守项目既有方角/硬边军事工业风格；本节新要求覆盖任何与其冲突的旧 UI 描述。状态栏无灰底这一要求尤其不可被半透明灰色底板变相违反。
- 后续实施顺序：①网络 UI 调研并整理引用；②审计当前 UI 架构/所有界面；③制定统一 UI 规范与界面清单；④重写 HUD、背包/容器、设置、暂停、加载、死亡/复活等界面；⑤排查死亡状态机并实现可复活；⑥定位和修复明显卡顿；⑦审计并彻底移除雾效；⑧运行单元/静态/Android CI 测试并明确设备验证边界。
- 本轮仅更新并保存需求，不代表已完成网络调研、UI 重写、复活修复、卡顿修复或雾效移除；以上事项均待后续实际源码审计与实现验证。



## 68. UI 网络参考初步调研与源码审计（2026-12-31）

### 网络参考（第一轮，后续继续扩展）
1. Unity 官方《Video Game UI Basics: How Menus, HUDs, and Feedback Help Players》：先列出玩家输入/游戏输出，再按频率和重要性分级；高频关键状态放在易扫视位置；输入必须有即时视觉/声音反馈；减少非必要元素。https://unity.com/blog/video-game-ui-ux-basics
2. Apple 官方《Designing for games》：保证文本对比度和可读性、触控目标尺寸、不同屏幕比例的自适应布局；避免固定坐标布局；重要信息不能只依赖颜色表达。https://developer.apple.com/design/human-interface-guidelines/designing-for-games
3. Game Developer《The Long Dark: Survival game HUD UI》：生存状态信息应按语义分区；环境/状态变化可采用情境化提示；生命、饥饿、口渴等关键状态应可快速辨识；红色留给危险/受伤等高优先级反馈。https://www.gamedeveloper.com/design/long-dark-survival-game-hud-ui
4. RocketBrush《What Is a HUD in Games?》：Call of Duty: Mobile 的移动 FPS 信息布局案例——小地图/比赛状态在顶部，武器与弹药在底部，移动/瞄准/射击触控分布于屏幕边缘。https://rocketbrush.com/blog/designing-practical-and-pretty-hud-in-video-games
5. Arthur de Padua《Survival Game UI》：生存游戏 UI 应先审计旧界面，再建立统一 design system/style guide；背包、医疗状态、设置、HUD、径向菜单需要一致的尺寸和交互标准。https://arthurdepadua.com/2024/survival-game/
6. Apple WWDC24《Design advanced games for Apple platforms》：移动触控按钮优先采用足够大的触控热区（常规目标约 44×44 pt），避免关键操作因热区过小而误触。https://developer.apple.com/videos/play/wwdc2024/10085/
7. GameDesignSkills《Survival Game Design》：生存 HUD 需围绕生命、耐力、饥饿、口渴等必要状态取舍；避免永久显示不必要信息，保持极简。https://gamedesignskills.com/game-design/survival/

### 第一轮源码审计（目标分支 HEAD：f1d97859403321829ea03ee097f8c1ea18e523ab）
- `MainActivity.java`（blob `a0c4430f34045292431c7008a82324936582143d`）将 `HudView`、`LoadingView` 等界面以内嵌 View 类实现；HUD 不是独立设计系统。当前生命/饥饿/口渴区域在 `HudView.onDraw()` 中直接绘制一个 `0x70202a30` 半透明底色的圆角矩形（`drawRoundRect`），正是用户明确不需要的灰底 UI；需要在整体 HUD 重写时移除，而非仅换色。
- `GameSettingsView.java`（blob `1861948b75e4cbc51f441ca6ebffc9a22c83b0f5`）是独立 Canvas 自绘设置页；`StartMenuView.java`（blob `f87a9713a613ad3d8f9b8c0dca3f053058a13280`）也使用 Canvas 自绘，说明目前各界面尚未共享统一组件/布局系统。
- `FilamentGameView.java`（blob `bca2f8068105f25304eb6aae61a02797cb9afcc6`）明确启用了 Filament 雾效：`FogOptions.enabled=true`、distance 24m、cutOffDistance 650m、maximumOpacity 0.68、density 0.012，并调用 `filamentView.setFogOptions(worldFog)`。这是“迷雾不应该存在”的直接源码根因，需移除/禁用此配置并检查其他雾效入口。
- 同一渲染类已有 frame callback CPU 时间、frame statistics、world sync 分段计时等监测字段；后续应利用现有监测并补充 GPU/帧间隔尖峰/锁等待等数据，而不是盲目调低画质。用户要求保持 100% 渲染分辨率。
- `reactor_native.cpp`（blob `fc4bcef54f32a02417a87ce25ff82e08aa05d4aa`）中 `updateGameSimulation()` 在 `playerHealth<=0` 时只推进最长 2.5 秒的死亡镜头动画、清除触控并直接 return；JNI 的 `nativeTouch` 与 `nativeControl` 在死亡状态也直接拒绝输入。当前可见代码路径没有玩家死亡后的复活/重生入口，因此死亡后无法操作是状态机/输入门控层面的真实缺陷，不只是死亡 UI 美术问题。
- `MainActivity.java` 当前是单 Activity + LOBBY/LOADING/GAMEPLAY 状态机，这个既有架构决策应保留；UI 重写不等于替换游戏引擎或破坏启动架构。

### 第一轮设计结论（不是最终规范）
- 生命/饥饿/口渴采用无底板叠加式 HUD，靠图标、数值/短条、明暗对比和危险状态变化保证可读性，不加灰色底板。
- 战斗 HUD 需围绕拇指触达区组织，顶部信息、底部武器/弹药、左右边缘移动与战斗操作分区；同时保留真正的多点触控。
- 生存状态、战斗信息、交互提示、临时拾取/伤害反馈分层；非关键提示按情境出现/淡出，避免永久占据视野。
- 所有界面建立统一的字体层级、颜色语义、间距、直角边框、控件状态、触控热区和屏幕比例适配规范；保留用户确定的硬边军事工业风格。
- 死亡界面应提供清晰的死亡原因/状态、可执行的复活/重生操作和必要的等待/确认反馈；具体规则仍需结合当前存档与物品掉落逻辑审计后确定，不能擅自改变死亡惩罚。
- 以上仅是初步参考与静态源码审计；尚未完成 UI 全面重写、死亡/复活实现、雾效移除、卡顿修复、设备实测或 CI 验证。下一步应继续完整审计背包/容器/建筑/加载/暂停/死亡 UI 和帧时间热点，再分阶段实施。



## 69. UI 参考研究与第一阶段实际修复（2026-12-31）

### 网络调研补充与设计结论

本轮扩展检索并建立独立设计文档：`docs/UI_REDESIGN_SPEC.md`。参考来源与可借鉴模式：

1. Game Developer《The Long Dark: Survival game HUD UI》：生存状态按语义分组，关键生存指标可快速发现；情境提示减少常驻 HUD 杂讯；危险颜色保留给高优先级状态。
   https://www.gamedeveloper.com/design/long-dark-survival-game-hud-ui
2. Activision《Getting a Grip on the Call of Duty: Mobile Controls》：移动与视角拖动分区，战斗控制与辅助功能围绕触屏可达性布局；大逃杀 UI 包含罗盘、装备和复活交互。
   https://blog.activision.com/call-of-duty/2019-10/Getting-a-Grip-on-the-Call-of-Duty-Mobile-Controls
3. Facepunch/Rust 官方 UI 更新：物品信息、库存、制作界面采用统一交互模式；设置分类和搜索改善导航；物品详情可提供模型预览与动作。
   https://rust.facepunch.com/news/harder-core
4. Unity《Video Game UI Basics》：按重要性和变化频率排列信息，使用明确 affordance，输入必须有即时反馈，并减少不必要元素。
   https://unity.com/blog/video-game-ui-ux-basics
5. Game Developer《Death and Consequence in Game Design》及《Designing Player Death》：死亡惩罚应符合游戏体验，提供合理玩家能动性，避免无意义挫败。
   https://www.gamedeveloper.com/design/death-and-consequence-in-game-design
   https://www.gamedeveloper.com/design/designing-player-death-using-intention-and-meaning-to-add-depth
6. GDC《The Gamer's Brain》：可见按钮必须让玩家清楚知道如何触发；死亡界面应使重生动作和触控区域一致。
   https://media.gdcvault.com/gdc2016/Presentations/Hodent_Celia_TheGamersBrain.pdf
7. Rust 官方更新还体现库存物品详情、制作与设置界面的组件统一；该研究只借鉴交互规律，不复制素材、图标或像素布局。

不能字面穷尽互联网所有游戏 UI；应持续覆盖与项目功能相关的移动 FPS、生存、开放世界游戏及具体界面类型。所有最终设计均须原创。

### 当前源码确认的真实问题

以本轮操作前目标分支实际源码为准：

- `MainActivity.java` 的 HUD 为单体 Canvas 绘制。生命/饥饿/口渴共用灰色半透明圆角底板，且每条状态条还有灰色轨道，违反用户明确要求。
- `FilamentGameView.java` 明确启用了 Filament FogOptions：distance=24、cutOffDistance=650、maximumOpacity=0.68、density=0.012，并调用 setFogOptions；这是明确迷雾来源。
- 死亡时 native updateGameSimulation() 进入 playerHealth<=0 分支并停止正常模拟；Java 端死亡触摸只把触点记为 control 12，没有调用任何重生动作；nativeControl 在 playerHealth<=0 时直接 return。因此原代码没有可工作的复活通路。
- 现有 Filament 帧循环已采集 callback CPU、world sync、player/animal/building sync、tree culling、render submit、GPU frame timing 等指标，并每 5 秒输出统计；动态分辨率开关仍受 ENABLE_DYNAMIC_RESOLUTION 控制，scale min/max 均为 1.0。当前明显卡顿的具体根因尚未由目标设备数据确认，不得臆断。
- MainActivity.HudView 是大型单体实现，HUD、背包、容器、建造、死亡等职责混合；完整 UI 组件迁移仍是后续任务。

### 第一阶段代码修改（已提交）

1. `app/src/main/java/com/terracore/reactor/FilamentGameView.java`
   - 删除整段 FogOptions 配置与 setFogOptions 调用。
   - 保留 100% 渲染分辨率设置，不通过降低 scale 处理性能问题。
2. `app/src/main/java/com/terracore/reactor/MainActivity.java`
   - 删除生命、饥饿、口渴状态组的灰色底板和灰色进度轨道，状态文字与彩色填充直接叠加世界画面。
   - 将死亡界面改为直角矩形视觉，明确显示“重生 / RESPAWN”操作。
   - 死亡触摸处理只在按钮矩形区域触发重生，不再吞掉所有点击。
   - 新增 GameRenderer.respawn() JNI 桥接。
3. `app/src/main/cpp/reactor_native.cpp`
   - 新增 nativeRespawn：死亡后回到原世界出生入口坐标 (0,13)，恢复生命值，重置跳跃/移动/输入/换弹/后坐力/相机反馈和模拟计时。
   - 当前保守规则：保留玩家库存、当前饥饿值与口渴值；不擅自引入死亡掉落或物品损失机制。
4. `.github/workflows/android.yml`
   - 增加 Filament FogOptions/setFogOptions 禁止检查。
   - 增加 JNI 重生桥接、重生 UI 和无灰底生存状态 HUD 检查。
5. 新增 `docs/UI_REDESIGN_SPEC.md`
   - 记录研究来源、全局视觉规范、HUD、库存/容器、制作、设置、暂停/加载、死亡/重生规范、UI 架构迁移计划和性能验收标准。

### 提交链

- native 重生：`bad31232f5de55da1641aad6a7a88279c90a2b75`
- Filament 移除雾效：`0ceaded6c65db4db1b7a942d272bbaaf7279ed97`
- HUD/死亡界面与 JNI 接线：`bd14bc3f35cf8883df15116439c7d18e8f599102`
- CI 迷雾与重生/状态栏断言：`0710cd3aae8512699e32e46726b83f489564467f`
- CI 补充无灰底 HUD 和重生检查：`3d1d0369f2290e811339e6c823f3d2616cd5cb01`
- UI 设计规范：`6b5e211dd3dd28e95f08e18a1aa7e4189af8c7db`

### 验证边界与下一步

- 上述代码和设计文档已推送至 `stable/reactor-nativefps-baseline`，提交后已重新读取源码确认对应变更存在。
- CI 已由最后的代码/文档提交触发；当前结果需要继续查询，不得提前记为成功。
- 尚未完成 Android 编译验证、真机死亡/重生验证、HUD 实际观感确认、无雾远景验证和卡顿前后帧时间对比。
- 第一阶段不是完整 UI 重写。下一步必须将单体 HudView 拆分为共享主题/布局、HUD、多用途库存/容器/制作、菜单、死亡界面与 UI 状态层；然后逐屏迁移设置、暂停、加载和管理界面。
- 性能优先检查 UI 每帧重绘与字符串/对象分配、render-thread 同步、树木剔除、资源解码上传、Jolt/建筑锁竞争；用 p50/p95/p99 和帧尖峰实测，不得降低 100% 渲染分辨率。
- 设备端仍需用户安装新 APK 并验证；CI 成功不能替代真机验证。


### 性能审计补充与第一项低风险优化

- `PerformanceMonitor.java` 已有固定容量 600 帧的低分配环形记录，记录 vsync 间隔、实际提交帧间隔、callback CPU、simulation、world sync、culling、render submit，并输出 p95/p99、hitches、render misses、PSS/native heap 和 Jolt lock/move 计时；可导出 CSV。当前不是“没有性能工具”，而是尚未拿到用户卡顿现场的目标设备记录。
- `MainActivity.pollAudio()` 的 HUD 状态刷新频率受 100ms 节流；但 `HudView.onDraw()` 末尾原先无条件调用 postInvalidateOnAnimation()，会让整个 HUD 即使没有状态/输入变化也持续每个显示刷新周期重绘。此处属于可直接消除的冗余 UI 工作。
- 已移除 HudView.onDraw() 末尾的无条件逐帧重绘；状态变化、触控输入、弹道/受击反馈继续触发必要刷新。拾取通知现在按最早到期时间安排下一次刷新，保证过期清理不依赖永久重绘。
- 这项修改减少不必要的 Canvas 重绘与潜在分配，但尚无设备端前后对比数据，不能声称已经解决明显卡顿。下一步仍需导出 performance CSV / logcat，对照 p50/p95/p99、hitches、callback CPU、world sync、Jolt lock 与 GPU timing。
- 对应代码提交：`df485a0061a402164f90325affd2b669a5101636`；设计文档更新提交：将在本次更新后记录。


### UI 方角规范即时落实

- 用户既有规范要求普通 UI 使用直角/方角；本轮将 HUD 功能面板、武器槽、目标状态条、库存方框和缺失图标占位从圆角矩形改为直角矩形。
- 保留圆形/圆弧仅限功能性触控控件（如摇杆/战斗触控区）及模型/弹药图标本身的造型，不将其用于卡片、菜单面板或普通按钮。
- 对应代码提交：`a2d10f885e7ff2a2269f6a4636146eb6c9614ca0`；设计规范更新提交：将在本次更新后记录。


### 重生线程安全修正（重要）

- 复核后发现，第一版 nativeRespawn 若从 Android UI 线程直接改写玩家模拟全局变量，会与 Filament render/simulation thread 并发，存在数据竞争风险。
- 已修正为 JNI 只通过 atomic pendingRespawn 发布请求；updateGameSimulation() 在模拟线程死亡分支内消费请求并执行玩家位置、生命、移动、输入、后坐力、武器状态和爆炸清理。
- 不再在固定步长模拟循环内部重置 simulationAccumulator，避免把当前 fixedStep 扣减成负值或改变下一帧模拟节奏。
- CI 新增断言，确保 pendingRespawn.store(true) 与 pendingRespawn.exchange(false) 两端均存在。
- 相关提交：`a0f00e2e11fc1d105b947084c13c8f495b9c4a7a`（队列化重生）、`02c15c1327a060452d35208407956fee8a70a0e4`（保持 fixed-step accumulator）、`36f4a2e7fee209cb2bd0782f4dff47ec06b5b0e8`（CI 检查）。
- 必须等待 Android CI 和真机测试确认；不能仅凭源码接线声称复活功能已在设备成功。


### 最终 CI 修正与当前运行（2026-12-31）

- CI 对方角 HUD/库存的断言已增加；复核脚本时发现新增 grep 使用了未在该 step 定义的 activity 变量，已补充该变量定义，避免 CI 脚本自身失败。
- 最终 workflow 修正提交：`b68cc54c2db6e33bbdd3d8727380624a72ad4e59`。
- 最新 Android workflow run：#1637，run ID `52794726717`，状态 pending；必须继续检查至 completed，不能视为通过。
- 这一轮代码涉及：无雾、无灰底生存 HUD、方角界面、事件驱动 HUD 重绘、可用且在线程安全的死亡重生请求。完整 UI 组件重写与真机性能/死亡流程验证仍未完成。


### UI 源码结构补充审计（2026-12-31）

- 当前并非所有界面都在 HudView：GameSettingsView.java 已是独立方角设置覆盖层，但目前主要提供画质预设、阴影/AO/泛光/抗锯齿和帧率上限，没有完整的分类设置导航/搜索。
- PerformanceMonitorView.java 已是独立方角性能面板，可显示 P95/P99、>25ms 卡顿帧、未提交帧、callback CPU、模拟、场景同步、剔除、Filament 提交、PSS/native heap，并导出 CSV；GPU 实际耗时目前明确显示尚未取得硬件计时。
- LoadingView 已独立；HudView 仍同时承载 gameplay HUD、背包/制作、容器交互、建造操作和死亡界面。
- 本轮未发现独立的游戏内 Pause Screen；Activity onPause 是 Android 生命周期处理，不能等同于游戏暂停菜单。
- 后续 UI 迁移应保留现有 GameSettingsView / PerformanceMonitorView 的有用职责并统一主题/布局，而不是重复创建同功能视图。必须补齐 Pause Screen、分类设置/搜索和独立 Inventory/Container/Crafting/Death screens。


### CI #1637 失败根因与复活桥接修复（2026-12-31）

- 继续检查 CI #1637（run ID `52794726717`）完整日志，发现前一轮的重生代码存在实际 Java 编译错误：`HudView` 中 `game` 的类型为 `FilamentGameView`，但调用了不存在的 `game.respawn()` 方法。故 :app:testDebugUnitTest 编译阶段失败，后续 APK 构建步骤均被跳过。此前将此轮描述为“已接通可用复活”是不准确的；修复前不应宣称功能可用。
- 根因是 nativeRespawn JNI 方法实际声明在 `MainActivity.GameRenderer`，而 HUD 持有的是 `FilamentGameView`。
- 已新增 `MainActivity.requestRespawn()`，由 Activity 将请求转发到现有 `audioBridge.respawn()`；新增 `FilamentGameView.respawn()` 委托到 Activity；HUD 原有 `game.respawn()` 现在有真实 Java 调用链。
- 相关提交：`20f5a472c84fd1d4e80892bf009486cce27e8770`（Activity bridge）、`83a6eade68c141647133bcab332afa113edbe58b`（FilamentGameView bridge）。
- 上述两个提交各自触发的 CI #1638/#1639 被后续 push 的 concurrency 策略取消；尚未取得修复后的完整构建验证。下一步在 CI 中增加 bridge 断言，并等待最新单次构建完成。


### 复活 Java 编译链修复 + 共享 UI 主题第一步（2026-12-31）

- CI #1637 日志确认的编译错误已修复：MainActivity.requestRespawn() -> FilamentGameView.respawn() -> MainActivity.GameRenderer.respawn() -> nativeRespawn()，native 请求在模拟线程消费。修复提交：`20f5a472c84fd1d4e80892bf009486cce27e8770`、`83a6eade68c141647133bcab332afa113edbe58b`。
- CI 新增完整 Java bridge 静态断言，防止 HUD 到 native 的重生方法链再次断开；workflow 提交将在本节更新后记录。
- 新增 `GameUiTheme.java`：集中定义方角 UI 色彩、矩形绘制、文字层级和按钮绘制原语。已将 `GameSettingsView.java` 的绘制方法迁移到共享主题，不再拥有独立的按钮/文字/矩形实现。
- 主题提交：`8082f9a4779ca321203fb57e7b1518f9c553147c`；设置界面迁移提交：`c1c35dd26511f0a200b6452aa899d8638b2bd399`。
- 因为连续 push 触发 GitHub Actions concurrency cancel-in-progress，桥接修复中间 run #1638/#1639 和包含主题提交的 run #1644 均被取消；这些 run 不构成编译验证。等待最后一次 workflow push 的 run #1645（或实际最新编号）完成，才可判断。
- 当前 UI 重写进度：共享主题建立并先迁移设置界面；HudView 中的背包/制作/容器/死亡仍待拆分。此项只是架构迁移第一步，不等于全面 UI 重写完成。


### 最新 CI 状态校正（2026-12-31）

- Java 重生桥接和共享 UI 主题代码均已合入目标分支；CI workflow 增加桥接完整性与 GameUiTheme 被 GameSettingsView 实际采用的断言。
- 对应 workflow 提交：`c8eee1cb7c818e85c48550e11739b254ccb9a77b`。
- Android workflow #1648（run ID `52796576204`）在 KTX2 工具验证步骤期间被取消，未执行 JVM 编译或 APK 构建。该结果既不是成功，也没有新的编译错误证据。
- 尝试通过 GitHub API 重跑该已取消 job，API 未提供可用重跑（run 已不可重试）。本次 gpt.md 更新将触发新的完整 push workflow；以最新 run 为准，期间不再追加无关 push，避免并发取消。
- 新增共享主题尚只迁移 GameSettingsView；StartMenuView、PerformanceMonitorView、DeathScreenView 和 MainActivity.HudView 仍需统一迁移。LoadingView 的实际实现位置仍需从 MainActivity 内部类/其他文件继续定位。


### 独立死亡/重生界面拆分与第二阶段 UI 迁移（2026-12-31）

#### CI 故障根因与当前接线

- 已读取失败的 CI #1637（run ID `52794726717`）完整构建日志：`MainActivity.java:921` 调用 `game.respawn()`，当时 CI checkout 的 `FilamentGameView` 未提供该方法，导致 `compileDebugJavaWithJavac` 编译失败。不是 NDK/JNI 或设备问题。
- 当前分支的真实调用链已补齐并再次核实：`HudView/DeathScreenView -> FilamentGameView.respawn() -> MainActivity.requestRespawn() -> GameRenderer.respawn() -> nativeRespawn()`；native 层通过 `pendingRespawn` 原子请求，在模拟线程中执行重生状态切换。
- #1637 的失败必须保留为历史失败记录，后续 CI 必须重新编译验证；#1638–#1652 中间 run 因 push 触发 concurrency cancel-in-progress 被取消，不构成通过证据。

#### 已完成的独立 UI 组件拆分

- 新增 `app/src/main/java/com/terracore/reactor/DeathScreenView.java`。死亡标题、恢复信息、重生按钮绘制和触摸处理已从 MainActivity.HudView 拆出；HudView 不再绘制死亡界面，也不再负责死亡状态下的按钮触摸分支。
- `MainActivity.launchGameplay()` 将 DeathScreenView 作为独立顶层 overlay 加入 root；`pollAudio()` 在 HUD 状态快照变化时读取死亡状态，并通过 View.post 切回 UI 线程更新 overlay 可见性，避免从 Filament/render callback 直接改动 View 层级。
- DeathScreenView 的重生按钮调用 `game.respawn()`；按钮按下态、请求等待态和实际触摸命中矩形已对齐。只有 native 接受请求才显示“正在返回世界…”，实际隐藏界面仍等待生命值快照恢复。
- 死亡界面现采用更完整的信息层级：危急状态标签、死亡标题、重生位置（世界出生点）、背包保留状态、直角重生按钮、饥饿/口渴状态保留说明。没有虚构掉落惩罚或额外恢复机制。
- DeathScreenView 使用现有 `GameUiTheme` 共享颜色、矩形、文字绘制原语；`GameSettingsView` 已经使用相同主题。新增危险边框、危险文字和按钮文字色彩 token。
- CI 增加独立死亡界面类、native 重生请求、UI 状态绑定和 HUD 不再包含死亡文案的检查。

#### 本轮修改文件与提交

- `MainActivity.java`：独立死亡 overlay 创建与状态更新；移除 HUD 内死亡绘制/触摸逻辑。提交 `86e955c0ed65dd391ec21ff345f94349fddb9b13`。
- `DeathScreenView.java`：新增独立死亡/重生视图。提交 `2e4ad3b2f9bfb353314f32781ae2cc2cd8133fc8`；共享主题迁移 `f3d44ea9cc833fc50f3d4de483ac27568e664335`；版式改进 `9cca31ece0349f129e12be5d16c225c53f5f6b83`；按钮命中区域对齐 `a961bf2ce2238dd36163967f1a893921ac98e790`。
- `GameUiTheme.java`：新增死亡 UI 色彩 token。提交 `d53978b1934df674e1444b34bc53686d10d95e14`。
- `.github/workflows/android.yml`：增加 DeathScreenView 集成/独立性断言。提交 `6e16c39d53f7851f16aba335dc1bac6664170f12`。
- `docs/UI_REDESIGN_SPEC.md`：更新组件拆分状态和死亡界面设计。提交 `2527a03aa097a611e74318932551323ae33f5c46`。

#### 验证状态与下一步

- 逐文件回读确认：DeathScreenView 存在；MainActivity 创建 overlay 并在 UI 线程更新可见性；HudView 中不再出现死亡标题或原死亡按钮触摸区域；死亡按钮命中区域与新绘制区域一致；共享主题方法/颜色 token 均存在；CI 静态断言已更新。
- 最新代码/CI 检查提交为 `6e16c39d53f7851f16aba335dc1bac6664170f12`；随后文档提交 `2527a03aa097a611e74318932551323ae33f5c46` 会触发新的 Android workflow，必须以该文档提交对应的最新 run 结果为准。
- 当前尚未取得这轮新代码的完整 CI 成功结果、APK 发布结果和真机死亡/复活验证。不得将旧 run 或静态检查视为通过。
- UI 全面重写仍在进行：下一步拆分 Inventory/Container/Crafting，建立统一 GameUiState 与响应式 layout；补齐 Pause Screen、分类设置/搜索；再把 HudView 拆成仅处理 gameplay HUD 与多点触控的 HudOverlayView。
- 卡顿仍需目标设备性能 CSV / logcat 和 p50/p95/p99 前后对比；本轮只确认减少了无效 HUD 重绘，没有声称真机卡顿已解决。


### 共享 UI 主题扩展迁移（2026-12-31）

- 完成 `GameUiTheme` 的死亡/危险语义色补全（DANGER_BORDER、DANGER_TEXT、TEXT_ON_ACCENT），使现有 DeathScreenView 对共享主题的引用完整。
- MainActivity.HudView 的通用矩形绘制、库存矩形和库存文字现已委托 GameUiTheme。
- StartMenuView 的文字、面板和按钮绘制已迁移到 GameUiTheme（保留大厅专用的 condensed display typography）。
- PerformanceMonitorView 的矩形与文字绘制已迁移到 GameUiTheme。
- GameSettingsView 已迁移；DeathScreenView 从创建时即使用 GameUiTheme。
- 当前共享主题覆盖 HUD/库存、设置、启动大厅、性能面板和死亡界面的基础绘制原语。仍未完成完整屏幕组件拆分、分类设置/搜索、游戏暂停界面，以及容器/制作从 HudView 中独立出来。
- 本轮新增/修改提交：`6ec6a7160917af3f056d576ece4c8e595969d77a`（死亡主题颜色）、`fd85e71b4745b203d157a93d106f3b1fea9b10cc`（HUD/库存）、`549a14b71d93d9e27c2a5682b85c44d34013f91d`（窄体字原语）、`8f15113b97ed47a3e4b4b7a412662723659d1295`（大厅）、`af843346a893c42723fbdad32202fff343494841`（性能面板）。
- 上述提交尚未获得完整 CI 验证；下一次只触发一次最新 Android workflow，等待 JVM 测试、ARM64 APK 构建和发布步骤全部完成。


### 补充 UI 网络调研与最新源码状态校正（2026-12-31）

新增参考：
- PUBG MOBILE 官方帮助中心：按 Classic / Arena Team 模式配置独立 HUD 控件位置，可保存/复制布局。https://pubgmobile.helpshift.com/hc/en/3-pubg-mobile/faq/280-i-want-to-change-the-location-of-the-control-key/
- Once Human 官方移动版 FAQ：强调“streamlined, never stripped-down”；移动端采用可快速访问的 radial menu、拾取/工具智能辅助，以及可自定义/隐藏模块的 modular HUD。https://www.oncehuman.game/news/update/20250423/40780_1229512.html
- DayZ UI 文档：强调最少常驻 UI、以沉浸为目标；Gameplay HUD 仅保留关键状态，Inventory 划分 Vicinity、Character、Hands、Inventory，并支持拖放与快捷栏。https://dayz.wiki.gg/wiki/User_Interface
- DayZ 官方 Survivor Manual：库存布局明确包含附近物品、角色、手持物、背包、附件槽和 10 格快捷栏。https://cdn.akamai.steamstatic.com/steam/apps/221100/manuals/DayZ_Public_Alpha_Manual.pdf#page=7

新增设计结论：
1. 移动 HUD 应有布局编辑/保存能力，并按游戏模式保存配置；控件大小、位置与触控区独立配置。
2. 可把背包/建造/快捷操作放进快速访问层，但不应把高频战斗输入隐藏进多层菜单。
3. 生存 HUD 采用低干扰常驻状态；库存屏幕按附近物品、角色/装备、手持物、背包、容器/附件、快捷栏分区。
4. 交互提示和自动拾取应可控，避免重复弹窗和过多 HUD 卡片。
5. 不复制 PUBG/Once Human/DayZ 的图标或布局；提取模式后按 ReactorNativeFPS 方角规范原创实现。

### UI 架构现状校正（以最新源码为准）

- 先前章节“尚无独立游戏内暂停界面”已过时。最新代码已有 `PauseScreenView.java`，MainActivity 创建并集成暂停覆盖层，包含暂停按钮、继续游戏和设置入口；Activity 返回键会切换暂停状态。实际实现优先于旧审计记录。
- `LoadingView` 是 MainActivity 内部类，不是独立 `LoadingView.java` 文件。
- 当前仍缺完整的 Inventory/Container/Crafting 独立界面与统一 GameUiState；GameSettingsView 仍以画质选项为主，分类设置/搜索待实现。
- 最新暂停按钮触觉/按压反馈代码提交：`514467ea399631246a90e366d6568fe55b7a4b13`。
- 近期 UI 共享主题重复定义问题：CI #1671 发现 DANGER_BORDER / DANGER_TEXT / TEXT_ON_ACCENT 重复；提交 `3bde104f518e287b454723b364cd050845ca1370` 已删除重复定义，workflow 增加唯一性检查提交 `ce1cb0436b50b31b885f60cc33e687fd26e56c26`。
- CI #1671 的 Java 编译失败已定位为重复常量；#1672/#1673 因后续 push 的 workflow concurrency 被取消。当前最新代码提交 #1674 对应 run `52799184994`，待查询最终结果。

### CI 并发取消策略

- 当前 workflow 使用 `concurrency.group=android-apk-${{ github.ref }}` 与 `cancel-in-progress: true`。连续提交时，旧的 pending run 可能晚于新 run 启动并取消新 run，造成反复无有效验证。
- 将策略改为 `cancel-in-progress: false`：保持同分支最多一个运行中和一个最新 pending，避免旧任务取消正在运行的新构建；最新 pending 会替代旧 pending。更改 workflow 后以新 run 验证。


### APK Release 发布权限错误与修复（2026-12-31）

- Run #1674（run ID `52799184994`，源提交 `514467ea399631246a90e366d6568fe55b7a4b13`）完整通过 JVM 单元测试、PNG 无损优化、ARM64 Debug APK 构建、资源打包/排除检查、loopback direct GET E2E、APK 内容/R8/签名验证。
- 仅最后的 `softprops/action-gh-release@v2` 发布步骤失败。日志明确：已找到既有 Release（ID `494029119`），尝试把 target_commitish 从旧提交更新到新提交时，GitHub API 返回 `Resource not accessible by integration`（update a release）。不是 APK 构建或签名问题。
- Release API 读取确认：`android-latest` 不是 immutable；现有 APK asset 仍是旧版 16,855,600 bytes，SHA256 `d86b4c5f...`。因此不删除既有 release，也不改变 tag。
- 已将发布步骤替换为 `gh release upload android-latest ... --clobber`，只替换 APK 和 SHA256 两个资产，不 PATCH Release 元数据/target_commitish；上传后通过 release API 校验两个资产均存在且 size>0。
- workflow 修复提交：`16be9ae4d4fb8fcb438405a99dcae4c742131d79`。对应最新 CI #1676，run ID `52800467454`，pending；需要等待完整 build + raw asset upload 成功。
- concurrency 已设为 `cancel-in-progress: false`。因此先前 pending 的 #1675 会先结束，最新 #1676 随后执行；不要误把 #1674 的发布失败当作 APK 构建失败。


### Inventory UI 第一阶段拆分（2026-12-31）

- 新增 `InventoryScreenRenderer.java`，将 HudView.drawInventory() 中的背包遮罩、装备区、背包 24 格、快捷栏、物品详情、拖拽预览和制作按钮的 Canvas 绘制移出 HudView。
- HudView 现在只收集 native inventory slot snapshot、持有触摸/拖拽状态，并通过 InventoryScreenRenderer 绘制；物品图标继续走 HudView 的 SparseArray Drawable 缓存回调，拖动中由 renderer 请求下一帧。
- 当前这是“绘制职责拆分”，不是完整 InventoryScreenView：库存输入命中、拖拽/拆分/丢弃命令和配方按钮点击仍由 HudView 处理；后续需要将它们迁移到独立屏幕控制器/视图，并引入 GameUiState snapshot。
- 相关提交：`53455c57db5d3f98fded23490c92f87479b97cb2`（新增 renderer 初稿）、`236f043cbefb10dfdcf30d4f31b9035194217210`（HUD 委托）、`f914c8fd6b716ebe04c8e3019e3f6ab0b18ec9c9`（修正 renderer 结构）。
- 这项拆分尚未完成编译/CI 验证；最新 workflow guard 将检查 renderer 存在、HUD 委托和图标回调。


### UI 美术方向纠正与第一轮代码落地（2026-12-31）

- 用户明确否定军事工业风格，原因是其与开放世界生存 FPS 的游戏类型不匹配。此前 gpt.md 与 UI_REDESIGN_SPEC.md 中的“军事工业风格”均视为过时描述；今后禁止继续作为 UI 视觉基线。
- 新方向：自然开放世界生存 UI。色彩采用温暖炭黑叠层、石材/木材中性色、森林/苔绿色、陶土/琥珀操作强调色、赤陶危险色与水体蓝。保留直角硬边、低干扰 HUD、生命/饥饿/口渴无灰底。
- 参考 Rust 的背包/制作交互、The Long Dark 的自然氛围与克制 HUD、Once Human 的移动端信息组织；不复制任何专有图标、素材、文案或逐像素布局。
- 本轮源码修改：`GameUiTheme.java` 共享调色板转向自然土色/石色/苔绿/水蓝；`StartMenuView.java` 移除工业设施天际线，改为原创山脊、树林、河谷自然背景，并更新大厅文案；`InventoryScreenRenderer.java` 将硬编码军绿/灰绿配色迁移到共享自然主题 token；`docs/UI_REDESIGN_SPEC.md` 更新产品视觉规范和方向纠正记录。
- 本轮只完成全局主题和大厅/库存绘制的第一轮方向纠正。暂停、设置、死亡、性能和其他 UI 仍需逐屏检查硬编码颜色、背景、文案及交互；不得宣称全面视觉重做完成。


### 自然生存 UI 第一轮主题迁移补充（2026-12-31）

- 继续将自然生存调色板应用到大厅和性能面板：`StartMenuView.java` 所有主要 UI 文本、边框、强调色改用 GameUiTheme 语义 token；删除未使用的 Color import/旧 amber 字段。大厅保留自然地貌自绘背景。
- `PerformanceMonitorView.java` 的入口按钮、面板、边框、性能数据文本、卡顿告警和 CSV 操作按钮全部改用共享主题 token。
- 最新代码提交：`44e5696c6144dc8819cc884b692e740c8f345647`（GameUiTheme）、`67fe21902df04972d70179687f8765e3d291d3f9`（大厅自然背景）、`21c29158d6717bfad8c5f809496c5c773f21b0a4`（库存语义色）、`f6fa8dee4a6531f8a790d1351c130fa3eaff9e19`（大厅主题 token）、`6e23bdc7ea7bbd19bc8a79305af1106d43c1dd4c`（性能面板主题 token）。
- 静态回读确认：StartMenuView 不再包含工业设施/反应堆烟囱背景；InventoryScreenRenderer 和 PerformanceMonitorView 均无硬编码颜色值；暂停与死亡界面已使用共享主题 token，因此自动继承新调色板。
- Android workflow #1692，run ID `52985185082`，已创建，当前查询时处于 pending；尚无编译、APK 或真机验证结论。
- 下一步逐屏检查 HUD、Loading、容器/制作、物品详情、设置和死亡/暂停文案，清除剩余军事隐喻和旧配色；继续把库存输入/状态从 HudView 拆出，之后再做 CI 和设备验证。


### 自然生存 UI 第二轮：Loading、HUD 与设置（2026-12-31）

- `MainActivity.LoadingView` 背景层、标题、阶段文字、进度轨道、进度渐变和错误状态改用 GameUiTheme 自然生存 token；文案从“隔离区 / 单人行动”改为“开放世界 / 单人生存”，阶段标题改为“正在进入世界”。进度仍严格使用真实启动回调，不伪造进度。
- `MainActivity.HudView` 的生命/饥饿/口渴颜色、建造操作、触控区域底色、武器槽、目标耐久和提示文字等 UI 颜色迁移到 GameUiTheme 语义 token。功能性圆形触控控件仍保留圆形以满足触控操作；装饰性面板仍为直角。
- `GameSettingsView` 的面板、边框和选项文字改用共享自然主题 token。
- 新增提交：`5c10120d13022da55f8ec8e03e54c748d57fb137`（Loading/HUD 初步配色）、`d6c8f201b15d7bed6015159de30be4bfc832ef74`（设置界面）、`25f1a7a8da7826e79cd637c3e517ea21ba0f36f8`（HUD 余下主要配色）。
- 静态回读确认：Loading 不再出现“隔离区”文案；Loading/HUD 使用共享语义颜色；GameSettingsView 无硬编码颜色值。HUD 剩余字面颜色主要是透明阴影、命中/受击反馈渐变端点，不能不区分语义地全部替换。
- CI #1692（run ID `52985185082`）在 job 开始前已取消；最新代码提交尚无可核实的完整 Android 构建结果。不得宣称已编译、APK 已发布或真机验证完成。


### 本轮最新 CI 状态（2026-12-31）

- 追加 Loading/HUD/设置迁移后，Android workflow #1696（run ID `52985469107`）已取消，未执行 job；原因尚未从可用作业日志中取得，不能视为代码失败或成功。
- 随后更新 `docs/UI_REDESIGN_SPEC.md` 触发 Android workflow #1697（run ID `52985538216`），当前状态 pending，尚未进入可读取的 job 列表。最新代码分支已确认包含 MainActivity、GameSettingsView、GameUiTheme、StartMenuView、InventoryScreenRenderer、PerformanceMonitorView 的自然生存风格迁移；最新 handoff 文档也已同步。
- #1697 是目前应继续追踪的验证任务；在它完成前，不发布“最新代码已通过编译/APK 构建”的结论。设备端视觉与触控验证仍未完成。


### 加载页面文案纠正（2026-12-31）

用户指出加载页面不应出现“开放世界 / 单人生存”这类解释游戏类型的文案。已按要求修改 `MainActivity.LoadingView`：删除“开放世界 / 单人生存”、“NATIVE SURVIVAL / WORLD INITIALIZATION”、“正在进入世界”以及“请保持游戏运行，首次进入可能需要更长时间”。加载页面现在只保留 REACTOR 游戏标识、由真实启动状态驱动的阶段文字、真实百分比与底部进度条，以及自然风景背景。实际阶段文字仍来自 `setProgress` / `displayStage`，没有伪造进度或用固定宣传语替代真实阶段。

代码提交：`4c2865613f39599932ae51fa6fbefe11a6f3f48b`（删除类型标语）和 `9d6fdf1faabb5707b358c751d0200bc4dca97e0d`（进一步删除通用进入世界/操作说明）。尚未声称 CI 或真机验证通过。

### 图片素材驱动混合 UI 规范（2026-12-31）

已将用户确认的 UI 技术方向提升为长期规范：大厅背景采用高质量自然环境图片或实时 3D 场景；按钮、按钮装饰、功能图标、武器/物品图标优先采用独立图片或图集；按钮支持正常/按下/选中/禁用状态；动态文字、玩家信息、数值、进度条和生存状态由程序绘制，交互与动画由程序控制；可复用面板使用九宫格/切片适配分辨率，合理使用图集与 GPU 纹理复用；动态文字和数值不得烘焙进图片。美术方向继续遵循自然开放世界生存主题和直角 UI，不采用军事工业风格。



### 图片/Drawable 驱动 UI 第一阶段执行记录（2026-12-31）

- 修改 `app/src/main/java/com/terracore/reactor/StartMenuView.java`：大厅按钮底板不再调用 `GameUiTheme.button(...)` 通过 Canvas 直接画矩形；改为加载 `R.drawable.lobby_button_primary` / `lobby_button_secondary` selector Drawable，按钮标签仍实时绘制。Drawable 缓存为 View 字段，避免每帧重新 inflate。
- 新增 `app/src/main/res/drawable/` 资源：`lobby_button_primary.xml`、`lobby_button_secondary.xml` 两个状态选择器，以及主/次按钮 normal、pressed、selected 皮肤和共用 disabled 皮肤。所有按钮保持硬边直角与自然石材/木色/苔绿配色。
- 触控改为 ACTION_DOWN / MOVE / CANCEL 状态跟踪；仅当按下和抬起属于同一按钮热区时才触发，防止在空白区域按下后滑到按钮上误触发。
- 静态回读验证：StartMenuView 已引用两个 Drawable selector，不再调用共享 Canvas 按钮绘制；按下/移动/取消和同一按钮释放判断均存在；9 个 Drawable XML 与源码、文档均已重新从目标分支读取。
- 本轮提交包括：`00930cc0dee276730592301614c29deae23749f4`（按钮 Drawable 接入）、`2d40d410300870df91ebfde7a6a966fcd535b760` 至 `384c1eb8aa89a231d43008456c79a61ed791abd9`（按钮 Drawable 资源）、`a61deb33cda7fb0a911dd272d0475ddb833b3125`（触控按下/抬起约束）、`678d1832feddb85d858454cef7b8f15f2e00b0de`（UI 规范）、`ae754f4c3fe9acf1be214167c576456c0bb28dc5`（本交接记录）。
- Android workflow #1711（run ID `52986289135`）对最新代码提交触发后显示 cancelled，查询 jobs 返回空；不能视为编译成功或失败，也没有 APK/真机验证证据。此前相邻 push workflow #1701/#1710 也取消，尚需减少连续 push 后重新获得可验证构建。
- 下一阶段：将高质量自然环境主视觉作为独立可替换图片资源接入大厅（优先复用仓库现有资源，不迁移/清理用户外部资产）；随后把背包/设置/暂停/死亡/容器等屏幕拆成可复用图片皮肤 + 程序动态文字/数据的组件。当前大厅背景仍是 Canvas 程序绘制示意图，不得声称已完成图片化。


### 按钮矢量图形素材补充（2026-12-31）

第一阶段按钮皮肤进一步升级为 Android VectorDrawable 矢量图形资源：主/次按钮 normal、pressed、selected 六种状态使用独立矢量图，包含双层直角边框、内沿线和克制的角部装饰；selector 仍提供 disabled 状态。它们是可缩放图像资源，按钮标签继续由程序绘制。注意：这不等于已接入大厅摄影级背景图、真实物品图标或所有界面的位图素材。

### 用户提供的物品框与局内操作按钮 PNG 接入（2026-12-31）

- 用户明确指定两张本地 PNG 的用途：`直角.png`（仓库重命名为 `app/src/main/assets/ui/ui_inventory_slot.png`）用于背包物品槽和快捷栏物品框；`圆形.png`（仓库重命名为 `app/src/main/assets/ui/ui_action_button.png`）用于局内开火、换弹、瞄准、跳跃等圆形操作按钮底图。图标、动态文字、数量和交互逻辑继续由程序绘制。
- 用户在 Termux 通过 Git 成功推送两张 PNG，初始提交 `adf969c`，目标分支 `stable/reactor-nativefps-baseline`。图片远端大小：`ui_action_button.png` 1,257,033 bytes，`ui_inventory_slot.png` 1,571,933 bytes；GitHub 目录 API 已确认两个文件均存在。
- `MainActivity.java`：HudView 从 `assets/ui/` 加载并缓存两张 Bitmap；局内圆形按钮使用 `ui_action_button.png` 绘制底图，原有图标、触控命中区域和按下反馈保留；图片加载失败时回退原 Canvas 圆形绘制。代码更新提交 `9cdae8f66e7f4ed1211a50a9f4cbe0a9c0b8fae6`。
- `InventoryScreenRenderer.java`：物品槽和快捷栏绘制 `ui_inventory_slot.png`，保留原底色、选中/拖动状态、物品图标、物品名称与数量；缺图时回退原边框绘制。`HudView` 将缓存 Bitmap 传入 Renderer。代码更新提交 `ac767650cccc0b9ca415788fab890bf70aeaf40a`。
- 静态回读确认：MainActivity 存在两张图片加载、按钮 Bitmap 绘制和 Renderer 传参；InventoryScreenRenderer 存在 slotTexture 绘制；GitHub 远端资产目录列出两张 PNG。尚未完成 Android 编译、CI、APK 和设备视觉验证；不能声称已在设备上确认最终显示效果。


## 2026-12-31 CI 修复：HUD 图片资源加载
- CI run 52991614980（commit f2a0cb6）失败；ARM64 Debug APK 编译本身成功，失败点是 `Verify runtime asset packaging policy and Download mapping`。
- 根因：`MainActivity.java` 的 `HudView.loadUiTexture()` 直接调用 `getAssets().open()`，触发仓库策略检查（禁止 LocalAssetSource 以外的 Activity 直接访问 APK AssetManager）。
- 已修复：提交 `70c02a30cd61b981b1a14020813a1100fa8c70e5`，改为 `LocalAssetSource.read(MainActivity.this, path, 8*1024*1024)` 后用 `BitmapFactory.decodeByteArray` 解码，继续保留 ARGB_8888、inSampleSize=4 缓存策略；资源路径 `ui/ui_inventory_slot.png`、`ui/ui_action_button.png` 仍通过统一资源入口读取。该修复尚待新 CI 验证，不能宣称已通过。
- 后续：检查新 CI 的所有步骤；若再次失败，读取失败 job 日志并按实际根因修复。另需复核 `InventoryScreenRenderer` 中 PNG 槽位绘制是否覆盖选中/拖动轮廓，确保图片底板绘制后仍显示状态描边。
