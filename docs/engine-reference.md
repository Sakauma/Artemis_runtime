# 引擎源码导览

Mac 播放器是 `artemis-mac`。要跟一次游戏启动，从 [mac_main.mm](../src/host/mac_main.mm) 开始：它创建 Cocoa 窗口和 OpenGL 上下文，把键盘、鼠标和每帧更新交给引擎。

| 模块 | 代码入口 |
|---|---|
| 初始化与资源 | [EngineContext](../src/core/engine_context.cpp) 连接各模块；[包管理器](../src/pack/pack_manager.cpp) 加载基础包和补丁。 |
| 剧情 | [Lua 桥](../src/script/lua_engine.cpp) 连接游戏脚本与引擎；[ASB runner](../src/script/asb_parser.cpp) 处理跳转、调用和返回。 |
| 画面与声音 | [图层合成器](../src/render/compositor.cpp)、[Apple 音频后端](../src/platform/apple/audio_apple.mm)、[FFmpeg 视频解码器](../src/render/video_decoder.cpp)。 |
| 存读档 | [原生格式编解码](../src/save/native_save.cpp)、[文件写入](../src/util/save_storage.cpp)、[脚本执行位置的恢复](vm-save-semantics.md)。 |

`artemis_core` 是供其他宿主使用的静态库，`artc` 是命令行工具。接入方式见[嵌入指南](embedding.md)。

## 调试工具

[合成回归测试](../CONTRIBUTING.md)使用[仓库自带的夹具](../tests/data/README.md)。下面的工具要用到本机的 HENPRI 数据，建议用游戏和存档的副本，并指定要测的播放器路径。

- [ab_check.sh](../tools/ab_check.sh)：固定时钟和输入，把 8 个场景帧和本项目留存的哈希对比。
- [save_roundtrip.sh](../tools/save_roundtrip.sh)：从存档界面写入空槽，在新进程里读回并打印截图哈希。[save_audit.py](../tools/save_audit.py) 用于比较多组存档的画面和图层。
- [鼠标巡检](../tools/ui_click_sweep.py)和[键盘巡检](../tools/ui_key_sweep.py)：按界面检查点击和按键能否触发游戏的回调。

[历史 CLI 用法和功能清单](https://github.com/Sakauma/Artemis_runtime/blob/19efc2b558d463bfc8500a3570a9193196199afe/README.md)
