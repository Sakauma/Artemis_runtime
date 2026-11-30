# artemis-runtime — Artemis 兼容引擎

[![license](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](LICENSE)
[![version](https://img.shields.io/badge/version-0.1.0-informational.svg)](CHANGELOG.md)
[![platforms](https://img.shields.io/badge/platforms-Android%20%7C%20macOS%20%7C%20Linux-9cf.svg)](#平台支持)
[![ci](https://github.com/Sakauma/Artemis_runtime/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Sakauma/Artemis_runtime/actions/workflows/ci.yml)

> 仓库：<https://github.com/Sakauma/Artemis_runtime>（CI badge 需要仓库公开才能匿名显示）


## 项目目的与范围（重要）

- 本项目是为**在 macOS 上原生玩《HENPRI》**而做的 Artemis 兼容运行时。
  当前唯一实测作品是 HENPRI；**没有测试过其他游戏**，不声称其他作品可运行。
- 仓库**不提供、不下载、不分发任何原版游戏文件或资源**。要运行游戏，请自备
  合法取得的游戏数据；`tests/` 使用自绘合成夹具。
- 引擎代码来自上游兼容项目的演化；其余作品的"上游实测记录"只是历史陈述，
  本仓库没有复验（见下文「上游的实测记录」）。
- 当前未完成项和未验证项集中记录在 [docs/remaining-work.md](docs/remaining-work.md)。

自研、可自行编译的 Artemis Engine 兼容运行时：产出安卓 `libartemis.so`，
保留原有 JNI 导出和 NativeActivity 入口。Tyranor-Next 及原始 Android 壳的
接口要求、已知缺口和验证状态见[嵌入指南](docs/embedding.md#android-host-contract)。
文档入口见 [docs/README.md](docs/README.md)。

> **开发约束**：按文件格式、接口、标签语义和输入/输出行为定义兼容范围；
> 不复制或改写未经许可的第三方实现。不含 emote（M2 闭源中间件）等闭源组件，
> 不分发任何游戏资产；第三方代码按其许可证保留来源和署名。

**关于"实测游戏"的说法**

上游 `artemis-compat` 的 README 曾列出它测过的作品（《闪亮女友》《常轨脱离Creative》
《常轨脱离Creative 凸》《常轨脱离ReReCall》《甜蜜女友3》）。**那是上游 2026-09-14 的记录，
本仓库没有复验过这些作品**，也不再替它们背书。本条线（`Artemis_runtime`）实际验证过什么，
只看下面「平台支持 → 验证状态」和「实测记录」两节，并且两节都写明了是哪部作品、验到哪一步。

这个 fork 的代码由上游项目演化而来，上游 README 里关于生成方式的说明（DeepSeek/GLM）
属于上游陈述，本仓库不据此声明任何东西。

---

## 当前能力

| 模块 | 能力 |
|---|---|
| **包层** | pf8 读取器 + 自动派生密钥（`SHA1(file[7:7+index_size])`，20B 周期 XOR）+ 多包补丁链（`.000/.001/…` 覆盖）；链条未命中时回退读取包旁散装文件（`movie/*.mp4` 等，拒绝绝对路径与 `..`） |
| **配置** | system.ini 全平台节（WINDOWS/ANDROID/IOS/WASM/SWITCH/PS4） |
| **脚本** | Lua 5.1.5 嵌入 + `e` 桥表；`system/init.lua` 启动链、adv 框架；.iet 解释器（`[lua]`/标签/文本）；可重入原生 .asb runner（`ExecuteLine` + 事件返回帧 + 脚本栈、跨文件 call/return）；`$` 表达式求值（32 位整数/比较/逻辑短路/位运算/字符串/变量引用）；按键 override 与逐帧边沿派发；事件过滤器；auto-read |
| **文本** | 消息层 `chgmsg`/`print`/`rt` → stb_truetype **多行栅格化**；按层 font rect + wrap 折行；对齐/描边；ruby 注音与横排基本禁则/悬挂；逐字入场与批量字形绘制；点击补全再推进；按层多页 |
| **图层** | lyc/lyprop/lydel/lyevent；z 按官方 `spec/layer.md` **图层 ID 排序**；父子变换（位移 + 锚点缩放/旋转/翻转，逆矩阵命中测试）；draggable/dragarea 拖拽；真实 `lytween` 补间与 `trans` 过渡（rule 阈值擦除 + vague 羽化）；`lyshader` 移动端 GLSL 与中间层蒙版/裁剪 |
| **渲染** | GLES2 层合成器（stage 坐标 + SIDECUT letterbox 视口）；保留场景 FBO 供过渡与截图；`takess`/`savess` 快照 PNG（原子替换）；draw[] 层诊断日志 |
| **音频** | **stb_vorbis 分块流 + OpenSL ES 播放器**：BGM(循环)/SE/语音（`splay`/`seplay`/`voplay`）；`_a`→`_b` 曲目接续；逻辑声道 + 定时增益/声像与交叉淡化（`sfade`/`sxfade`/`sepan`…）；`[wait se=]`、`setonsoundfinish`；生命周期静音 |
| **视频** | **FFmpeg（可选）**解复用/解码：全屏或指定图层、循环、等待与取消键 |
| **存档** | Pluto 值图原生编解码；BOWS/1003 变量/图层日志与 BOWG 全局银行导入（经游戏 `onLoad` 恢复）；`save` 写独立 ARCV 兼容检查点（原子写入 + 校验）；场景 PNG 缩略图 |
| **E-mote** | PSB v2–v4（加密头、v2 指定 body 区间、宿主 seed）、MDF/zlib 与有限 `lzfs` LZ4 frame；RL/raw/CI8/DXT1/DXT3/DXT5/BC7、16bit（RGBA4444/5551/5650）/A8L8/RGBX8、mip 链（仅 level 0）、win/common 共享图集裁切；有限场景求值与 GLES 绘制（`src`/`icon`、motion 级 parameterize、帧色/priority、部分容器节点、stencil 标签与 stage alpha mask、有限网格形变）；`EmotePlayer` + Lua 代理支持变换/tint/灰度、变量、自动眨眼/选择器/attrcomp 移除、时间轴淡入淡出/blend 及几何命中。并非完整 SDK；具体证据、未知项与不实现边界见[能力说明](docs/emote-capability-evidence.md) |
| **输入** | 归一化键事件（`isDown`/`isPush`/`isDecide`/边沿）、触摸/tap、slider 拖拽、事件过滤器 |
| **JNI** | 六接口导出 + ANativeActivity + DebugBridge.nativeInstall 引导 |
| **日志** | `OutputLog(level,msg)` → `Artemis` tag / stderr；宿主 `SetLogSink` 次级输出钩子；tag[trace] 便于移植排障 |

## 平台支持

支持三个平台：**Android、macOS、Linux**。

| 平台 | 引擎核心（库） | 宿主 | 说明 |
|---|---|---|---|
| macOS (arm64) | ✓ | ✓ `artemis-mac` | Cocoa + legacy GL 宿主，实测可玩 |
| Android | ✓ 构建通过、导出符号检查通过 | ✓ JNI / NativeActivity | OpenSL ES 音频；**未做真机/等价验收**（宿主合同与逐像素对照仍缺，见「已知缺口」） |
| Linux | ✓ `HEADLESS/NULL` 构建，回归 35/35 | 不自带宿主 | 音频后端为 NULL；宿主可用 `EngineContext::SetAudioFactory` 注入自己的实现 |

**验证状态（别把它当成"都验证过了"）**

| 平台 | 验证到什么程度 |
|---|---|
| macOS | 真机实测可玩（标题/剧情/存档/CG/音频），有确定性 A/B 与逐像素对照 |
| Android | **只有构建与导出检查**：`libartemis.so` 能编出、JNI 符号齐全；未在真机跑过宿主合同验收，也没有和官方内核的同帧对照。README 下面「实测记录」里的真机结论来自**另一部作品**（闪亮女友），用于验证引擎在真机可玩，不等于本作等价 |
| Linux | CI 里跑完整回归（35/35 + sanitizer）；**没有自带宿主**，没有游戏运行验证 |

**刻意不做的目标**

- **Windows**：这些游戏本来就是 Windows 原生程序，运行时没有移植过去的理由；`_WIN32`
  条件编译分支也已删除，代码只针对 POSIX 目标。
- **OpenHarmony**：支持代码已移除（`OHAudio` 后端、`__OHOS__` 分支与 `OHAUDIO` 构建选项）。
  真要用请从上游 `artemis-compat` 取回对应分支。

音频后端由 `ARTC_AUDIO_BACKEND` 选择（`AUTO/OPENSL/APPLE/NULL`）。没有内建
后端的平台（如 Linux 桌面）可以继承 `artc::Audio`（vorbis 解码与按键位于基类，只需
实现 `Play/Stop/SetVolume` 等虚函数），并在 `Open()` 之前：

```cpp
artc::EngineContext ctx;
ctx.SetAudioFactory([] { return std::make_unique<MyAudio>(); });
ctx.Open(game_dir, "windows", {}, save_dir);
```

## 构建

依赖：CMake ≥ 3.16、C++17 编译器、**zlib**（存档/PSB/截图）。**FFmpeg**（libavformat/
libavcodec/libavutil/libswscale/libswresample）为可选项——未找到时视频解码编译为桩。

### 宿主测试构建（macOS / Linux）

```bash
cmake -B build-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-host -j8
```

### 宿主回归测试

合成夹具（自绘矩形字体 + 生成音调），不含任何商业游戏资源：

```bash
cmake -B build-test -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON
cmake --build build-test -j8
ctest --test-dir build-test --output-on-failure
```

### macOS 原生宿主（`artemis-mac`）

Cocoa 窗口 + legacy OpenGL 2.1 上下文，用真实 GL 渲染运行游戏。GLES2 入口与
GLSL ES 源码在 `src/render/gles2_headers.h` / `src/render/shader_compat.h` 中适配到
桌面 GL。该目标把核心以 `ARTC_HAS_GLES` 重新编译；`artemis_core`（CLI/回归）保持
无 GL 的数学实现，二者互不影响。

```bash
cmake -B build-mac -DCMAKE_BUILD_TYPE=Release
cmake --build build-mac --target artemis-mac -j8
./build-mac/artemis-mac "/path/to/game"      # 目录或 root.pfs；默认 --os windows
```

鼠标左键=点击/拖拽，方向键/回车/退格/Esc 映射官方 key id。

### Android 构建（NDK）

```bash
NDK=$HOME/Library/Android/sdk/ndk/<version>
cmake -B build-android \
  -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-21 \
  -DARTC_BUILD_JNI=ON -DARTC_BUILD_CLI=OFF
cmake --build build-android -j8
# 产物: build-android/libartemis.so
```

## 作为库嵌入

引擎本体是一个静态库 `artemis_core`（对外别名 `artemis::core`），不依赖任何游戏
资产；宿主只负责窗口、输入与 GL 上下文。最小接入：

```cmake
add_subdirectory(third_party/artemis-runtime)
target_link_libraries(your_host PRIVATE artemis::core)
```

```cpp
#include "core/engine_context.h"

artc::EngineContext ctx;
if (!ctx.Open(game_dir, "windows", {}, save_dir)) return 1;
// Start(true) 需要一个当前 GL 上下文；纯逻辑宿主（命令行/测试）传 false。
if (!ctx.Start(/*with_compositor=*/true)) return 1;

// 每帧：把宿主事件送进去，再驱动一次逻辑/绘制。
ctx.lua().SetMousePoint(x, y);
ctx.lua().PushKeyDown(key);
ctx.compositor().Draw();
```

宿主侧需要的回调（均为可选）：

| 回调 | 作用 |
|---|---|
| `compositor().SetPresent(cb)` | `[flip]` 时请求宿主交换缓冲 |
| `lua().SetCaptionHandler(cb)` | `[caption data=..]` 设置窗口标题 |
| `lua().SetCursorHandler(cb)` | `[mouse hide=..]` 显示/隐藏指针 |
| `lua().SetDialogHandler(cb)` | `[dialog]` 原生消息框/确认框/输入框 |
| `lua().SetJumpHandler/SetCallHandler` | `[jump]`/`[call]` 换脚本 |

`examples/embed/` 是一个可编译运行的完整例子（`cmake -S examples/embed -B build
-DCMAKE_PREFIX_PATH=<安装前缀>`）。公开头文件随 `cmake --install` 安装到
`include/artemis-runtime/`；完整的宿主契约
（Android JNI 导出、NativeActivity 入口、生命周期要求）见
[嵌入指南](docs/embedding.md)。

命令行工具与逐帧回归见下节。

## CLI 用法

```bash
artc list    <pack> [--key <hex>]      # 列出包内文件（不传 key = 自动派生）
artc verify  <pack>                    # 抽验首文件解密魔数
artc ini     <pack> system.ini         # 打印包内 ini
artc extract <pack> <name> [-o out]    # 抽取单个文件
artc runlua  <pack> system/init.lua    # 试运行启动脚本
artc runiet  <pack> <script>           # 运行 iet 剧本
artc asb     <pack> <name>             # 解码编译脚本
artc drive   <pack> --frames N --tap x,y@f   # host 帧循环驱动器（注入触摸复刻移动端）
```

## 上游的实测记录（本仓库未复验）

下面三行抄自上游 `artemis-compat`（提交 `b25533f`，2026-09-01，作者 Weiss-UltimateSavior），
是**上游作者的**测试记录。本仓库没有复验这些作品，也不据此声称任何兼容性或平台支持。

| 包 | 上游记录的结果 |
|---|---|
| 闪亮女友 `root.pfs`（安卓） | 真机可玩闭环：标题→故事→台词（坐标/折行）→点击推进→CG 切换→BGM/语音/SE 出声 |
| RealHentaiSituationDT `reaanidt.pfs`（PC，1047 文件） | 自动派生 ✓；ini 全平台节干净；148 个 .ast 多语言行格式完整解码 |
| カラーマリス `main.16.*.obb`（Android OBB，829 文件） | 自动派生 ✓；TTF/JPG 魔数全对 |

本条线自己验证过的只有 **HENPRI** 这一部，没有测试过其他游戏；范围见上面「平台支持 → 验证状态」。
Android 侧目前**只有构建与导出检查**。

## 接入官方模板壳

把 `build-android/libartemis.so` 放入官方模板 `app/src/main/jniLibs/arm64-v8a/`（替换官方库），
并在入口调用：

```java
com.ies_net.artemis.debug.DebugBridge.nativeInstall(
    getExternalFilesDir(null).getPath(),  // 数据目录（pf8 包所在）
    null);                                // 密钥 hex；null = 自动派生
```

> `nativeInstall` 是本项目自有的引导入口（官方 jar 之外的附加类，随本项目提供）。

原生 `[dialog]` 输入框（主人公取名等）由 `src/jni/java/com/ies_net/artemis/debug/NativeInput.java`
提供：把该文件一并放入 app 模块（与 `DebugBridge` 同级包路径）即可。缺少它时 `[dialog]`
会被当作取消，游戏改用默认名继续（不会卡死）。

## 诊断开关

引擎的调试通道都由环境变量打开，默认全部关闭，不影响发行构建：

| 变量 | 作用 |
|---|---|
| `ARTC_TEXT_SCALE=f` | 文字缩放系数（默认 1.0）。原版走 Windows GDI，`size` 是字符高度（em）；本引擎把 `size` 映射到字体的升部-降部跨度，两者差一个比值，这个系数用于和原版逐句对齐 |
| `ARTC_FIXED_CLOCK=1` | 用帧号驱动游戏时间，使同一脚本的两次运行完全可复现（A/B 与回归用） |
| `ARTC_PARALLEL_DECODE=0` / `ARTC_DECODE_THREADS=N` | 关闭并行解码 / 指定解码线程数（等价性对照） |
| `ARTC_LAYER_TRACE=1` | 打印 `lyc`/`lyprop`/字体/文本排版事件的详细轨迹 |
| `ARTC_FRAME_TRACE=1` | 打印慢帧（≥40ms）、慢解码与解码批次耗时 |

### UI 点击巡检（`tools/ui_click_sweep.py`）

`--ui-dump out.tsv@frame` 让宿主导出该帧所有“有效、可见、带 click 处理器”的图层
（id、有效矩形、key、handler、中心点命中的图层）；脚本据此逐屏枚举按钮，并在**独立进程**
里逐个点击（`--tap`），用 `click-audit` 日志区分：真正触发了 `btn_click` 后的动作、
框架过滤器主动吞掉（禁用/锁定按钮）、以及“命中但没有动作”的死按钮。

```bash
# 先构建宿主
python3 tools/ui_click_sweep.py --game <游戏数据目录> --workers 6
# 报告: /tmp/ui-sweep/report.md / report.tsv；失败日志: fail-*.log
```

覆盖标题、读取、存档、设置、场景、额外、回想、游戏内设置、CG 鉴赏、读取确认框、
消息窗口 dock。每个按钮点击前后各截一帧并比较 SHA-256：回调触发但画面完全没变的会标为
`NO_VISIBLE_CHANGE`（首轮 44 个全部是音频按钮/空槽/锁定 CG/滚动到边界等正常无操作）。
滑块等 drag 注册用 `--mode drag` 单独拖拽巡检；键盘用 `tools/ui_key_sweep.py` 注入
方向键/Enter/Esc/PageUp/PageDown 等；存读档往返用 `tools/save_roundtrip.sh`
（功能通过；含 E-mote 的场景读回后不保证逐像素一致，见 `docs/remaining-work.md`）。

确定性验收（8 帧：标题/剧情/读取/设置/回想/存档/读取确认/CG 鉴赏）：

```bash
tools/ab_check.sh [游戏链目录] [artemis-mac]
tools/save_roundtrip.sh [游戏链目录] [artemis-mac]
python3 tools/ui_key_sweep.py --game <游戏数据目录>
python3 tools/ui_click_sweep.py --game <游戏数据目录> --mode drag --only config,gameconfig,backlog
python3 tools/save_audit.py --game <游戏数据目录>     # 逐个存档做原生 vs ARCV 读回对比
```

辅助调试选项：`--hover x,y@frame`（只移动指针，打开 rollover 菜单）、
`--flick x1,y1,x2,y2@frame`（模拟滑动）、`--key vk@frame`（按键）。

字号标定可以用现成脚本：`tools/text-calibration.sh <data-dir> <save.dat> [frame] [scale...]`
会按多个 `ARTC_TEXT_SCALE` 渲染同一帧、打印各自实际 em 像素，并在有 Pillow 时生成
contact sheet，便于和原版逐句比对。

## 发布

版本历史见 [CHANGELOG.md](CHANGELOG.md)。用 CPack 生成带版本号的发布物：

```bash
cmake -B build-release -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON
cmake --build build-release -j8
ctest --test-dir build-release            # 36/36
cpack --config build-release/CPackConfig.cmake          # 二进制包
cd build-release && cpack --config CPackSourceConfig.cmake   # 源码包
```

产物形如 `artemis-runtime-0.1.0-<系统>-<架构>.tar.gz` 与 `artemis-runtime-0.1.0.tar.gz`。
源码包自包含：解到空目录后 `cmake -B build && cmake --build build && ctest` 可直接通过。
发布包只含源码/头文件/库/命令行工具，不含任何游戏资产。

## 非目标 / 已知缺口

HENPRI 移植线当前的未完成/未验证项见 [docs/remaining-work.md](docs/remaining-work.md)；下面是引擎层面的已知缺口。

- E-mote **非完整 SDK 等价**：有有限网格形变、部分模板/容器遍历与 stencil alpha mask 合成，但不保证任意模板实例化、所有 stencil 模式、复杂继承/深度/混合或独立阴影/光照模型；帧曲线 `zcc/ccc/cc` 仅接受、不应用，粒子/物理未实现。多文件 PSB 仍拒绝，ETC1/PVRTC 仍不支持
- E-mote 加密仅覆盖上述 PSB/seed 路径，不保证任意整包结构过滤或 `EmoteFilterTexture` 纹理 callback 等价；`lzfs` 不支持字典、链接块及拼接帧。差分变量、flags/Pass/Step 的官方语义，复杂模型视觉、真实游戏命中与当前源码设备矩阵仍待验证；不能由已有合成测试或历史冒烟宣称 E2/E3/E7/E9/E14/E16 全部完成
- E-mote 控制元数据已恢复多项官方 normal-path runtime 消费者，但**静态归属确认不等于项目实现**：transition/immediate/clamp/eyebrow/mouth/orbit/profile 及三个精确 face 默认名的项目支持与未知算法分开排期（其中 transition/immediate/orbit/profile 已接入，clamp/eyebrow/mouth 未实现），不能由眨眼/选择器/attrcomp 三项代表齐全。`CalcLayerFrameInfo` 不向 Lua 暴露且 native 输出结构未知；`serialize/unserialize` 按需延期，自有 `onLoad` 不保证表情/timeline/blend 精确恢复，也不证明所有游戏均无需求。见[逐键证据与排期](docs/emote-capability-evidence.md)
- E-mote 当前进度见[验收账本](docs/emote-plan.md)，**全计划（E1–E17）未全部完成**：ordered pair/getter、mirror 三态（有效 = metadata XOR 用户状态，`setMirror` 为项目扩展）、flags/Step/Skip/Pass、独立 `setQueuing`/`getQueuing` 已有实现与合成回归，`PlayingTimelineFlagsAt` 仍返回 stored flags（官方为 `|1`，未改）；有效 Z 通道、完整 affine + shape leaf、meshSync 有限作用域、meshCombinator 与同域 meshCombine 已接入。低位 sync、cc、屏障 anchor 补偿、异域等**降级加载**并记录 UnsupportedFeatures（不应用，非已支持）；真实 132 个 fg 模型的 Load 全部成功仅是加载级观察，仍非完整模型/官方兼容验收
- 固定官方 Android 样本的 Lua 表不注册 skipToSync/contains/hitTest（仅 isAnimating）；项目 `contains`/`hitTest` 是自有扩展。旧 SyncFrame/C++ SkipToSync 仅为 legacy 扩展，官方 native 使用 motion.tag sync 查询/lastTime fallback、独立 eventwait，不能照搬三来源结束优先级；TagSync 只读查询（`NextMotionSyncFrame`）已实现，Lua 不注册，真实等待流程未验，见[静态证据边界](docs/emote-capability-evidence.md)
- E-mote 格式/行为证据见[格式证据](docs/emote-format-evidence.md)。E10 的 transition/immediate/profile/orbit 已接入模型/播放器（有限、合成回归）；clamp、stereo、eye edge、eyebrow nodes、mouth shape 未实现。当前本机合成与构建时点：`build-test` 28/28、`build-cgl` 30/30（compositor 回归连续 5 次通过），`build-mac`/`build-android`/`build-consumer`/`build-consumer-android` 构建通过，Android 12 个入口导出检查通过——这些不代表游戏、设备或官方一致，导出/链接不等于 JNI 行为兼容
- E-mote 增量（分层，见[验收账本“增量补记”](docs/emote-plan.md)）：读档后 783 层场景 Mac 自研内核约 11→58fps（不带快照区间，单机观察；惰性 id 索引 + 变换记忆，回归 `compositor_index_regressions`），`EmoteScene::Load` 约 4.2s→约 50ms；蒙版缓存缺陷已修；眨眼闭眼帧不绘制 `shirome` 中段 type-0 是**由资产结构推断**的语义，无官方静态证据。手机官方内核 save0001 对照仅为 say_6 同场景不同帧的视觉一致观察（shi_36 未对照、0138 未闭环），**不是同变量同帧逐像素验收**；Android 宿主合同实机验收与插件重新构建发布（TyranorNext 内仍为旧 v29）未完成
- E14：Mac 读档复现（`artemis-mac --os android --save-dir <隔离目录> --tap … --snapshot …`，标题约第 1500 帧才可交互）与隔离采集工具已就绪；标题 1200 帧 exit0 无立绘，newgame 2600 因取名 modal 超时，未通过流畅游戏/完整矩阵验收；Mac 真实游戏已观察到自动眨眼并拍到完整闭眼帧（见主计划顶部“增量补记”；不等于官方逐像素一致）
- 仍缺：官方内核同状态逐像素对照（手机，进行中）、0138 闭环、Android 宿主合同（官方壳与 Tyranor-Next 各自 Activity/插件）验收、插件重新构建发布（Tyranor-Next 内 `libartemis-clean.so` 仍是旧版本，需更新 manifest `pluginVersion`）；E6 真实 v2 body 样本、E7 拆分样本、E8 移动端压缩格式样本缺；E13 不启动（无 Windows 运行环境）
- 原版任意 VM 状态快照、BOWS/BOWG **双向**写出、内嵌截图导入（自身 ARCV 检查点已可重启回读）
- HLSL 仅覆盖已验证游戏用到的 Artemis 运行时子集（register sampler、`ps()`、`tex2D`、常用内建），非通用 D3D HLSL 编译器
- 混合字体/嵌套样式、竖排、复杂 ruby 分配与完整字形塑形
- `.050+.051…` 巨大数据卷（`pf6` 旧代格式）读取器（`pf2`/明文 PF6 布局已支持）
- 密钥派生算法为独立课题；个别标题自定义魔数/密钥不在自动派生范围

## 许可

- 本仓库源代码（`src/`、`CMakeLists.txt`、`docs` 等）：**GNU GPL v3**（见 `LICENSE`）
- `third_party/lua-5.1.5`：MIT
- `third_party/stb_vorbis/stb_vorbis.c`：public domain / MIT（见文件头）

部分引擎行为修补与新增模块（音频分块流/声道、图层变换与补间、表达式求值、文本
/ruby、存档、视频、GLSL、E-mote 基础）吸收自 [NextScene](https://github.com/reAAAq/KrKr2-Next)
对 artemis-runtime 的 vendor 修补（其 `cpp/artemis/upstream/UPSTREAM.md`）。

GPL 不涵盖第三方组件——各组件按其自身许可分发（见 `THIRD_PARTY_NOTICES.md`）。
不含任何游戏资产、官方二进制或按标题的密钥。

> 本仓库**不包含任何游戏画面截图或游戏资产**：早先用于说明文本修复对比的截图
> 已移出仓库（画面版权归游戏权利方），仅保留在维护者本地。

## 目录结构

```text
src/
  pack/     pf8 读取器 + 多包链 + 散装文件回退 · PSB/MDF
  config/   system.ini 解析
  script/   Lua 引擎 + iet/asb 解释器 · 表达式 · Pluto 编解码
            · 原生存档(BOWS/BOWG/ARCV) · 输入状态 · auto-read
  render/   GLES2 合成器 + stb_truetype 文本 · 补间/过渡 · ly shader
            · 快照 PNG · 视频解码/播放（FFmpeg 可选）· E-mote(PSB/场景/播放器)
  audio/    声道混音 + Vorbis 分块流 + OpenSL ES 播放器（host 为桩）
  log/      OutputLog 管线 + 宿主 sink
  jni/      Android JNI 六接口 + ANativeActivity
  cli/      artc 宿主工具
  host/     macOS 原生宿主（Cocoa 窗口 + GL）
tests/      宿主回归（合成夹具）
third_party/  lua-5.1.5 (MIT) · stb_vorbis (public domain)
```
