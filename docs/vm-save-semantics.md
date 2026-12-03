# 存档语义：从 ARCV 图层快照到 BOWS 与 VM 状态恢复

> 这是一份按时间追加的调查笔记。前半段的「当前」指调查当时；12 月 3 日已切换为 BOWS 主体与内嵌 ARCV v2 检查点。只查现状请读 [HENPRI 移植状态](henpri-status.md)；复核实现时请从本文后半的「2026-12-02/03 收口」开始。

## 结论先行

原版 Windows 引擎保存的是 **脚本 VM 快照**（VM 位置/状态 + 脚本变量），
不是“当前合成器图层命令”。当前 `SaveSnapshot` 的 ARCV v2 是图层快照，
这是“存档后表情/画面偏旧”的根因，不能靠额外的“存档前钩子”修。

## 证据

- `notes/audit-flow.md`（HANDOFF 仓库）：原版落盘内容为
  “VM 快照（位置/状态 + 脚本变量）”，并注明我们的 `SaveSnapshot` 是
  “近似（我们更结构化，但覆盖面不同）”。
- 实测 save0003：原生 3300 帧表情为
  `a_brow0005/a_eyes0013/a_lips0009`，而 UI 存档写出的 ARCV 里是
  `a_brow0004/a_eyes0010/a_lips0004`。读档只是忠实恢复了偏旧的图层。
- 因此：不是读档丢状态，是保存时抓错了状态源。

## 正确方向

1. 存档以 VM/脚本状态为准，图层只是该状态的派生物；
2. UI 层与游戏场景层分离，存档 UI 重建不影响 VM 场景；
3. 读档由 VM 状态重建画面，而不是回放 UI 处理后的图层命令。

## 实施步骤

1. 复用 `src/save/native_save.{h,cpp}` 的 `EncodeNativeSave`，先用
   “解码原生存档 → 重新编码 → 读回”验证原生格式路径能恢复表情；
2. 把 ARCV 的 `scene` 从“合成器快照”改为 VM 场景状态（图层命令日志），
   或直接输出 BOWS 原生格式；
3. 移除 `--savetag` 强制存档/表情强制恢复等诊断性补丁，不作为正式路径；
4. 用 save0003 的合法 UI 存档重跑对比：原生 vs 编码后读回，表情/文字应一致。

## 当前状态

- 文字层 `font`/`print` 序列化已修复（`e691834`）；
- 表情相关实验代码全部回退；
- 仓库干净，等待按上述第 1 步开始实现。

## 2026-12-02 进展：定位原生 VM 字段

解压 `save0003.dat` 的 BOWS 后，根对象字段（field id → 内容）里可以确认：

- `24` 文本命令、`26` 图层命令、`30` 变量库（已有解码）；
- `2/3/4/6/...` 出现 `macro.iet`、`system/save.asb`、`system/script.asb` 和 PC 值，
  这是原版 VM 的脚本栈/调用位置，不是合成器图层；
- 例如 field 4：`... 'system/script.asb' 28 00 00 00 ...`（pc=0x28）；
- `28/29` 是音频命令（splay/seplay），`63..65` 是场景/状态数值，`25/66/67` 是
  部分图层序列化数据。

结论：原生存档的 VM 状态就在这些我们尚未解码的字段里。下一步应解码
field 2/3/4/6（脚本栈 + PC）到 `CheckpointFlow` 等价结构，而不是继续用
“图层快照 + ARCV flow”近似。

## 2026-12-02/03 收口：原生 VM 字段解码 + 读档语义修正

### 1. 原生 BOWS 的 VM 字段（反汇编 + 8 档实测）

完整规格见 `/Users/egor/games/HENPRI-port/notes/bows-vm-fields.md`（818 行）
与解析器 `notes/bows_vm_dump.py`。关键结论：

- 根字段 **3 = 当前 `CArtemis::CCaret`**（`core+0xb68`）；**4 = CCaret 返回栈**
  （`core+0xc78`，先进后出，栈顶最后一项）。二者序列化器都是 `0x1400b5e20`。
- CCaret 布局：`state(u32) / prev_state(u32) / file(string) / line(u32) /
  子 caret 数(u32)+递归 / Command`；`line` 是**可执行行序号**（不含 label，
  从 0 计数），不是字节偏移。
- Command（`0x1400a2a90`）：`源码行号(u32) / 命令名(string) / attrs map`。
- 实测：7 个存档 field 4 相同（都在存档按钮 `calllua clickEnd` 路径里保存，
  `system/script.asb` 可执行行 40）；save0002 从 `select_exittrans` 过渡路径保存，
  有 2 帧。field 3 在 8 档里都是 `system/save.asb:3`。
- **field 3/4 不是剧情进度**：剧情在 field 24/26/30（文本/图层/变量，含
  `scr/log/btn` pluto blob）等 per-save 字段里。field 3/4 只描述“保存动作发生时
  脚本 VM 停在哪个调用链”，用于读档后让 VM 从正确位置继续。
- 其它标量：field 1=automode、2=skip 总开关、5=autosave 0/1/2、6=rclick allow、
  36=macro 栈、51=rclick 脚本、73/74=commandskip/controlskip。
- 保存顺序：**onSave 回调 → 序列化根对象 → 写 BOWS/saveg.dat/system.dat**；
  读档顺序：**反序列化根对象（含 VM）→ onLoad**。

### 2. 实现（本轮）

- `src/save/native_save.{h,cpp}`：新增 `NativeCommand` / `NativeCaret` /
  `NativeVmState`；`DecodeNativeSave` 解出根字段 1/2/3/4/5/6/36/51；
  `EncodeNativeSave` 在调用方提供 VM 状态时按原版布局回写这些字段
  （不提供时字节布局与旧版完全一致）。字段边界严格校验，截断/越界整体拒绝。
- `AsbRunner::MapNativeCaret`：可执行行序号 → 端口原始行索引（含 label），
  并用 Command 的命令名/源码行交叉校验；`BuildFlowFromNativeVm` 把
  “当前光标 + 返回地址栈”转成 `CheckpointFlow`：当前光标取命令行，栈帧取
  “调用命令的下一行”，**不产生任何 wait**。
- `LuaEngine::LoadSnapshot` 原生分支：反序列化后、`onLoad` 前恢复该 VM 光标/栈
  （映射失败只告警并回落到旧行为），与 `0x14013e6a0` 的顺序一致。
- `LoadSnapshot` ARCV 分支：只恢复光标/调用栈，**丢弃捕获的瞬时 wait**。
  原版读档后由框架 `onLoad`（`system/adv/fileio.lua:restore()`）重新建立点击/计时
  wait；把保存点的点击 wait 一起还原会让 `onLoad` 末尾的 `jump main_blj` 落在
  “已恢复的同一 pc”上并被 wait 挡住，消息块不再执行 → `1.80.mw.bb.2*`
  E-mote 层永远不重建（save0001/4/7 的 0.95/0.93 根因）。
  `AsbRunner::RestoreFlow` 内部加载脚本时也不再重跑 `.iet` 的 load-time `[lua]`
  块（原版 VM 读档只重建光标/栈，不重放文件初始化副作用）。

### 3. 固定时钟下的确定性音频（测试稳定性）

`ARTC_FIXED_CLOCK=1` 时，`[wait se=]`/`setonsoundfinish` 原来依赖 CoreAudio 的
真实播放头：save0003 的语音恰好在第 3600 帧前后结束，参考进程同一会话两次运行
会在 3600 帧差 1~3 帧（表情部件形状不同），审计 SSIM 在 0.9985/1.0 间抖动。
修复：`Audio::DurationMs(key)`（解码帧数/采样率）+ `AudioChannels` 的
确定性时钟（非循环 voice 按游戏时钟的时长结束，循环 voice 永远播放），
仅在 fixed-clock 模式启用。A/B 8 帧哈希不变。

### 4. 验证（2026-12-03）

- `tools/save_audit.py` 8 档 × 3 帧：**8/8 min SSIM = 1.000000**，
  `missing_face=0`、图层数逐档一致（`~/games/HENPRI-port/save-audit/report-2026-12-03.md`，
  默认原生 BOWS + sidecar 格式下复测）。
- `tools/ab_check.sh`：8/8 冻结帧通过。
- `tools/save_roundtrip.sh`：读 save0003 → 存档页写 09 → 新进程读回，
  读回快照与源存档同帧 **sha256 相同**（`04747f…`），不再是“已知差异”。
- `/tmp/artemis-rel`、`/tmp/artemis-ll`、`/tmp/artemis-san`：各 36/36；
  `/tmp/artemis-cgl`：`retained framebuffer regression passed`；宿主构建通过。

### 5. 默认格式切换（2026-12-03）

**`SaveSnapshot` 现在默认写原生 BOWS + ARCV v2 sidecar**：

- BOWS 主体：变量库（field 30）、图层命令（field 26，按层 id 分组）、
  文本命令（field 24）、VM 光标/返回栈（field 1/2/3/4/5/6/36/51，来自
  `AsbRunner::CaptureNativeVm`）。
- Sidecar：root **field 200**（`kNativeSidecarField`），内容为完整 ARCV v2
  检查点（瞬时 wait、macro scopes、backlog 页、audio 重放表、lyevent 注册、
  文本重放日志）。payload 自带 `ARCV` 头，原版读档器按目录忽略未知 id。
- 读档优先级：有 sidecar → 走 `RestoreCheckpointV2`（与旧 ARCV 完全同一路径）；
  无 sidecar（原生存档）→ 走原生字段回放 + VM 光标恢复。
- `RepairCompatibilitySaveDates` 现在同时识别 `ARCV`/`BOWS`/`BOWX` 槽位。
- 迁移：旧 ARCV v1/v2 槽位仍可读；新槽位没有“旧格式 reader 无法识别”的
  兼容问题（本移植自己读）。

### 6. 仍未做 / 后续

- 原版 HENPRI.exe 读取本移植写出的 BOWS 属于跨引擎互操作，本机无 Windows
  运行环境（也未使用 CrossOver），未验证；这不影响本移植自身存读档。
- `saveg.dat` (BOWG) 原版 field 2 是 `{name,size,bytes}` 三个 blob
  （g.script/g.system/g.config）；现有 `DecodeNativeGlobals` 按
  `map<string,string>` 读恰好能消费同名 key+blob，但语义上应补专门解析。
- 以上均为非阻塞项。
