# HENPRI for macOS

《HENPRI》已在 M4 MacBook（16 GB）上测试，基本达到原生移植的水平。其他游戏没有测试过。

## 运行

游戏本体请自备。找到 `root.pfs` 所在的目录，补丁和 `movie/` 留在原处。

在装有 Xcode 命令行工具和 Homebrew 的 Mac 上编译：

```sh
git clone https://github.com/Sakauma/Artemis_runtime.git
cd Artemis_runtime
brew install cmake pkgconf ffmpeg
bash tools/build-henpri-macos.sh
```

把下面的 `$HOME/Games/HENPRI` 换成你的游戏目录。`--save-dir` 指定 Mac 版存档的位置，原版存档留在原处。

```sh
saves="$HOME/Library/Application Support/Artemis_runtime/HENPRI"
mkdir -p "$saves"
./build-henpri/artemis-mac "$HOME/Games/HENPRI" --save-dir "$saves"
```

[安装、操作和旧存档导入](docs/macos.md) · [实测记录](docs/henpri-status.md) · [开发文档](docs/README.md)

## 许可与致谢

这是个非商业的个人移植。运行时基于 `artemis-compat`，部分修复来自 [NextScene](https://github.com/reAAAq/KrKr2-Next)。

[GPL v3](LICENSE) · [第三方组件](THIRD_PARTY_NOTICES.md)
