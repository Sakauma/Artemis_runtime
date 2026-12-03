# HENPRI 的 macOS 原生移植 · Artemis_runtime

这是一个个人技术实验：用 Mac 本机的 Artemis 兼容运行时读取《HENPRI》的原版数据，让这部游戏在 Apple Silicon Mac 上可以正常游玩。运行的是 Cocoa + OpenGL 宿主，不需要启动 Windows 版程序。

**只做 HENPRI，只验 macOS。** 作者在 Apple M4、16 GB 的 MacBook 上做过人工游玩验收。这里的「可玩」看剧情能否推进、声音和演出能否跟上、退出后能否读档续玩，不指所有原版引擎行为逐项等价。现有功耗已满足作者自用需求，没有迁移 Metal 的计划。[实测范围与已知边界](docs/henpri-status.md)

## 在 Mac 上开始

1. **自备数据。** 本仓库不附带、下载或分发游戏本体、补丁、影片、图像、语音、存档或官方程序。把自己合法取得的游戏目录放在仓库外，保留资源包、补丁和影片的原有相对位置。
2. **构建宿主。** 准备 Xcode Command Line Tools、CMake、pkg-config 和 FFmpeg 开发库。在仓库根目录运行下面的命令；它只构建运行时，不安装依赖、不读取游戏文件。

   ```sh
   bash tools/build-henpri-macos.sh
   ```

3. **启动并单独保存进度。** 将第一行换成自己的游戏目录。这组命令不使用原版存档目录：

   ```sh
   GAME_DIR="$HOME/Games/HENPRI"
   SAVE_DIR="$HOME/Library/Application Support/Artemis_runtime/HENPRI"
   mkdir -p "$SAVE_DIR"
   ./build-henpri/artemis-mac "$GAME_DIR" --save-dir "$SAVE_DIR"
   ```

[完整 Mac 指南：安装工具、数据怎么摆、如何使用旧存档副本、没有声音或影片怎么办 →](docs/macos.md)

## 从哪里读

| 我想做什么 | 入口 |
|---|---|
| 在另一台 Mac 复现，或者报告一个影响游玩的问题 | [复验清单与反馈模板](docs/henpri-status.md) |
| 看清楚游戏如何从资源包进入剧情 | [引擎结构与维护工具](docs/engine-reference.md) |
| 运行不需要商业数据的合成测试 | [贡献与回归指南](CONTRIBUTING.md) |
| 查旧存档调查、E-mote 笔记或其他宿主 | [文档索引](docs/README.md) |

## 用途、权利与来源

这是非官方、非营利的个人移植尝试。维护者不支持将本项目用于商业活动，不销售游戏、整合包或付费移植服务，也不提供商业支持。**游戏本体与素材的权利属于各自权利人；本项目不授予对它们的使用、复制或分发许可。**

上述说明是维护者的立场，不改变运行时代码的 [GNU GPL v3 许可证](LICENSE)，也不是给 GPL 增设「禁止商用」条款。第三方组件沿用[各自的许可证及署名](THIRD_PARTY_NOTICES.md)。运行时从上游 `artemis-compat` 演化而来，部分模块吸收了 [NextScene](https://github.com/reAAAq/KrKr2-Next) 的修补；上游其他作品的测试记录不计入本项目。
