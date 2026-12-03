# 发布

## 准备版本

更新 [CHANGELOG](../CHANGELOG.md)，提交要发布的代码，跑完[回归测试](../CONTRIBUTING.md)。在 Mac 上用这个提交重新构建，试一次存档、退出和读档。

版本号在顶层 `CMakeLists.txt` 的 `project(... VERSION ...)` 中。发布说明写明提交号、Mac 配置和 FFmpeg 版本。

## 打源码包

在仓库根目录运行：

```sh
REV="$(git rev-parse --short HEAD)"
PACKAGE="../Artemis_runtime-$REV.zip"
git archive --format=zip --prefix=Artemis_runtime/ --output="$PACKAGE" HEAD
unzip -l "$PACKAGE"
shasum -a 256 "$PACKAGE"
```

`git archive` 只打包已提交的文件。检查清单里有构建脚本、许可证和第三方声明，再把包解到新目录，按 [Mac 使用说明](macos.md)编译一次。游戏数据和存档不放进发布包。

## 提供编译好的程序

播放器在 `build-henpri/artemis-mac`。先检查架构和动态库：

```sh
file build-henpri/artemis-mac
otool -L build-henpri/artemis-mac
```

它通过终端启动，并依赖 FFmpeg。分发前在另一台 Mac 上试运行，把依赖版本写进发布说明，随包保留 [LICENSE](../LICENSE) 和 [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)。
