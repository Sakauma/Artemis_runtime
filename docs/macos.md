# 在 Mac 上构建和运行 HENPRI

本指南面向 Apple Silicon Mac，目标是构建有声音、支持影片播放的原生宿主，并用自己持有的 HENPRI 数据开始游玩。项目只以 HENPRI 的实际可玩性为目标；其他游戏、Intel Mac 和其他平台的游玩体验不在本指南的实测范围内。

仓库只含运行时、工具及合成测试资源。请自行准备游戏本体和所需补丁，保留原目录结构；游戏数据、存档和截图都放在仓库之外。项目的用途与许可说明见[首页](../README.md)。

## 1. 准备编译工具

在“终端”中安装 Xcode Command Line Tools；弹出安装界面后，等待安装完成再继续：

```sh
xcode-select --install
```

已安装的机器可直接检查：

```sh
xcode-select -p
clang --version
uname -m
```

Apple Silicon 原生终端应显示 `arm64`。若显示 `x86_64`，先确认终端不是以 Rosetta 模式运行。

本指南使用 [Homebrew](https://brew.sh/) 安装构建工具和影片解码依赖；已经安装 Homebrew 的用户执行：

```sh
brew install cmake pkgconf ffmpeg
```

对应的软件包说明：[CMake](https://formulae.brew.sh/formula/cmake)、[pkgconf](https://formulae.brew.sh/formula/pkgconf)、[FFmpeg](https://formulae.brew.sh/formula/ffmpeg)。Lua 等随仓库提供，zlib 使用 macOS 开发环境中的版本。

## 2. 获取代码并构建

使用 Git 获取源码：

```sh
git clone https://github.com/Sakauma/Artemis_runtime.git
cd Artemis_runtime
```

使用源码压缩包时跳过 Git 步骤，解压后在终端进入含 `CMakeLists.txt` 的目录。两种方式的构建命令相同：

```sh
bash tools/build-henpri-macos.sh
```

构建入口固定选择 Apple 音频后端，并检查 FFmpeg 解码库；产物是仓库内的 `build-henpri/artemis-mac`。后续更新后仍从仓库根目录运行同一构建命令。它生成终端启动的本机程序，而不是 `.app` 安装包。

确认产物包含 Apple Silicon 架构：

```sh
file build-henpri/artemis-mac
```

输出中应有 `arm64`。Git 用户记录源码提交（另有本地补丁时也记录补丁名）；使用源码压缩包则记录包名及其 SHA-256：

```sh
git rev-parse HEAD
```

## 3. 准备游戏数据

将自己的 HENPRI 数据保存在仓库之外，例如 `$HOME/Games/HENPRI`。不要只复制一个资源包而丢弃同目录的补丁或影片。以下只是目录形状，补丁和散装文件以你持有的版本为准：

```text
HENPRI/
├── root.pfs
├── root.pfs.000       （若该版本包含）
├── root.pfs.001       （若该版本包含）
├── movie/            （保留原有影片相对路径）
└── savedata/         （原有存档，先保留不动）
```

宿主接受游戏目录或一个 `.pfs` 文件的路径。传目录时优先选 `root.pfs`；若没有同名文件，会选择目录内排序最前的 `.pfs`。若目录里有多个作品或多个独立基础包，直接指定所需的 `.pfs`，避免选错。

补丁自动按基础包文件名加载，例如 `root.pfs.000`、`root.pfs.001`，编号较大的包覆盖前面的同名资源。不要自行重命名或重编号。包内查找未命中时还会按包旁的相对路径读取散装资源，因此保留 `movie/` 等目录同样重要。

## 4. 使用独立存档目录启动

推荐从空的移植版存档目录开始，保留原版存档不动。下面的命令仍从仓库根目录执行；第一行请换成你的实际游戏路径，包含空格的路径始终加双引号：

```sh
GAME_DIR="$HOME/Games/HENPRI"
SAVE_DIR="$HOME/Library/Application Support/Artemis_runtime/HENPRI"
mkdir -p "$SAVE_DIR"
./build-henpri/artemis-mac "$GAME_DIR" --os windows --save-dir "$SAVE_DIR"
```

也可把 `"$GAME_DIR"` 换成 `"$GAME_DIR/root.pfs"`。`--os windows` 选择游戏的 Windows 配置与脚本分支，执行的仍是 Mac 原生宿主。

以后每次启动都使用同一个 `--save-dir`。该目录保存进度、缩略图和配置文件；备份时，在游戏退出后复制整个目录，而不只复制单个 `.dat`。

**请保留 `--save-dir`：**省略时，宿主优先使用游戏目录中已有的 `savedata/`；没有该目录则写到基础包旁边。这可能让移植版直接读写原版存档或配置。独立目录才是本指南的默认使用方式。

### 可选：导入一份原版存档副本

先退出游戏，再把原版 `savedata/` 的**全部内容**复制进一个全新的移植版目录，保留原始目录和已有移植进度。不要把两套正在使用的存档直接混合。若原版确实有 `savedata/`，下面命令会创建随机后缀的新目录，再复制：

```sh
GAME_DIR="$HOME/Games/HENPRI"
SAVE_BASE="$HOME/Library/Application Support/Artemis_runtime"
mkdir -p "$SAVE_BASE"
```

```sh
if [ -d "$GAME_DIR/savedata" ]; then
  if SAVE_DIR="$(mktemp -d "$SAVE_BASE/HENPRI-import.XXXXXX")" &&
     cp -R "$GAME_DIR/savedata/." "$SAVE_DIR/"; then
    printf '本次导入副本：%s\n' "$SAVE_DIR"
    ./build-henpri/artemis-mac "$GAME_DIR" --os windows --save-dir "$SAVE_DIR"
  fi
else
  printf '请确认原版 savedata 的实际位置：%s\n' "$GAME_DIR/savedata"
fi
```

记下终端打印的新路径，以后以该路径作为 `--save-dir`。复制整个目录有助于一起保留选项、解锁状态、存档列表和缩略图；各个游戏版本的进度兼容性仍以实际读回为准。当前移植版写出的新档仅在本运行时中验收过，原版 Windows 程序反向读取尚未验证。

## 5. 基本操作与首次确认

- 鼠标左键：游戏内点击、推进和拖动滑块；自动、跳读、回想等使用游戏自己的界面。
- `Esc`、`Enter` 等按键交给游戏框架处理，具体效果取决于当前界面。
- `Control + Command + F` 或 `F11`：切换全屏；键盘设置可能要求同时按 `fn` 才发送功能键。
- `Command + Q`：退出。

首次启动只需确认自己关心的游玩链：标题进入剧情、文字与点击推进、BGM/语音/音效出声、影片实际播放；然后存档、退出进程、重新启动并读档继续下一句。合成测试和固定截图是开发回归工具，不是开始游玩的前置步骤。

## 6. 常见问题

| 现象 | 先检查什么 |
|---|---|
| 编译工具或 `cmake` 命令缺失 | 完成第 1 节；在同一终端确认 `xcode-select -p`、`cmake --version`、`pkg-config --version`。 |
| 构建报告 FFmpeg 库缺失 | 确认 `brew install pkgconf ffmpeg` 已成功；检查 `pkg-config --modversion libavformat libavcodec libavutil libswresample libswscale`。避免混用 Intel 和 Apple Silicon 的 Homebrew。 |
| 找不到基础包、启动未进入标题 | 确认路径指向含游戏数据的目录或直接指向正确的 `.pfs`，而非源代码目录；保留原包名及补丁文件名。 |
| 有画面但无声音或影片不播放 | 确认运行的是 `build-henpri/artemis-mac`，而不是以前用默认后端构建的其他产物；检查游戏音量、系统输出设备，以及影片散装目录是否完整。 |
| 存档列表为空或配置回到默认 | 确认本次 `--save-dir` 与上次相同；首次使用空目录本来就是新进度。原版进度按上面的副本流程导入。 |
| 保存失败 | 确认 `--save-dir` 已由 `mkdir -p` 创建、当前用户有写权限、磁盘有空间；先保留整目录备份再排查。 |

需要报告问题时，请写明提交 SHA、系统与芯片、游戏/补丁版本、启动命令和复现步骤。日志可在启动时保存到存档目录：

```sh
./build-henpri/artemis-mac "$GAME_DIR" --os windows --save-dir "$SAVE_DIR" > "$SAVE_DIR/runtime.log" 2>&1
```

分享前只截取相关日志并去除个人路径、对白等敏感内容；游戏资源、存档和原版程序留在本机。
