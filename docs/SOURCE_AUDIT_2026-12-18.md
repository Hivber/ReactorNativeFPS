# ReactorNativeFPS 源码审查记录（2026-12-18）

仓库：`Hivber/ReactorNativeFPS`  
分支：`fix-black-screen-circular-hud-vfx`  
基准提交：`6253be3edb770dc1bf95446052237105074c6a93`  
范围：当前 78 个跟踪文件中的第一方 Java/C++、JNI、Filament、Jolt、GLB/VRM、Gradle/CMake、CI、资产与架构文档。未逐行审计 Filament、Jolt、cgltf、stb_image、VRM.h、nlohmann/json 等上游代码；没有 Android 真机测试。

## 总体结论

当前是可构建的 Android 游戏原型，不是已经完成的开放世界生存游戏。活动游戏渲染路径为 Filament；C++ 提供模拟、Jolt 物理和地形数据。旧 GLES renderer、cgltf GLB loader 和原生 VRM parser 仍编译在 so 中，但没有接入当前活动游戏画面路径。

## 已修复

1. Filament `renderFrame()`、Surface teardown/recreate 与 Activity shutdown 串行化，避免帧执行期间销毁 Animator 所属 Asset。
2. CI Bash 资产检查循环边界修正。
3. 预览页切换模型前销毁旧 VRMA runtime，清理 Spring Bone/VRM 引用。
4. 导入 VRM 后保持静态姿态，不自动播放内嵌 glTF 动画；明确导入 VRMA 后才进行重定向。
5. Spring Bone 恢复 Activity 时重置；VRM 1.0 chain 增加虚拟尾节点，让最后一个真实关节参与模拟。
6. Filament 方向光、枪口点光、相机 EntityManager ID 释放；Activity 销毁时释放 SoundPool。
7. 修正原生 VRM 1.0 morphTargetBind 错误过滤条件。
8. Jolt 地形/角色创建失败时关闭不完整物理世界并回退；校验地形样本、胶囊边界余量与 fallback 世界边界。
9. 移除未接入实际帧循环的 FramePacer 对象；实际调度由 Choreographer vsync 决定。
10. Jolt 5.7.0 固定到明确源代码 commit。

## 未解决问题

### A-01 程序生成地形（阻塞项）

`landscape.cpp` 中 `terrain(x,z)` 使用噪声/三角函数生成高度，`landscapeBuildMesh()` 生成 129×129 网格，`buildTerrainTextureData()` 合成 base-color、normal、ORM 纹理。活动路径经 `nativePrepareFilament()`、JNI 和 `FilamentGameView.buildTerrainGlb()` 将其交给 Filament。

这不是既有地形资产的封装，而是运行时程序生成地形和纹理，违反不再程序生成地形/几何体的要求。当前仓库没有已批准的地形网格及匹配碰撞资产，因此本轮没有擅自删掉地面造成场景不可玩。需用用户提供或明确批准的地形资产替换；此前不能宣称几何规则完全通过。

### A-02 旧/新渲染代码并存

活动路径是 `MainActivity + FilamentGameView`。旧 GLES 的 `nativeFrame()`、`renderLegacyGameFrame()`、`glb_models.cpp` 和原生 VRM parser 当前没有活动调用方，不是已验证的回退。重复实现增加维护面，旧路径修复不一定作用于当前 APK。

### A-03 VRM/VRMA 仍属预览级

Java 侧有 Humanoid 骨骼重定向和 Spring Bone；原生 `vrm_loader.cpp` 只由旧 GLB loader 调用。当前未完成/未证明：Filament MToon 专用着色、Expressions/morph 实际驱动、VRMC_node_constraint、Spring Bone 碰撞/穿插/收敛，以及角色接入主游戏世界。

### A-04 开放世界生存玩法未完成

当前有移动、视角、蹲伏、跳跃、M1911 弹药/换弹/后坐力、有限物资拾取和三个资源计数器。没有活动代码路径实现敌人 AI、寻路、射线命中/伤害/击杀、饥饿口渴、完整背包/装备/容器、制作建造、玩家与世界状态存档、地图分块流送或多人联机。当前 `shoot()` 只扣弹并触发反馈，计算的方向向量没有用于命中判定；击杀计数没有递增路径。

### A-05 120 FPS 未实现/验证

原先配置的 FramePacer 没有接入帧循环。实际帧调度来自 Choreographer vsync，受设备刷新率和负载限制；60 Hz 设备不会被配置成 120 FPS。没有真机 frame-time、温控和长时间稳定性数据，稳定 120 FPS 仍是目标。

### A-06 场景加载同步阻塞风险

`onNativeWindowChanged()` 同步调用 `loadGameScene()`，其中读取/解析多份 GLB、创建实例、复制 JNI 地形数据并构造运行时 GLB。资源上传虽异步，CPU 解析和地形 GLB/PNG 构造不是全程异步，存在启动卡顿/主线程阻塞风险。

### A-07 物理精度与覆盖

Jolt 使用 heightfield 和 GLB bounds 生成的近似旋转盒；树木、灌木、草不参与碰撞，不是三角网格级精确碰撞。坡面、台阶、边界及拾取后重建世界仍需真机验证。

### A-08 自动化测试不足

CI 检查部分资产/许可证、禁止雾效与部分 primitive helper，并构建 ARM64 Debug APK。没有 Java `src/test` / `androidTest`、独立 native test target。原生 VRM self-test 只在旧 `glbLoadModel()` 首次执行，CI 不会运行它。CI 成功不等于 VRM、Spring Bone、物理或渲染逻辑已通过测试。

### A-09 ABI 覆盖有限

Gradle 当前只设置 `abiFilters 'arm64-v8a'`，32 位 ARM 与 x86 Android 设备不支持。需先核实 Filament AAR 与 Jolt 的 ABI 支持，再扩展。

### A-10 资产文档过期

当前 APK 使用 M1911、barrel、ammo_box、treasure_chest 和 Gradle 从 `assets/model-pack` 复制的 9 个模型；根目录 model-pack 其余用户上传模型保留但不打包。旧 `ASSET_LICENSES.md` 引用当前树中不存在的模型、音效和下载脚本，不能作为当前资产清单。模型/HDRI 来源及许可证元数据需重新整理。

### A-11 大模型导入内存峰值

导入上限 128 MB，读取时 ByteArrayOutputStream 再 `toByteArray()` 复制，之后 Filament 还会解析/上传资源。大文件可能在低内存设备造成高峰值内存或 OOM。

### A-12 JNI 每帧调用/数组分配

活动渲染每帧多次 JNI 读取模拟、相机、武器、拾取和音频事件；相机/武器状态创建新 Java 数组，HUD 也创建统计数组。120 Hz 目标下应 profile 并考虑合并帧状态快照。

## CI 与设备验证边界

- CI #529：资产检查脚本修正后，ARM64 Debug APK 构建与 APK 校验成功。
- CI #530：Filament entity 清理、VRM 静态姿态、Spring Bone 末端和 VRM morph bind 修正后构建成功。
- 本轮新提交仍须以最新 CI 结果为准。
- 尚未在用户 Android 手机上安装验证本轮 APK；不能宣称 Animator 异常、VRM 动作、Spring Bone、碰撞、画质或帧率已通过设备验收。

## 处理顺序

1. 用用户批准的地形资产及匹配碰撞表示替换 A-01。
2. 准备固定 VRM/VRMA 样本和自动化测试，验证静态骨架、Humanoid retarget、Spring Bone 末端/碰撞/收敛。
3. 将场景初始化从 Surface 回调拆分，测量启动时间与内存峰值。
4. 补齐命中、敌人、存档、物品，再扩展生存/建造/联机。
5. 建立 60/90/120 Hz 真机基准；先保证稳定帧时间和温控，再决定设备能力档位。
6. 核实 Filament AAR ABI 后决定是否增加 armeabi-v7a/x86_64。
7. 通过行为测试后清理旧 GLES 路径与过期文档。
