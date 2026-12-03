# 测试记录

测试设备为 M4 MacBook，16 GB 内存，系统版本 `27.2.1`。HENPRI 基本达到原生移植的水平，其他游戏没有测试过。自用时观察到的功耗在 mW 级。

## 2026-12-03

提交：`19efc2b`。

- 标题、剧情和菜单的 8 个固定时钟采样帧，与留存画面的哈希全部一致。
- 8 个存档各比较 3 帧，读回后的最低 SSIM 均为 `1.000000`。
- 从槽 03 读档，存入槽 09，退出后重新读回：指定帧的 SHA-256 相同。
- 默认、HEADLESS/NULL、ASan 三组回归各通过 36 项；CGL 回归通过。

[存档测试的详细记录](notes/vm-save-semantics.md#4-验证2026-12-03) · [画面采样脚本](../tools/ab_check.sh) · [CI](https://github.com/Sakauma/Artemis_runtime/actions)

## 存档

新档使用 BOWS，内嵌 ARCV v2 检查点；旧 ARCV 存档也能读取。以上往返测试使用的是本移植，Windows 原版读取新档尚未测试。

[Mac 使用说明](macos.md)里有单独保存进度和导入原版存档的方法。
