# 贡献

遇到 Bug、发现说明写错了，或者想改进某个功能，都可以开 Issue 或提交 PR。

## 报错

请说明怎么触发问题，预期发生什么，实际发生了什么。同时附上：

- Mac 型号、macOS 版本；
- 代码提交和游戏补丁版本；
- 启动命令，或编译失败附近的日志。

日志中的个人路径可以删掉。游戏文件和存档留在本地。[常见问题](docs/macos.md)里有一些现成的排查方法。

## 修改代码

一次 PR 解决一个问题，说明原因和测试结果。修 Bug 时尽量补一条能覆盖它的测试；涉及画面、声音、输入或存读档，再到游戏里试一遍。

准备 CMake 3.16 以上、C++17 编译器和 zlib 开发文件，在仓库根目录执行：

```sh
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON -DARTC_BUILD_MAC_HOST=OFF
cmake --build build-test --parallel 4
(cd build-test && ctest --output-on-failure)
```

这组测试使用[自制夹具](tests/data/README.md)，不需要游戏数据。Mac 播放器的构建见[使用说明](docs/macos.md)，代码入口见[源码导览](docs/engine-reference.md)。

改了命令或配置时，把相应文档一起更新。引入第三方代码时，在 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) 记下来源和许可证。
