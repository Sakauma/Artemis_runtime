# 打包

## 源码包

先提交要发布的改动并更新 [CHANGELOG](../CHANGELOG.md)。用 `git archive` 从该提交打包，避免把工作目录里的游戏文件或个人存档一起带进去。

```sh
git status --short
git archive --format=zip --prefix=Artemis_runtime/ -o ../Artemis_runtime-source.zip HEAD
unzip -Z1 ../Artemis_runtime-source.zip
shasum -a 256 ../Artemis_runtime-source.zip
git rev-parse HEAD
```

检查文件清单中有源码、构建脚本、[许可证](../LICENSE)和[第三方声明](../THIRD_PARTY_NOTICES.md)。解压到新目录，按 [Mac 指南](macos.md)重新构建，跑[回归测试](../CONTRIBUTING.md)，再用自己的游戏数据试一次存档、退出、读档。发布说明里附上提交号和压缩包的 SHA-256。

## Mac 可执行文件

`artemis-mac` 是终端程序。分发前检查架构和链接的动态库：

```sh
file build-henpri/artemis-mac
otool -L build-henpri/artemis-mac
```

在另一台 Mac 上确认 FFmpeg 等依赖能找到，再试一次[实际游玩](henpri-status.md)。随包注明 macOS、芯片和 FFmpeg 版本。
