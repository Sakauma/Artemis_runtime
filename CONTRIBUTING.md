# 参与维护

本维护线只有一个游玩目标：[HENPRI 在 macOS 上可玩](docs/henpri-status.md)。新开一个议题时，先写清楚“在哪个界面、做了什么、玩家看到了什么”。没有游戏数据也可以改文档、构建脚本或跑合成测试。

## 报告游戏问题

先按 [Mac 指南](docs/macos.md) 使用隔离的存档目录，再按[反馈模板](docs/henpri-status.md)记录提交、系统、芯片、游戏及补丁版本、是否可重现。分享去除个人路径和游戏内容后的日志片段；**不要提交游戏程序、资源包、补丁、真实存档、截图或录屏**。用于排障的对比图留在自己的机器上。维护者不接受商业支持请求。

## 运行不需要游戏文件的测试

在仓库根目录运行。依赖为 CMake ≥ 3.16、C++17 工具链和 zlib 开发文件；图形、音频和视频相关测试按构建选项与依赖注册。

```sh
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON -DARTC_BUILD_MAC_HOST=OFF
cmake --build build-test --parallel 4
(cd build-test && ctest --output-on-failure)
```

报告本次实际的「通过数 / 注册数」和后端，不把某次机器上的计数写成固定预期。通过这组测试说明合成夹具覆盖的逻辑通过；真实声音、影片、输入与存读档续玩仍用 [Mac 玩家构建](docs/macos.md) 验证。

## 改动约定

- 文档或构建入口：从一个新的构建目录照抄命令，说明在哪个平台验证，哪些步骤尚未在真机执行。
- 引擎行为：先读[代码地图](docs/engine-reference.md)和[引擎维护手册](docs/engine-maintenance.md)。改到哪条行为，就添加相应的合成回归；若影响本作，再记录实机前后差异，不以截图哈希代替实际操作。
- 渲染与脚本方向保持不变：`src/render/` 不依赖 `src/script/`，脚本公共头不引入渲染实现。共享核心的改动保留既有宿主接口，不引入新的游玩平台承诺。
- 测试资源自行合成（见 [tests/data](tests/data/README.md)）。以文件格式、接口与可观察行为定义兼容性；不复制无许可的第三方实现。新增第三方组件需登记[来源、用途与许可证](THIRD_PARTY_NOTICES.md)。
- 对玩家可见的变化更新 [CHANGELOG](CHANGELOG.md) 及相应指南。代码按仓库现有 [GPL v3](LICENSE) 贡献；第三方许可证与游戏权利独立。
