# 维护者导览：从资源包到一帧画面

本文解释 HENPRI 的 Mac 宿主如何工作。玩家请用 [Mac 运行指南](macos.md)；第一次修改代码请看 [贡献与回归](../CONTRIBUTING.md)。

## 沿一次启动阅读源码

| 顺序 | 代码 | 可以在这里回答的问题 |
|---|---|---|
| 1. 宿主 | [mac_main.mm](../src/host/mac_main.mm) | 谁创建 Cocoa 窗口、GL 上下文，把鼠标/键盘交给游戏，又在哪里进入帧循环？ |
| 2. 装配 | [EngineContext](../src/core/engine_context.cpp)、[包管理器](../src/pack/pack_manager.cpp) | 谁选择基础包、挂接补丁、读取配置，连接音频、脚本和画面？ |
| 3. 剧情 | [Lua 桥](../src/script/lua_engine.cpp)、[ASB runner](../src/script/asb_parser.cpp) | 游戏自己的框架如何启动？脚本什么时候等待输入、跳转、返回？ |
| 4. 输出 | [图层合成器](../src/render/compositor.cpp)、[Apple 音频后端](../src/platform/apple/audio_apple.mm)、[视频解码器](../src/render/video_decoder.cpp) | 为什么有的现象只在真实 GL、声卡或启用 FFmpeg 的构建中出现？ |
| 5. 续玩 | [存档编解码](../src/save/native_save.cpp)、[持久化](../src/util/save_storage.cpp)、[VM 恢复说明](vm-save-semantics.md) | 为什么文件写成功还不够，要退出进程、重新读档并继续下一句？ |

`artemis-mac` 直接编译带图形能力的核心；`artemis_core` 是可嵌入的库，`artc` 是诊断程序。常规无窗口回归不播放整部游戏。Android 的 JNI/NativeActivity 和外部宿主有独立的[接口文档](embedding.md)，它们不属于本项目的游玩验收对象。

## 选对验证方法

| 要回答的问题 | 做法 | 如何解释结果 |
|---|---|---|
| 改动是否破坏了已覆盖的解释器或存档行为？ | 运行[合成测试](../CONTRIBUTING.md)，夹具见 [tests/data](../tests/data/README.md) | 无需游戏数据；通过不等于 HENPRI 实机运行 |
| 某个已知场景的画面有没有变化？ | [ab_check.sh](../tools/ab_check.sh) 使用固定时钟、输入和 8 个冻结画面 | 比的是本移植自己的基线，不是与 Windows 原版对拍 |
| 读档还能否继续玩？ | 先人工走「存 → 退出 → 读 → 下一句」；如有匹配的本地样本，再用 [save_roundtrip.sh](../tools/save_roundtrip.sh) 和 [save_audit.py](../tools/save_audit.py) | 往返脚本检查功能并打印哈希；不要把退出码当作所有帧哈希相同 |
| 某个菜单点击没有反应？ | 看 [点击巡检](../tools/ui_click_sweep.py) / [按键巡检](../tools/ui_key_sweep.py)，结合实际操作前后的游戏状态 | 回调触发、界面锁定、视觉变化是不同的结果 |

含游戏的审计工具供维护者在本地使用，不是新玩家的安装步骤。有些依赖指定场景、特定存档或预置路径。**只对一份独立的游戏与存档测试副本运行，并显式传入本次构建的宿主路径**；完整素材和截图留在本地。

## 查历史资料

[文档索引](README.md) 按主题列出了设计记录。旧版首页中的完整 CLI、Android 和能力清单可以在 [19efc2b 的 README](https://github.com/Sakauma/Artemis_runtime/blob/19efc2b558d463bfc8500a3570a9193196199afe/README.md) 查阅，那里记录的是历史状态，不是当前承诺。
