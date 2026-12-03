# 源码导览

入口是 [src/host/mac_main.mm](../src/host/mac_main.mm)。它创建 Cocoa 窗口和 OpenGL 上下文，收集鼠标、键盘事件，再调用引擎完成一帧。

## 从启动到画面

```text
mac_main
  └─ EngineContext
      ├─ PackManager：打开资源包和补丁
      ├─ Ini：读取 system.ini
      ├─ Audio / AudioChannels：播放与逻辑声道
      ├─ LuaEngine：执行游戏框架和标签
      ├─ AsbRunner：执行剧情脚本
      └─ Compositor：图层、文字和画面合成
```

[EngineContext](../src/core/engine_context.cpp) 分三步启动：`Open` 读取游戏配置，`Start` 初始化图形和 Lua，`BootFramework` 运行 `system/first.iet`。

游戏脚本通过 [LuaEngine](../src/script/lua_engine.cpp) 调用标签，标签入口在 [lua_tag_dispatch.cpp](../src/script/lua_tag_dispatch.cpp)，具体实现按功能放在 `lua_tags_*.cpp` 中。[AsbRunner](../src/script/asb_parser.cpp) 保存剧情位置、调用栈与等待状态，驱动剧情继续执行。

渲染集中在 [compositor.cpp](../src/render/compositor.cpp)。字体图集由 [glyph_atlas.cpp](../src/render/glyph_atlas.cpp) 管理，人物演出在 `emote_*.cpp`，影片由 [VideoDecoder](../src/render/video_decoder.cpp) 解码。Mac 声音输出在 [audio_apple.mm](../src/platform/apple/audio_apple.mm)，声道与淡入淡出在 [audio_channels.cpp](../src/audio/audio_channels.cpp)。

存档入口是 `LuaEngine::SaveSnapshot / LoadSnapshot`。[native_save.cpp](../src/save/native_save.cpp) 处理文件格式，[save_storage.cpp](../src/util/save_storage.cpp) 负责写盘。读档还会恢复脚本位置并调用游戏的 `onLoad`，具体过程见[存档笔记](vm-save-semantics.md)。

## 构建目标

- `artemis-mac`：Mac 播放器，直接编译带 OpenGL 的核心。
- `artemis_core`：静态库，供 CLI、测试和其他宿主使用。
- `artc`：资源检查和脚本调试工具。
- `artemis`：Android JNI 库，产物为 `libartemis.so`。

库的接入方式见[嵌入指南](embedding.md)，测试命令见[贡献指南](../CONTRIBUTING.md)。

## 本地调试

`ARTC_LAYER_TRACE=1` 打印图层操作，`ARTC_FRAME_TRACE=1` 记录慢帧和解码耗时。排查可重复的画面问题时，可以用 `ARTC_FIXED_CLOCK=1` 固定游戏时钟。

[ab_check.sh](../tools/ab_check.sh) 对比留存的 8 个场景帧；[save_roundtrip.sh](../tools/save_roundtrip.sh) 和 [save_audit.py](../tools/save_audit.py) 检查跨进程存读档；[鼠标](../tools/ui_click_sweep.py)与[键盘](../tools/ui_key_sweep.py)巡检工具可批量触发界面操作。这些工具使用指定存档和场景，运行前准备一份游戏与存档副本。
