# HENPRI 的 macOS 原生移植 · Artemis_runtime

《HENPRI》已在 M4 MacBook（16 GB）上测试，基本达到原生移植的水平。其他游戏没有测试过。

仓库里是《HENPRI》的 Mac 运行时，不含游戏本体。编译后指向自己的游戏目录，就能在 Mac 上运行剧情脚本、播放语音和影片；存档可以单独保存。

## 编译和运行

先装好 Xcode 命令行工具、CMake、pkg-config 和 FFmpeg。在仓库根目录运行：

```sh
bash tools/build-henpri-macos.sh
```

把 `GAME_DIR` 换成自己的游戏目录，保留里面的补丁和影片。下面的命令把进度写到单独的目录，原版存档留在原处。

```sh
GAME_DIR="$HOME/Games/HENPRI"
SAVE_DIR="$HOME/Library/Application Support/Artemis_runtime/HENPRI"
mkdir -p "$SAVE_DIR"
./build-henpri/artemis-mac "$GAME_DIR" --save-dir "$SAVE_DIR"
```

[Mac 安装与排错](docs/macos.md) · [实测记录](docs/henpri-status.md) · [贡献指南](CONTRIBUTING.md) · [开发文档](docs/README.md)

## 来源与许可

这是个非商业的个人项目。运行时基于 `artemis-compat`，部分修复来自 [NextScene](https://github.com/reAAAq/KrKr2-Next)。

[代码许可：GPL v3](LICENSE) · [第三方组件与署名](THIRD_PARTY_NOTICES.md)
