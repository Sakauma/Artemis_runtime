# 贡献指南 / Contributing

先读 [`AGENT.md`](AGENT.md)：它是引擎的行为、分层与验证规范（中文），本文件只补充
发布与协作相关的部分。

## 仓库红线

1. **独立兼容实现**：按文件格式、接口、标签语义与输入输出行为定义兼容范围；不复制
   或改写未经许可的第三方实现。
2. **不含游戏资产**：仓库中不放任何游戏图像/音频/包文件。测试夹具必须是合成的
   （见 `tests/data/README.md`）。
3. **新增第三方代码必须登记**：放进 `third_party/` 或 `src/` 的同时，在
   `THIRD_PARTY_NOTICES.md` 补条目（来源、许可、用途）。
4. **行为保持**：改渲染/脚本语义时，必须给出"改前 vs 改后"的等价性或差异证据。

## 构建与测试

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_TESTS=ON -DARTC_BUILD_CLI=ON
cmake --build build -j8
ctest --test-dir build --output-on-failure        # 期望 35/35
```

只想要库（不含宿主/命令行）：

```bash
cmake -B build-lib -DCMAKE_BUILD_TYPE=Release -DARTC_BUILD_MAC_HOST=OFF
cmake --build build-lib
```

`ARTC_AUDIO_BACKEND=AUTO|OPENSL|OHAUDIO|APPLE|NULL` 选择音频后端；没有内建后端的
平台用 `EngineContext::SetAudioFactory` 注入自己的实现（见 README 的"平台支持"）。

## 提交前自查

- [ ] `ctest` 全绿；新增行为有对应回归（放 `tests/*_regressions.cpp` 并注册到
      `tests/CMakeLists.txt`）。
- [ ] 没有引入绝对路径（`grep -rn '/Users/\|/home/\|C:\\\\' src/` 应为空）。
- [ ] 改动涉及用户可见行为时，更新 `CHANGELOG.md`。
- [ ] 改动涉及宿主接口时，更新 `README.md` / `docs/embedding.md`。
- [ ] 依赖方向未被破坏：

```bash
grep -rn '#include "script/' src/render/     # 应为空
grep -rn '#include "render/' src/script/*.h  # 应为空
```

## 渲染/脚本行为改动的验证方式

引擎内置了确定性时钟，便于做可复现的 A/B：

```bash
ARTC_FIXED_CLOCK=1 ./build/artemis-mac <data-dir> --frames 3000 \
  --load-slot save0001.dat@2000 --snapshot /tmp/a.png@2900
# 另一侧：ARTC_PARALLEL_DECODE=0 或 ARTC_DECODE_THREADS=N，再逐像素比对
```

`--dump-layers` 打印图层几何/纹理表，配合 `ARTC_LAYER_TRACE=1` 可以定位
"几何与纹理不一致"这类问题。

## 许可

源码为 GPL v3（见 `LICENSE`）。提交即表示同意以同一许可发布。
