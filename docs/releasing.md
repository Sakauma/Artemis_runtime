# 打包与发布检查

没有发布版本也可以[从源码游玩](macos.md)。本页供维护者在**确实要发版时**使用；交付对象是运行时，不是带游戏的整合包。

## 1. 选择要交付的提交

- 在干净的检出中操作，把游戏数据、私有配置、存档、日志和截图留在仓库之外。
- 记录提交、项目版本（顶层 CMake 的 `project(... VERSION ...)`）、macOS/芯片、编译器和 FFmpeg 库版本。更新 [CHANGELOG](../CHANGELOG.md)，不要把未经实测的配置写成可玩。
- 运行[合成回归](../CONTRIBUTING.md)。用 [Mac 指南](macos.md) 的播放器构建做一次[轻量游玩复验](henpri-status.md)，记录至哪一步，不把合成 CI 当作游戏实机验收。

## 2. 从已提交文件制作源码包

用 Git 的提交树，不从个人工作目录递归打包。这样未跟踪或忽略的本地文件不会自动混入。先检查受版本控制的路径，再检查生成的档案：

```sh
git status --short
git ls-tree -r --name-only HEAD
git archive --format=zip --prefix=Artemis_runtime/ -o ../Artemis_runtime-source.zip HEAD
unzip -Z1 ../Artemis_runtime-source.zip
shasum -a 256 ../Artemis_runtime-source.zip
```

确认含 README、Mac 指南、构建脚本、LICENSE、第三方声明及合成测试夹具；确认没有 HENPRI 的资源包、补丁、影片、实际存档或官方程序。将源码包解到新目录，重新跑一次构建。源码压缩包不包含 Git 历史，在发布说明里附提交 SHA 和归档 SHA-256。

## 3. 如要发布编译产物

常规 CPack 的库/工具包面向开发者，不等于独立双击运行的 Mac 应用。若发布 `artemis-mac`，单独确认架构（`file`）、动态依赖（`otool -L`）、接收机器上的 FFmpeg 和隔离存档流程；不要把依赖开发者机器路径的二进制宣称为开箱即用。技术说明与[第三方声明](../THIRD_PARTY_NOTICES.md)应随包保留。**游戏本体及素材一律不随包交付。**
