# ReactorNativeFPS 源码复审报告（2026-12-26）

## 审计基准与范围

- 分支：`stable/reactor-nativefps-baseline`
- 审计 HEAD：`2104856e39931a5ec4e2bd2adee8ddf408787745`
- 首帧修复源码：`70a64772e722ebf88b8648c693ac0a53b022b5ab`
- Android CI #1422：run `51924368177`，`completed / success`；ARM64 Debug APK 构建、APK 内容/签名检查和 raw Release 上传步骤全部成功。
- Release `android-latest` 指向首帧修复提交 `70a64772`；APK 大小 208,089,547 bytes；GitHub Release API 提供的 APK SHA-256：`efd3e40fd5fe88887a2a1c6979796a10b742c0428ff299c95da8e04a66028903`。
- 本次通过 GitHub 当前分支源码、工作流、构建配置和关键运行时路径进行静态复审；没有访问用户设备、安装 APK、运行 Android instrumentation、native sanitizer、GPU profiler 或持续压力测试。因此不是设备端验收，也不能声称全部运行时缺陷已排除。

## 已复核通过的关键路径

### 1. 首帧加载完成通知
- `renderer.beginFrame()` 返回 false 时当前帧正常跳过，Choreographer 继续安排后续帧。
- `renderer.render(filamentView)` 与 `renderer.endFrame()` 成功执行后，`firstFramePublished` 首次置 true，并在同一条件块中调用 `runOnUiThread(() -> publishFilamentFirstFrame())`。
- 旧的第二个 `if (!firstFramePublished)` 已删除，不再存在因提前置位而导致首帧通知永远不可达的问题。
- LoadingView 的完成条件仍要求资源进度达到 100、首帧信号到达且没有失败状态；没有绕过门控强行隐藏加载页。

### 2. Filament 生命周期与线程
- Engine、Renderer、Scene、View、AssetLoader、ResourceLoader 初始化在 `ReactorFilamentRender` HandlerThread。
- Surface 变更、帧回调、资源异步更新和 Filament 对象销毁均通过渲染线程串行化。
- Surface detach 会移除 Choreographer 回调、销毁 SwapChain 并 flush；重新 attach 时重建 SwapChain。
- shutdown 在渲染线程销毁资源；in-flight ResourceLoader 在销毁相关资产之前先 `asyncCancelLoad()`。
- 首帧回调当前在 `endFrame()` 后通知 UI。它证明的是应用提交了首帧，不等同于 GPU 已完成显示器扫描输出；真实画面仍需真机确认。

### 3. Jolt 物理锁与 CharacterVirtual 所有权
- `PhysicsState::character` 是 `JPH::Ref<CharacterVirtual>`。
- 清理路径通过 `gPhysics.character = nullptr` 释放 intrusive reference，没有裸指针 delete。
- CharacterVirtual 更新与建筑刚体添加通过 `gPhysicsStepMutex` 串行化；PhysicsSystem 生命周期/批量重建由 `gPhysicsMutex` 保护。
- 建筑/管理刚体移除使用独占生命周期锁，避免与角色更新并发访问 PhysicsSystem。
- 本次静态检查未发现新的裸 delete CharacterVirtual 路径；仍需在设备上复测连续重建/退出/进入。

### 4. 世界生成、存档与物理重建顺序
- Filament 场景先初始化 native 游戏状态，再准备地形/物理、扫描道具 GLB 几何、设置世界 seed、恢复世界存档。
- 恢复世界数据后才统计活跃模型并实例化 Filament 资产。
- 活跃模型最终边界注册后再次重建 Jolt 世界碰撞体，避免继续使用旧边界。
- 世界存档恢复检查 magic/version、总长度、对象数量上限、seed 一致性、浮点有限性和多项字段范围；恢复采用临时容器构建后 swap，避免部分解析失败污染当前世界。
- 玩家状态固定长度校验；建筑状态和世界状态独立保存/恢复。

### 5. JNI 声明与实现
- 对 MainActivity.GameRenderer 声明的 native 方法与 reactor_native.cpp 导出的 JNI 符号进行静态交叉检查，没有发现 Java 已声明但 C++ 缺少实现的符号。
- JNI 调用仍存在历史兼容/未由主 Filament 路径使用的 GLES/native API；不能将“符号存在”误判为这些旧路径仍在运行。

### 6. Recast/Detour 动物导航
- 当前源码确实构建单 tile NavMesh，并使用 Detour `findNearestPoly/findPath/findStraightPath` 生成路线；动物 steering 会调用缓存路线并在失败时回退 direct steering。
- Recast 输入来自当前地形网格；输入顶点/索引数量、有限坐标和索引范围有检查。
- 当前 NavMesh 不含树木、岩石、建筑和其他动态物件障碍物；不是完整世界避障系统。

## 本次发现与风险分级

### P2 — 文档与源码状态漂移
- `docs/CORE_GAMEPLAY_STATUS.md` 的审计基准仍标记为 2026-12-25 的旧 HEAD，并称没有导航/寻路行为；与当前已接入 Recast/Detour 的源码不一致。
- `docs/ARCHITECTURE.md` 仍描述 Filament 仅用于预览、主游戏为 GLES 的旧目标架构；当前主游戏已由 `FilamentGameView` 创建 Filament Engine/Renderer/Scene 并渲染主场景。
- `docs/OPEN_SOURCE_COMPONENT_AUDIT.md`、`docs/THIRD_PARTY_COMPONENTS.md`、`docs/RENDERER_AND_VRM_LOADER_AUDIT.md` 应逐一复核，避免继续把主场景 Filament 记录为 preview-only。
- 本报告记录了差异；没有在本次复审中批量重写这些历史文档，避免把旧审计结论无差别覆盖。

### P1 — 首帧等待没有超时/健康状态降级
- `LoadingView` 在进度 100 但没有 firstFrameReady 时会持续显示“正在等待首帧渲染”，没有超时或将渲染线程健康状态反馈给用户的机制。
- 帧回调在 `beginFrame()` 连续返回 false 时会继续重试并写入节流日志，但不会把“长期无法提交帧”转为可恢复的明确错误状态。
- 本次修复的是已确认的通知不可达缺陷；若设备上仍卡住，需要检查 `ReactorFilament` 日志中的 beginFrame rejected、surface attach/detach、frame callback 和 frame failure 记录。
- 建议后续增加独立启动 watchdog：仅检测渲染线程/Surface/资源队列/首帧提交的心跳，不得以定时器直接跳过首帧门控或假报完成。

### P1 — 关键 native 子系统测试覆盖不足
- 当前 Android CI 成功覆盖 Java/ARM64 C++ 编译、资产校验、若干源码约束脚本、建筑系统/建筑域/GLB 几何扫描测试和 APK 签名/打包。
- 本次检查的 CI 中没有看到针对 `physics_world` 锁顺序/角色重建、`animal_navigation` 路径规划、存档恶意/截断输入、Filament surface 生命周期、首帧状态机的独立自动化测试。
- 因此 CI 通过说明可构建和现有检查通过，不代表这些子系统的运行时正确性已充分验证。
- 建议增加纯 native 单测：Jolt 重建/重复 shutdown-init、导航不可达和路线缓存、存档版本/长度/重复 ID/越界字段、首帧状态机时序；Filament Surface/设备 GPU 路径仍需 instrumentation 或真机测试。

### P2 — 动物导航只考虑地形
- 当前 Recast NavMesh 不纳入树木、资源节点、建筑和动态障碍物；动物可能规划出穿过树干/建筑的路线。
- 现有 direct steering fallback 保证导航失败时动物仍可移动，但不是避障等价替代。
- 后续应将静态障碍物烘焙到导航网格，动态建筑变化时局部重建或采用 Detour obstacle avoidance，并增加导航场景测试；不要宣称完整障碍避让已经完成。

### P2 — 主场景初始化仍有同步重活
- `loadGameScene()` 在 Filament 渲染 HandlerThread 中执行多模型资产读取、CPU 几何扫描、世界生成/存档恢复、模型实例化和地形 GLB 构建。
- UI 可通过主线程继续绘制加载页，但渲染线程在该阶段无法提交游戏帧；这属于当前加载架构的已知同步阶段，不应与“首帧通知缺陷”混为一谈。
- 若设备内存或启动耗时仍高，下一步应按阶段日志和 PSS/native heap 采样定位峰值，再将纯 CPU 工作拆到 worker；所有 Filament 对象创建/销毁仍留在渲染线程。

## 本次没有发现的事项（限于已审阅路径）
- 没有发现新的 CharacterVirtual 裸指针 delete。
- 没有发现 Java native 声明缺失对应 JNI 实现。
- 没有发现首帧通知再次被置位顺序阻断。
- 没有发现当前审阅的资源取消顺序反转为先销毁 Asset 再 cancel ResourceLoader。
- 这些是静态审阅结果，不是形式化证明或设备端验证。

## 推荐后续顺序
1. 用户安装 CI #1422 APK，确认加载页消失并进入游戏；若仍卡住，立即采集启动日志和 startup_memory.csv。
2. 增加首帧 watchdog 与可诊断的长期 beginFrame 失败状态，但保持首帧成功门控。
3. 为 Jolt、Recast/Detour、存档解析和首帧状态机增加独立测试。
4. 统一更新旧架构/组件/玩法审计文档。
5. 根据真机内存与帧时间日志再做异步化和性能优化，不盲目更改渲染线程所有权。

## 状态声明
本次为 GitHub 分支静态源码复审；没有改动游戏运行时代码，没有执行设备端测试。CI #1422 已通过并发布 APK，但加载页修复效果仍需用户设备确认。

## Follow-up fixes (2026-12-26)

### First-frame startup watchdog
- Commit: `f34face0fe80c1eae8c2b6fafcfd01b1ec085f0a`.
- `MainActivity.LoadingView` now starts a 120-second watchdog while the internal game state is `LOADING`.
- The watchdog is paused when the Activity pauses, re-armed on resume, and cancelled when the first-frame signal or a renderer failure arrives.
- On timeout it changes the loading screen to an explicit diagnostic failure and logs progress/stage/firstFrameReady to `ReactorLifecycle`.
- It does **not** set firstFrameReady, force progress completion, hide the loading screen, or transition to GAMEPLAY. A late renderer callback can still recover through the normal gate.
- This is a diagnostic timeout, not proof that the GPU or renderer has recovered. The 120-second inactivity threshold requires device validation against real startup duration and long resource stalls.

### Documentation corrections
- Updated `docs/ARCHITECTURE.md` and `docs/OPEN_SOURCE_COMPONENT_AUDIT.md` to identify Filament 1.75.0 as the active main-scene renderer, and distinguish the legacy GLES bridge/overlay and separate preview activity.
- Updated `docs/THIRD_PARTY_COMPONENTS.md` and `docs/CORE_GAMEPLAY_STATUS.md` to record active Recast/Detour 1.6.0 terrain-only animal navigation.
- Explicitly retained the limitation that tree, resource, building and dynamic obstacles are not included in the current NavMesh.

### Remaining work / verification limits
- Added a project-owned JVM unit-test seam for the first-frame loading gate: `StartupGate` plus five JUnit tests, and CI now runs `:app:testDebugUnitTest`. This covers progress/frame ordering and failure latching. It does not yet test Android Surface callbacks or Filament GPU submission.
- Native CMake still has no project-owned test target. Jolt lifecycle, Recast route edge cases and save corruption handling still need dedicated native test harnesses; the current CI's existing building/GLB scanner tests do not cover those systems.
- Scene startup still performs substantial CPU work on the Filament render HandlerThread. Do not move Filament object creation/destruction off that thread. First collect device startup stage timings/PSS from the existing startup diagnostics, then isolate only pure CPU parsing/generation work.
- Obstacle-aware animal navigation remains unimplemented.
- Android CI and real-device validation for the watchdog commit are pending; no claim is made that the watchdog has been compiled, installed or exercised on-device.


## Startup gate test harness update (2026-12-26)

- Added pure-Java `StartupGate` used by `LoadingView`; it is the single source of truth for first-frame readiness, failure latching and completion eligibility.
- Added five JUnit tests for progress-only, first-frame-only, full completion, watchdog failure without fake readiness, and late frame notification after failure.
- Added `:app:testDebugUnitTest` to the Android workflow.
- Commits: `6ed04a3745361244ae0f0aad870d963d4c7c9bfc` (gate), `8fa4817492969f563f77de556bfb97995335cd47` (tests), `1ea71c9501a2792822e45d44511d1ccf54a8a679` (LoadingView integration), `c045e191c5348bb0fbf08a3133ee8df25b4c5f2c` (JUnit dependency), `a5c566bcbb7dee7a6fb603c78eaca27e46ecd554` (CI test step), `36502a2fcc6207595a3406bb3e9d9d63ad9f1e1b` (progress-reset and failure-latch correction).
- The five tests are authored but their execution result is pending the current Android Actions run. No Jolt/Recast/save parser tests have been added yet.
