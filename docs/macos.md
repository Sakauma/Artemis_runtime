# macOS 使用说明

## 准备游戏文件

先把 HENPRI 的游戏目录复制到 Mac，例如 `~/Games/HENPRI`。需要保留 `root.pfs`、补丁包和影片的原有目录结构：

```text
HENPRI/
├── root.pfs
├── root.pfs.000
├── root.pfs.001
├── movie/
└── savedata/
```

补丁和 `savedata` 以自己的版本为准。补丁会按编号加载，同名资源使用编号较大的版本。

## 编译

第一次在这台 Mac 上编译时，先安装 Xcode 命令行工具，等安装完成：

```sh
xcode-select --install
```

用 [Homebrew](https://brew.sh/) 安装其余依赖：

```sh
brew install cmake pkgconf ffmpeg
```

获取源码并编译：

```sh
git clone https://github.com/Sakauma/Artemis_runtime.git
cd Artemis_runtime
bash tools/build-henpri-macos.sh
```

程序生成在 `build-henpri/artemis-mac`。如果下载的是源码压缩包，解压后进入源码目录，直接执行最后一行即可。更新代码后也用这条命令重新编译。

## 运行

下面的命令在源码目录中执行。把 `GAME_DIR` 换成自己的游戏路径：

```sh
GAME_DIR="$HOME/Games/HENPRI"
SAVE_DIR="$HOME/Library/Application Support/Artemis_runtime/HENPRI"
mkdir -p "$SAVE_DIR"
./build-henpri/artemis-mac "$GAME_DIR" --save-dir "$SAVE_DIR"
```

游戏进度和设置保存在 `SAVE_DIR`，以后启动时使用同一个目录。备份时先退出游戏，再复制整个文件夹。

省略 `--save-dir` 会把进度写回游戏目录，可能覆盖原版存档，建议保留。

### 使用原版存档

退出游戏，把原版 `savedata` 文件夹复制一份到 `~/Library/Application Support/Artemis_runtime/`，改名为 `HENPRI-import`。已有同名目录时换一个新名字，保留两份进度。

然后在源码目录运行：

```sh
GAME_DIR="$HOME/Games/HENPRI"
SAVE_DIR="$HOME/Library/Application Support/Artemis_runtime/HENPRI-import"
./build-henpri/artemis-mac "$GAME_DIR" --save-dir "$SAVE_DIR"
```

导入后的进度继续写在这份副本里。移植版写出的新档尚未测试过能否在 Windows 原版中读取。

## 操作

- 鼠标左键：点击、推进对话、拖动滑块。
- 自动、跳读、回想和设置：使用游戏菜单。
- `Control + Command + F` 或 `F11`：切换全屏。
- `Command + Q`：退出。

## 遇到问题

**编译时提示不是 arm64**

检查终端是否以 Rosetta 模式运行。关掉 Rosetta 后重新打开终端，再编译。

**找不到 FFmpeg**

在同一个终端执行：

```sh
pkg-config --modversion libavformat libavcodec libavutil libswresample libswscale
```

应输出五个版本号。没有输出时，检查 `brew install pkgconf ffmpeg` 是否成功，以及是否混用了 Intel 版 Homebrew。

**有画面但没有声音，或影片不播放**

确认启动的是 `build-henpri/artemis-mac`。检查游戏音量、系统输出设备，并确认 `movie` 等影片文件夹仍在资源包旁。

**找不到存档**

检查启动时的 `--save-dir` 是否与之前相同。第一次使用空目录会从新进度开始；原版进度按上面的步骤复制。

还没解决的话，按[贡献指南](../CONTRIBUTING.md#报错)附上版本和复现步骤。可以这样保存本次运行的日志：

```sh
./build-henpri/artemis-mac "$GAME_DIR" --save-dir "$SAVE_DIR" > "$SAVE_DIR/runtime.log" 2>&1
```
