# 安全策略 / Security policy

本引擎会解析**外部输入**：游戏包（pf8）、存档（BOWS/BOWX/BOWG、ARCV）、脚本容器
（asb/psb/iet）以及字体与图像文件。因此下面这些情况都属于安全问题的处理范围：

- 畸形/截断的输入导致崩溃、越界读写或无限循环
- 解析器里的整数溢出、长度校验缺失
- 由这些输入触发的内存破坏（可在 ASan/UBSan 下复现）

## 报告方式

请**不要**先开公开 issue。用 GitHub 的 Security 页面提交私密报告
（Security → Report a vulnerability），或在维护者公开的联系方式下私自发送。
请附上：

1. 触发输入（可以只给能复现的最小构造，不需要真实游戏文件）
2. 使用的平台与提交号
3. 是否在 `-fsanitize=address,undefined` 下复现

## 处理承诺

- 首次响应：7 天内
- 修复后会在 `CHANGELOG.md` 记录（不含利用细节），并在发布说明里致谢（除非你要求匿名）

## 已加固的部分

- 原生存档解析器在读取签名字节前先校验长度；`runtime_regressions` 用 600 次
  确定性位翻转覆盖畸形输入（CI 中同时跑 ASan/UBSan）
- 包读取拒绝绝对路径与 `..`
- 脚本执行层移除了 `io`/`os` 的部分入口，并对 `os.execute` 只保留无参探测
