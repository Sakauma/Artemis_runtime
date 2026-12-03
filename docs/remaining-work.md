# HENPRI 原生移植：未完成 / 未验证清单

> **历史记录，已退出当前状态入口。** 以下保留 2026-11-30 的排查清单及后续补充，
> 方便追溯旧问题与旧链接。现在请先读 [HENPRI 当前状态](henpri-status.md)。
> 本页下方的“当前”“未完成”“剩余”等表述均指当时阶段，并非最新版待办。

## 历史记录阅读提示

- 2026-12-03 已默认写 BOWS 主体与内嵌 ARCV v2 检查点，
  本页第 1 节“只写 ARCV”“BOWS 写出未实现”的描述已被更新。
- 12 月 3 日作者记录 8 档 × 3 帧最低 SSIM 全部为 1.000000，存档往返指定帧
  SHA-256 相同。第 3.5/3.6 节的旧视觉差异和中间诊断保留作历史，不作为当前结论。
- 新实现、原因和当次验证见[存档语义收口记录](vm-save-semantics.md#2026-12-0203-收口原生-vm-字段解码--读档语义修正)。
- 旧记录列出的 Android、其他作品、原版逐像素等价项目，不属于当前 HENPRI/macOS
  “人类可玩”目标的完成条件。新的问题按实际游玩影响记录，详见当前状态页。
- 下文原有数据、标题与相对链接保留，历史测试通过记录也只适用于各自的构建和日期。

---

更新：2026-11-30（提交 `49d3f4c` 之后）
适用仓库：`Sakauma/Artemis_runtime`（`main`）

本文件只记录 **HENPRI 移植线**仍欠的东西；引擎层已关闭/已定案的项不再列出。
项目目的、范围与"不提供游戏文件"声明见 [README](../README.md)。

## 0. 当前状态

- 注册表 **149/149** 个标签名全部有实现。
- 三套回归各 **36/36**：默认、Linux 形态（`HEADLESS/NULL`）、ASan；CGL/compositor 回归通过。
- macOS 宿主构建通过；确定性验收 **8 帧**（`tools/ab_check.sh`，`ARTC_FIXED_CLOCK=1`）：

  | 名称 | 参数 | 期望 SHA-256 |
  |---|---|---|
  | title @600 | `--frames 700` | `8749fb33796d8c01b1790dc93527b652dbfa07f463f39f818a80288e160feed9` |
  | story @3150 | `--frames 3200 --load-slot save0003.dat@2500` | `04747fd9b871324fda0745f2faec5b487ef62a5518155f8fe14f4bfb264846ce` |
  | loadui @1900 | `--frames 2000 --tap 440,845@1700` | `57f61fc7942d66f65e4c83caf7fb12567739733afd1c31fa4fcc2898a92e50f0` |
  | configui @1900 | `--frames 2000 --tap 1250,845@1700` | `fc334fb4a14ec5824802450e8252f60a0cb6e6bae761aad3d67be2f75e5d395e` |
  | backlog @3500 | `--frames 3700 --load-slot save0003.dat@2500 --key 151@3300` | `b21889d438da60d0a8948ae20da76205d28d5f18ce8e28bf9385bd00969ba659` |
  | saveui @3500 | `--frames 3700 --load-slot save0003.dat@2500 --calllua adv_save@3300` | `ed45d8d2ded38813d04e47a378191791dcbf12d58058feec24bcc606cdb8b375` |
  | loadyes @2500 | `--frames 2700 --tap 440,845@1700 --tap 192,370@2000 --tap 699,523@2250` | `a784a387e91912096d3dbc71da2a985fa4fff3b4df6e03bd2dd4dd27bdea3d9c` |
  | gallery @2400 | `--frames 2600 --tap 1110,845@1700 --tap 1448,216@2000` | `c415593fe1e03ac5e572c04f4cc4514103979c5b0df5afb91ae6a01663ecd697` |

  - 标题基线在 2026-11-30 的 B2 修正后**重新冻结**（旧基线是“每帧 4 条”错误节奏下录的）；
    新增的 6 个 UI 帧同批冻结。直接跑 `tools/ab_check.sh` 即可全部比对。
- 唯一实测作品是 **HENPRI**；没有测试过其他游戏。

## 1. 代码层未完成（已知、非阻塞本作通关）

| # | 项 | 现状 | 影响 |
|---|---|---|---|
| 1 | Android `ime` 真后端 | 目前是阻塞式原生输入对话框桩；JNI 目标本机未开启、无 NDK，改动**未经过编译验证** | 安卓端输入能用但不完整；首次 Android 构建需先编译确认 |
| 2 | `ime` overlay 自绘候选 | 非 `field` 分支用系统候选/组合代替原版 `ImmGetCandidateListW` 自绘 | 视觉/交互不是逐像素等价 |
| 3 | 查看器逐行排版 | 模型侧 min/max/scroll/边距字段已同构；逐行算法与 `+0x348` 布局记录未复刻（top margin/scroll 以 content offset 近似） | 引擎查看器（非本作框架回想）的排版细节不同 |
| 4 | HTTP 超时 / Host 头 | 重定向策略已对齐（GET 不跟随、POST 一跳）；超时与 Host 端口受 `NSURLSession` 限制 | 与原版网络栈不完全一致 |
| 5 | 原生 VM 快照 / `autosave.dat` 原版格式 | 写出的是本项目 ARCV 快照，不是原版 VM blob | 本机无法验证原版可读性 |
| 6 | BOWS/BOWG 双向写出、内嵌截图导入 | 未实现（自身 ARCV 检查点可重启回读） | 存档格式兼容范围有限 |
| 7 | `layer+0xa0` 写入者 / UAV(flags bit1) 路径 | 未定位 | 只影响中间渲染尺寸 override / 其他作品 |
| 8 | 引擎查看器的 `[backlog] layer=`/`hide=` 属性 | 接受并记日志，未实现语义 | 仅影响依赖这些属性的作品 |

## 2. 必须原版环境才能验证（不是"没做"）

| # | 项 | 需要什么 |
|---|---|---|
| 1 | 原版能否读取本项目写出的存档 | 原版 Windows 程序 |
| 2 | 与**原版**同变量、同帧逐像素对照 | 原版运行环境/录屏（当前 A/B 只是本项目自建基线） |
| 3 | 视频循环 `loop=1` 首轮 EOF 是否回调 | 原版 Windows 实测 |
| 4 | 声音两条 EOF 路径（`+0x40/+0x88/+0x90`）的精确语义 | 原版 Windows 实测 |
| 5 | `hide` 输入命令 4 的默认键位 | 本作 `hide` 0 调用；由宿主配置 |
| 6 | Android 宿主合同/真机验收（含 `ime` 桥） | Android 设备 + NDK |

## 3. 已关闭、不要再列为缺口

- video 结束回调：`CVTheora` vtable `0x1403616d8`、回调 `+0x30`、EOF `0x14001637f`。
- sound 结束回调：`CSoundPlayer` 回调 `+0x50`、EOF `0x140162781`/`0x14016297b`；
  显式 sstop 不触发（已用 `CancelSoundFinish` 对齐）。
- `hide` mode 5：不是计时转场；已实现 `NotifyHideToggle()`。
- `anime` `loop`：默认 -1 无限，`loop=N` 播 N+1 次（已修）。
- VM `[r9+8]` 分派 ABI：`rcx=payload`、`rdx=Tag*`、`r8b=回放标志`。
- runner 每帧步数（B2）：已改为跑到等待态；标题基线重新冻结。
- `savess` 默认尺寸、`calllua` 过 TagFilter、click penetration、push 自动重复、
  `backloglayer`/`ime` 标签级实现、backlog displayed range。

## 3.5 UI 自动化巡检的覆盖与缺口

- 已自动巡检（`tools/ui_click_sweep.py`）：标题、读取、**存档**、设置、场景、额外、回想（in-game）、
  游戏内设置（Esc）、CG 鉴赏、读取确认框、**消息窗口 dock**（`1.80.mw.bt.dc.*`，
  用 `mwarea_open` 打开）。2026-11-30 全量（带像素差）：**131 OK / 59 FILTERED /
  32 SKIPPED / 44 NO_VISIBLE_CHANGE / 0 DEAD / 0 ERROR**。
- `NO_VISIBLE_CHANGE` 逐个核查过：36 个是 extra BGM（纯音频）、2 个是未解锁 CG、
  3 个是空存档槽/无快速存档、6 个是回想页在顶/底边界的滚动/日志项；均为正常无操作。
- 拖拽巡检（`--mode drag`）：配置/游戏内设置 4 个滑块 + 回想滑块 = 5 个 `DRAG_OK`；
  1 个 `DRAG_MISS`：回想全屏透明拖拽层 `500.0.drag`——它的 dragin 注册没有 `name/key`，
  框架 `event_lyevent` 在 `btn.name` 存在时按“按钮组不匹配”返回 1 吞掉 dragin，
  所以拖拽不启动。这是框架门控（PC 鼠标路径），不是死按钮；移植侧已保证被过滤的 drag
  不会移动透明层（避免副作用）。
- 键盘巡检（`tools/ui_key_sweep.py`）：7 屏 × 11 键，35 个 `BOUND`、42 个 `UNBOUND`、
  **0 ERROR**；方向键/Table/Backspace 在本作菜单里本来就没绑定，Enter/Esc/PageUp/PageDown/Space 可用。
- 存读档往返（`tools/save_roundtrip.sh`）：读 save0003 → 在存档页写入空槽 09 →
  新进程读回 save0009，**功能通过**（dat/png 写入、checkpoint restored、无 Lua 错误）。
  读回画面与源存档同帧不逐像素一致（多出 `zzamask` 遮罩层、缺少 E-mote 动态部件），
  这是已记录的 E-mote 恢复限制，不是新问题。
- 巡检只验证“点击后框架动作函数被调用 + 无 Lua 错误”，不判断游戏内状态/画面是否符合预期；
  逐像素仍需原版对照。

## 3.6 存档读回视觉审计（2026-11-30）

`tools/save_audit.py` 对 `savedata/save0001..0008.dat` 逐个执行：原生读档 → 引擎 `[save]`
（`--savetag`，避开存档 UI）→ 新进程读回 ARCV 副本；在载入后稳定帧 3600/3700/3800 比较
SSIM、图层 id 集合并生成左右对比视频。

结果（min SSIM / 缺 E-mote 脸层数）：

| 存档 | SSIM | 缺脸层 | 结论 |
|---|---|---|---|
| save0001 | 0.9501 | 7 | 读回缺 `1.80.mw.bb.2*` 脸部层 |
| save0002 | 1.0000 | 0 | 一致（早期帧的 0.037 是淡入过程，已排除） |
| save0003 | 0.9984 | 0 | 基本一致 |
| save0004 | 0.9260 | 7 | 缺脸层 |
| save0005 | 0.9724 | 0 | 基本一致（多 1 个遮罩层） |
| save0006 | 0.9906 | 0 | 基本一致 |
| save0007 | 0.9396 | 7 | 缺脸层 |
| save0008 | 0.9864 | 0 | 基本一致 |

**补充核查（同日）：所谓“缺脸层”是误报。** 三个存档里缺失的
`1.80.mw.bb.2*` 都是 `tex=0x0 wh=0x0` 的**空容器层**，没有像素。把读回缺的 7 个层
补回去后，画面与补之前**逐像素 0.0% 差异**，SSIM 仍是 0.94；因此不是“读回缺脸”，
而是空容器 id 不在 dump 里。真正的 6% 像素差集中在**对话框文字/角色区域**，不是缺少脸部图层。
2026-12-01 进一步修复：checkpoint 现在会保存文本层的 `font`/`print` 命令，
并在 `onLoad` 后文字层被清空时重放（替换而不是追加）。save0007 读回后
`1.80.mw.adv_adv` 恢复为 806×118/31 glyphs、`adv_name` 为 606×56/2 glyphs，
与原生存档一致。剩余差异是**角色表情被冻结在存档时的部件**：对照
`brow/eyes/lips` 三张图，原生 +100 帧后会变成 `a_brow0003/a_eyes0008/a_lips0016`，
ARCV 读回仍是存档时的 `a_brow0007/a_eyes0019/a_lips0008`。说明 E-mote 表情
计时/更新状态没有随存档恢复，后续脚本没有重新触发；要完全一致需序列化
E-mote 计时/当前 motion，或恢复脚本中负责表情更新的 pending 流程。

## 4. 验证命令

```bash
cd <repo>
cmake --build /tmp/artemis-rel --parallel 8 && ctest --test-dir /tmp/artemis-rel -j8
cmake --build /tmp/artemis-ll  --parallel 8 && ctest --test-dir /tmp/artemis-ll  -j8
cmake --build /tmp/artemis-san --parallel 8 && ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/artemis-san -j8
cmake --build build-mac --target artemis-mac artc -j8

ARTC_FIXED_CLOCK=1 build-mac/artemis-mac <game-chain> --os windows \
  --frames 700 --window 800x450 --snapshot /tmp/title-$(date +%s).png@600
ARTC_FIXED_CLOCK=1 build-mac/artemis-mac <game-chain> --os windows \
  --frames 3200 --load-slot save0003.dat@2500 --snapshot /tmp/story-$(date +%s).png@3150
```

> 仓库不含任何游戏资产；`<game-chain>` 指向你自己合法持有的游戏数据。
