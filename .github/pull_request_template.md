## 这个 PR 做了什么

<!-- 一句话说明，再补充必要的背景。 -->

## 影响面

- [ ] 引擎核心（`src/core|script|render|audio|pack|save|util`）
- [ ] 宿主（`src/host` / `src/jni` / `src/platform`）
- [ ] 构建与发布（`CMakeLists.txt` / `cmake/` / CI）
- [ ] 文档

## 自查（与 `CONTRIBUTING.md` 一致）

- [ ] `ctest` 全绿（本机 35/35）
- [ ] 新增/修改行为有对应回归（`tests/*_regressions.cpp` 并注册）
- [ ] `grep -rn '/Users/\|/home/' src/` 为空
- [ ] 依赖方向未被破坏（`src/render` 不 include `script/`；`script/*.h` 不 include `render/`）
- [ ] 涉及用户可见行为 → 更新 `CHANGELOG.md`
- [ ] 涉及宿主接口/嵌入方式 → 更新 `README.md` 或 `docs/embedding.md`
- [ ] 新增第三方代码 → 已在 `THIRD_PARTY_NOTICES.md` 登记

## 验证证据

<!-- 贴关键日志/截图/对比数据；渲染或脚本语义改动请说明"改前 vs 改后"的对照方式。 -->
