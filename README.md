# ReactorNativeFPS

Android 原生开放世界生存游戏项目。主渲染使用 Google Filament，游戏模拟与底层逻辑使用 C++17，通过 JNI 与 Android Java 层连接。项目不依赖 Unity 或 Unreal。

## 当前技术架构

- **渲染**：Google Filament 1.75.0、Filament gltfio；Android 主游戏场景使用 Filament。
- **原生逻辑**：C++17、JNI、Android NDK 27.2.12479018。
- **模型**：Filament gltfio 加载 GLB；原生 VRM 数据解析代码独立保留。
- **物理**：Jolt Physics 5.7.0，使用 CharacterVirtual、地形高度场和静态道具碰撞体。
- **地形**：物理高度场从现有地形采样函数取样，与当前地形网格使用相同坐标范围和高度函数。
- **音频**：Android SoundPool，当前用于短音效。
- **构建**：Gradle 8.9、CMake 3.22.1、GitHub Actions，目标 ARM64 Android APK。

## 物理系统边界

Jolt 当前负责玩家胶囊角色移动、地形接触、静态道具阻挡、跳跃、坡面和台阶处理。游戏模拟使用固定 60 Hz 步进；Jolt 工作线程数量限制为最多 2 个，以控制移动设备上的 CPU 占用。

当前道具碰撞使用 Filament 模型包围盒生成定向盒体，树木、灌木和草等植被不生成角色阻挡体。这是第一阶段的粗粒度碰撞，不代表逐三角形精确碰撞；后续应按实际模型结构进一步细化，并通过真机测试调整碰撞尺寸。

## VRM / VRMA

仓库包含 VRM 数据解析、VRMA 播放和 Spring Bone 预览运行时代码。当前阶段优先保证静态 VRM 骨架和材质稳定，再推进 VRMA 动画重定向与 Spring Bone。预览运行时不等同于已完成的主游戏角色系统。

## 资源规则

- 只打包用户提供或明确批准的模型与贴图。
- 不擅自下载新游戏模型，不添加未批准的枪械或角色。
- 不使用雾效。
- 不添加程序生成的场景道具几何体。
- CI 校验已批准的 GLB、HDRI 和 APK 资源清单。

资源来源与许可证记录见 docs/ASSET_LICENSES.md。第三方代码依赖与版本见 docs/THIRD_PARTY_COMPONENTS.md。

## 构建

GitHub Actions 在已配置的开发分支上构建 ARM64 Debug APK。CI 负责验证已提交资源和构建 APK，不负责下载或替换游戏资产。

## 当前限制

- 120 FPS 是性能目标，不是已通过所有 Android 设备验证的承诺。
- 尚未完成不同 GPU、内存规格、热状态下的广泛真机性能验收。
- Jolt 的静态道具碰撞仍是包围盒近似。
- VRM/VRMA 尚未完成主游戏角色全流程验收。
- AI 导航和多人联机尚未接入。
