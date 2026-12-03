# 引擎维护笔记

这里记录修改核心代码时容易遗漏的约定。构建和测试命令从仓库根目录运行。

## 1. 修改依据

游戏行为以 HENPRI 的实际运行情况为准。修改解释器或渲染结果时，先保留一个能重现问题的场景，再补回归测试。实现依据是文件格式、接口和可观察的行为，引用外部代码时保留来源和许可。

## 2. 模块分层与依赖方向

```text
host / jni / cli
  └─ core：EngineContext
      ├─ script → render
      ├─ audio / pack / config
      └─ util / input / save
```

`EngineContext` 负责创建各模块。引擎模块不引用 `core/`；`render/` 不引用 `script/`；脚本的头文件用前置声明，渲染实现的 include 放进 `.cpp`。公共类型放在 `util/`、`input/` 或 `save/`。

## 3. 标签分发

入口在 [lua_tag_dispatch.cpp](../src/script/lua_tag_dispatch.cpp)。`RawTagTable` 先处理需要直接读 Lua 表的标签，再通过 `TagTable` 分发解析后的属性。`seton* / delon*` 由 `TagGenericSetOn` 接续处理。

新增 handler 放到对应的 `lua_tags_*.cpp`，声明放进 `lua_engine.h`：

```cpp
bool TagXxx(const std::string& tag, TagAttrs& attrs);
```

返回 `false` 表示当前 handler 未处理。依赖合成器的标签先检查 `compositor_`。`font` 的 raw handler 记下高度后还会进入公共处理，这个返回值有意保留。

点击等待标签是 `@ / p / clickwait`；`rp` 是翻页。未注册标签保持 no-op，并在首次遇到时输出 `tag[trace]`。

## 4. GL 与文字资源

`ARTC_HAS_GLES` 选择真实图形实现。合成器同时有无 GL 的实现，修改公开接口时两处一起更新。

`STB_TRUETYPE_IMPLEMENTATION` 只在 `glyph_atlas.cpp` 定义；`STB_IMAGE_IMPLEMENTATION` 只在 `compositor.cpp` 的 GL 部分定义。

字形图集按 glyph、字号、描边和颜色缓存。图集重建后旧 Entry 失效；换字体与 `ReleaseGl` 都会清理缓存。文字层使用共享图集，判断是否有内容时同时检查纹理和 glyph 列表。

## 5. 资源包

`Pf8Reader::Open` 建立归一化索引，同名记录取首条。UTF-8 路径未命中时再尝试 CP932。包之间则由补丁链决定覆盖顺序。

Reader 持有文件描述符，按偏移使用 `pread`，不复制 Reader 对象。XOR 相位从每个文件数据的起点计算，分段读取也沿用该相位。

## 6. 存档

文件经 `save_storage.cpp` 写入：排他创建临时文件、完整写入、`fsync`，最后 rename。失败时保留旧文件。

新档是 BOWS，根字段 200 内嵌 ARCV v2 检查点。读档时先恢复执行位置和调用栈，清除瞬时 wait，再运行游戏的 `onLoad`；它负责重新建立等待与演出流程。恢复脚本文件时不重跑加载期的 Lua 块。相关实现和排查过程见[存档语义](vm-save-semantics.md)。

## 7. 日志

Lua 宿主调用使用 `PCallTraceback`，错误附带 Lua 栈。引擎日志经过 `OutputLog`，Mac 输出到 stderr，宿主也可安装 log sink。

帧循环与逐字渲染中的诊断要限频，避免每帧分配日志字符串。现有 `tag[trace]` 和脚本加载日志可用于检查执行顺序。

## 8. 测试规范

测试位于 `tests/*_regressions.cpp`，注册在 `tests/CMakeLists.txt`。资源夹具见 [tests/data](../tests/data/README.md)，脚本与包可在测试中生成。

| 修改部分 | 主要测试 |
|---|---|
| 剧情与调用栈 | `asb_runner_regressions`、`iet_regressions` |
| 写盘与恢复 | `save_regressions`、`checkpoint_regressions`、`runtime_regressions` |
| 字形和图层索引 | `glyph_atlas_regressions`、`compositor_index_regressions` |
| 流式音频与对象寿命 | `audio_stream_regressions`、`audio_ownership_regressions` |
| JNI 与窗口状态 | `android_jni_util_regressions`、`android_renderer_lifecycle_regressions` |

<a id="9-提交前验证清单全部通过才可交付"></a>

## 9. 本地验证

常规[回归命令](../CONTRIBUTING.md)不需要游戏数据。修改 GL 路径时，在有图形会话的 Mac 上运行 CGL 测试：

```sh
cmake -S . -B build-cgl -DARTC_BUILD_TESTS=ON -DARTC_TEST_CGL=ON -DARTC_BUILD_MAC_HOST=OFF
cmake --build build-cgl --target compositor_regressions --parallel 4
./build-cgl/tests/compositor_regressions
```

接着用 [Mac 播放器](macos.md)操作修改涉及的界面。剧情相关改动检查连续推进与读档后下一句；渲染检查对话、补间、转场、视频和 E-mote。

## 10. 对象与输入

E-mote 的 Lua 代理通过 userdata 与 live registry 跟踪对象，保留 `__gc` 和失效检查。表达式求值保留短路顺序与递归深度限制。Pluto 编解码器使用 longjmp，跨调用的 C++ 对象寿命需要特别留意。

`InputState` 的确认动作在鼠标释放沿、键盘按下沿触发。`EndFrame` 清除输入边沿，每个逻辑帧只执行一次。

## 11. 旧版设计记录

[第一轮优化](notes/optimization-tier1.md)记录标签分发、资源索引和字形缓存；[第二轮](notes/optimization-tier2.md)记录对象装配、音频供给和重绘；[第三轮](notes/optimization-tier3.md)记录测试与打包。旧测试数字和待办保留在各篇的日期记录中。

## 12. 引擎装配

`EngineContext` 持有 `PackManager / Audio / AudioChannels / Compositor / LuaEngine / AsbRunner`。宿主使用访问器，不再创建另一套模块对象。

- `Open`：读包和配置，创建音频与舞台对象。可在创建窗口前调用。
- `Start(true)`：在当前 GL 上下文中初始化图形和 Lua；无窗口程序用 `Start(false)`。
- `BootFramework(false)`：运行启动框架。CLI 的立即排空启动队列模式使用 `true`。
- `ResetSession`：删除 Lua 和 runner；要重新开始，再执行 `Start / BootFramework`。
- `Shutdown`：释放全部资源，之后可打开另一份数据。已开始图形会话时，在销毁 GL 上下文前调用。

`LuaEngine` 使用音频的非拥有指针。`[alldelete]` 停止声音并清逻辑声道，保留音频对象。

## 13. 音频线程

OpenSL 后端由 feed 线程解码，回调从 `PcmRing` 取数据并入队。ring 是单生产者、单消费者结构；预填在 voice 发布前完成。voice 用共享引用保证 feed 快照和回调期间对象存活，最后销毁 OpenSL 对象时等待回调退出。

源已结束且 ring 为空时停止入队；暂时缺数据时填静音并累计 underrun。

Apple 后端由 AudioUnit 回调读取流，音量、声像与播放进度在 [audio_apple.mm](../src/platform/apple/audio_apple.mm) 中处理。修改某一后端前先核对对应的回调与销毁线程。

<a id="14-渲染热路径与重绘门控t2-2-落地模式"></a>

## 14. 渲染热路径与重绘门控

合成器复用 `draw_sorted_ / draw_textures_ / draw_glyph_runs_ / draw_mesh_vertices_` 等缓冲。索引和变换缓存减少同一帧内的重复查找：

- 图层插入、删除、清空或改名后调用 `InvalidateLayerIndex()`。
- 修改 `effect.emote_owner` 后调用 `InvalidateEmoteOwners()`。
- `TransformCache` 只在图层和属性不变的遍历范围内使用。
- 文字等待查询先跳过没有文字的层，再计算有效矩形。

改变画面的入口增加 `revision_`。宿主在 revision 改变或仍有动画、转场、逐字文字时绘制。新增画面来源也要接入 revision；视频已通过 `SetPixels / SetProps` 更新它。

静止帧跳过的是绘制和交换缓冲，逻辑帧里的 `Update / EndFrame` 仍执行。解码任务的上传也在重绘判断前处理。窗口恢复和会话重启后强制画一帧。

## 15. 帧节奏

Android 绘制帧用 `eglSwapInterval(1)` 限速。没有交换缓冲或 swap 未限速时保留空闲等待，避免静止场景忙循环。`Renderer::ApplySwapInterval` 在 surface 初建和重新附着时设置 interval。

暂停时停止游戏时钟并丢弃物理输入。恢复后先处理已请求的 reset，否则取消暂停前的拖拽，再接收新输入。

<a id="16-嵌入宿主与官方-android-产物"></a>

## 16. 嵌入宿主与 Android

构建选项、生命周期和例子见[嵌入指南](embedding.md)。核心库的依赖通过 CMake target 传给宿主，桌面 OpenGL 与 GLES 使用各自的头和 shader 适配。

Android 保留 `libartemis.so`、NativeActivity 入口、JNI 方法以及 C/C++ 音频钩子。下游加载器可把文件命名为 `libartemis-clean.so`，引擎目标仍保持原名。

窗口替换复用 EGL context，暂时绑定 parking pbuffer，保留会话。真正的 context loss 会暂停渲染；显式 reset 则重新启动会话。接口签名、导出和设备操作分别检查。
