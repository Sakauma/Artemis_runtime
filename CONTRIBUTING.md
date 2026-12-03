# 参与维护

## 报错

开 Issue 时写上 Mac 型号、macOS 版本、代码提交和游戏补丁版本，再说明操作步骤、预期结果和实际现象。编译失败请附报错附近的日志。

游戏数据和存档留在本地，分享日志前删掉个人路径。[运行指南](docs/macos.md)里有常见问题的排查方法。

## 跑测试

测试使用[合成资源](tests/data/README.md)，不需要游戏文件。准备 CMake ≥ 3.16、C++17 编译器和 zlib 开发文件，在仓库根目录运行：

```sh
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON -DARTC_BUILD_MAC_HOST=OFF
cmake --build build-test --parallel 4
(cd build-test && ctest --output-on-failure)
```

改到画面、声音或存读档时，再进游戏试一遍对应操作。

## 提交 PR

说明修了什么、怎么测试的。引擎代码从[代码导览](docs/engine-reference.md)和[维护手册](docs/engine-maintenance.md)看起；修 Bug 时尽量补上对应测试。

改了用法就顺手更新文档。新增第三方代码时，在 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) 记下来源和许可证。
