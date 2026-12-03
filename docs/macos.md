# 在 Mac 上构建和运行 HENPRI

## 1. 准备编译工具

打开“终端”，安装 Xcode Command Line Tools：

```sh
xcode-select --install
```

安装完成后检查工具和终端架构：

```sh
xcode-select -p
uname -m
```

Apple Silicon 终端应显示 `arm64`；若是 `x86_64`，关闭终端的 Rosetta 模式。

安装 [Homebrew](https://brew.sh/) 后，用它准备依赖：

```sh
brew install cmake pkgconf ffmpeg
```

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

程序生成在 `build-henpri/artemis-mac`，通过终端启动。构建脚本会启用 Apple 音频和 FFmpeg 影片解码。更新源码后，重新运行同一条构建命令。

查看程序架构：

```sh
file build-henpri/artemis-mac
```

输出中应有 `arm64`。如果用 Git 获取了源码，可以这样查看提交号：

```sh
git rev-parse HEAD
```

## 3. 准备游戏数据

将游戏放在仓库之外，例如 `$HOME/Games/HENPRI`。保留原有文件名、补丁和影片目录：

```text
HENPRI/
├── root.pfs
├── root.pfs.000       （若该版本包含）
├── root.pfs.001       （若该版本包含）
├── movie/            （保留原有影片相对路径）
└── savedata/         （原有存档，先保留不动）
```

启动时可以传游戏目录，也可以直接传 `root.pfs` 路径。补丁按原编号自动加载，较大的编号优先；`movie/` 等散装文件从资源包旁的相对目录读取。

## 4. 使用独立存档目录启动

在仓库根目录运行，第一行换成自己的游戏路径：

```sh
GAME_DIR="$HOME/Games/HENPRI"
SAVE_DIR="$HOME/Library/Application Support/Artemis_runtime/HENPRI"
mkdir -p "$SAVE_DIR"
./build-henpri/artemis-mac "$GAME_DIR" --os windows --save-dir "$SAVE_DIR"
```

这里的 `--os windows` 选择游戏的 Windows 配置。

`--save-dir` 指向移植版的进度和配置目录，每次启动使用同一路径。备份时先退出游戏，再复制整个目录。

**不要省略 `--save-dir`：**省略后会写入游戏目录已有的 `savedata/`，或直接写到资源包旁，可能覆盖原版进度。

### 可选：导入一份原版存档副本

先退出游戏。下面会新建一个目录，复制原版 `savedata/` 的全部内容，再用这份副本启动，保留原档和已有的移植版进度：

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

记下终端打印的新路径，以后将它作为 `--save-dir`。新写出的存档在本移植中可读回，Windows 原版反读尚未测试。

## 5. 基本操作

- 鼠标左键：点击、推进剧情、拖动滑块。
- 自动、跳读、回想、设置等使用游戏内菜单。
- `Esc`、`Enter`：按当前游戏界面的绑定操作。
- `Control + Command + F` 或 `F11`：切换全屏；键盘设置可能要求同时按 `fn` 才发送功能键。
- `Command + Q`：退出。

第一次运行可以试一下声音、影片，以及存档后退出、重开读档是否正常。

## 6. 常见问题

| 现象 | 先检查什么 |
|---|---|
| 编译工具或 `cmake` 命令缺失 | 完成第 1 节；在同一终端确认 `xcode-select -p`、`cmake --version`、`pkg-config --version`。 |
| 构建报告 FFmpeg 库缺失 | 确认 `brew install pkgconf ffmpeg` 已成功；检查 `pkg-config --modversion libavformat libavcodec libavutil libswresample libswscale`。避免混用 Intel 和 Apple Silicon 的 Homebrew。 |
| 找不到基础包、启动未进入标题 | 确认路径指向含游戏数据的目录或直接指向正确的 `.pfs`，而非源代码目录；保留原包名及补丁文件名。 |
| 有画面但无声音或影片不播放 | 确认运行的是 `build-henpri/artemis-mac`，而不是以前用默认后端构建的其他产物；检查游戏音量、系统输出设备，以及影片散装目录是否完整。 |
| 存档列表为空或配置回到默认 | 确认本次 `--save-dir` 与上次相同；首次使用空目录本来就是新进度。原版进度按上面的副本流程导入。 |
| 保存失败 | 确认 `--save-dir` 已由 `mkdir -p` 创建、当前用户有写权限、磁盘有空间；先保留整目录备份再排查。 |

仍有问题时，附上源码版本、系统、芯片、游戏版本和复现步骤。用下面的命令保存日志：

```sh
./build-henpri/artemis-mac "$GAME_DIR" --os windows --save-dir "$SAVE_DIR" > "$SAVE_DIR/runtime.log" 2>&1
```

分享日志前删去个人路径和游戏正文。
