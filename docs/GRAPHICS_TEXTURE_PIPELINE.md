# 图形纹理管线：KTX / KTX2

更新日期：2026-12-25

## 目标

引入 Khronos 官方 KTX-Software 作为**离线纹理资产工具链**，为后续 GLB / glTF 的 KTX2 + Basis Universal 纹理准备可重复的编码与校验流程。它不是新的渲染引擎，也不替代 Filament。

上游：
- 项目：https://github.com/KhronosGroup/KTX-Software
- 固定版本：v4.4.2
- Linux x86_64 CI 工具包 SHA-256：`a8781bad05f9624edbf910b7f258cd0a4ba7d3e63b49ecc0a0ab440bf6a0a245`
- 发布页：https://github.com/KhronosGroup/KTX-Software/releases/tag/v4.4.2
- 许可证：仓库独有文件通常为 Apache-2.0；上游包含多个第三方组件和各自许可证，必须按上游 LICENSES / REUSE 清单逐文件处理。当前项目只在 CI 临时下载官方二进制，不复制其源码或二进制进 APK。

## 当前 Filament 运行时能力

- 项目固定使用 Filament 1.75.0，`gltfio-android` 已作为 Gradle 依赖。
- Filament 1.75.0 的 `gltfio` `ResourceLoader(Engine, boolean)` 构造函数会自动创建并注册 `image/ktx2` 的 `Ktx2Provider`，同时注册 PNG/JPEG 的 STB provider。因此现有 GLB/glTF 资源加载器已经具备 KTX2 + Basis Universal 图片加载能力，不需要额外加入 `libktx` JNI 或重复 BasisU transcoder。
- 当前项目使用的 `filament/ibl/ibl_ibl.ktx` 与 `ibl_skybox.ktx` 是 Filament cmgen 生成的 KTX1 环境资源，由 `KTX1Loader` 读取。不要在没有替换加载器和兼容性测试前将它们直接改成 KTX2。
- 当前模型资产和地形 PBR 图片尚未完成 KTX2 迁移。接入工具链不代表现有 APK 已经开始使用 KTX2 压缩纹理。

## CI 验证流程

`tools/texture_pipeline/validate_ktx2.sh`：

1. 从 Khronos v4.4.2 Release 下载 Linux x86_64 官方工具包。
2. 对下载包执行固定 SHA-256 校验。
3. 使用 `toktx` 将一张现有 rocky terrain base-color PNG 临时编码为 UASTC KTX2，并生成 mipmaps。
4. 显式指定 sRGB transfer function；不对 normal/roughness/ARM 等线性数据套用 sRGB。
5. 使用 `ktx validate --gltf-basisu` 验证 KHR_texture_basisu/glTF 兼容性，再用 `ktx info` 检查元数据。
6. 输出仅留在 CI 临时目录，不加入 APK，因此本阶段不会增加安装包体积。

## 纹理格式选择原则

- Base Color / Emissive：sRGB 语义；优先评估 ETC1S（更小）与 UASTC（更高质量），通过真实画面比较决定。
- Normal / ORM / Roughness / Metallic / AO / Mask：线性数据；优先 UASTC，normal map 必须使用正确的线性与法线编码参数。
- 纹理必须有 mipmaps；透明叶片 alpha、法线细节和远距离闪烁必须实测。
- KTX2/Basis 是可转码格式，不意味着设备最终都使用同一种 GPU block format。必须检查 Filament / GPU 的最终转码格式与内存占用。
- 不得以文件变小作为唯一验收条件；需对比原图与解码结果的视觉质量、GPU 内存、加载耗时和帧时间。

## 后续迁移顺序

1. 选择一组有明确材质语义的模型纹理作为样本。
2. 离线生成 KTX2，并通过 `ktx validate --gltf-basisu`。
3. 将 KTX2 纹理引用写入 glTF 的 `KHR_texture_basisu` 扩展，保持原始 glTF 兼容性策略并检查扩展声明。
4. 使用 Filament 1.75.0 实际加载样本 GLB，确认 `ResourceLoader` 自动注册的 KTX2 provider 生效。
5. 在 Android ARM64 真机检查纹理色彩空间、法线方向、透明度、MipMap、加载峰值、GPU 内存和 P95/P99 帧时间。
6. 样本通过后逐批迁移；保留原始源图和可重建流程。不要一次性转换全部纹理。

## 当前状态边界

- 已接入：固定版本的 KTX-Software 离线编码/验证工具链进入 CI。
- 已具备：Filament 1.75.0 gltfio 内置 KTX2/BasisU runtime provider。
- 尚未完成：任何游戏模型/地形纹理的 KTX2 生产迁移、APK 纹理替换和真机画质/性能验收。
- 不加入：独立 libktx Android JNI 运行库；当前 Filament 已提供所需 glTF KTX2 provider，重复加入会增加维护与体积成本。
