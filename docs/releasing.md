# 发布流程 / Release process

本文件是发版时的清单。目标是**任何人按步骤都能产出一致的发布物**。

## 1. 版本与记录

- 版本号唯一来源：`CMakeLists.txt` 的 `project(artemis_runtime VERSION x.y.z ...)`
  （`ARTC_VERSION`、`artemis --version`、CPack 包名、`find_package` 的版本匹配都取自它）。
- 在 `CHANGELOG.md` 顶部新增该版本小节（Keep a Changelog 风格）。
- 有意的行为变更（渲染/脚本语义）要写清"改前 vs 改后"。

## 2. 发布前门禁（全部必须通过）

```bash
# a) 干净构建 + 回归
cmake -S . -B build-rel -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON -DARTC_BUILD_CLI=ON
cmake --build build-rel -j8
ctest --test-dir build-rel --output-on-failure        # 期望 35/35

# b) sanitizer（ASan + UBSan）
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DARTC_BUILD_TESTS=ON -DARTC_BUILD_MAC_HOST=OFF \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-san -j8
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 ctest --test-dir build-san --output-on-failure

# c) 安装 + 下游消费
cmake --install build-rel --prefix /tmp/stage
cmake -S examples/embed -B /tmp/ex -DCMAKE_PREFIX_PATH=/tmp/stage && cmake --build /tmp/ex

# d) 打包（二进制 + 源码）
cd build-rel && cpack && cpack --config CPackSourceConfig.cmake
```

```bash
# e) 源码包必须自包含：解到空目录后能独立构建并跑测试
tar xzf artemis-runtime-<ver>.tar.gz -C /tmp/srcpkg && cd /tmp/srcpkg/artemis-runtime-<ver>
cmake -S . -B build && cmake --build build -j8 && ctest --test-dir build
```

```bash
# f) 卫生检查
grep -rn '/Users/\|/home/\|C:\\' src/            # 应为空
git ls-files | grep -iE '\.(pfs|ogg|jpg|png|mp4)$' # 只允许 tests/data 的合成夹具
grep -rn '#include "script/' src/render/          # 应为空
grep -rn '#include "render/' src/script/*.h       # 应为空
```

### 在 Linux 上一键复验

macOS 环境跑不了 Linux 内核，仓库提供 `tools/linux-verify.sh`：上面 a)–d) 的门禁外加
HEADLESS/NULL 配置、安装与示例构建、打包，一条命令跑完。

```bash
tools/linux-verify.sh            # 或 tools/linux-verify.sh <build-root>
```

依赖：cmake ≥ 3.16、C++17 编译器、zlib 开发包（Debian/Ubuntu 为 `zlib1g-dev`）。

## 3. 发布

```bash
git tag -a v<ver> -m "artemis-runtime <ver>"
git push origin v<ver>
```

把 `cpack` 产出的两个 `.tar.gz` 附到 GitHub Release，说明直接取
`CHANGELOG.md` 对应小节。**不要**把 `screenshots/` 或任何游戏资源放进发布物
（仓库本身已不含这些；打包规则也会排除）。

## 4. 发布后

- 在 `README.md` 的“平台支持”表里更新状态（例如 Linux 实机验证结果、Windows 首次构建结果）。
- 若本次改变了宿主接口，确认 `docs/embedding.md` 与 `examples/embed` 同步。
