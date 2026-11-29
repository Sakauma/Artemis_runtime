# 文档索引 / Documentation index

面向使用者的入口都在这里。仓库根目录的 `README.md` 是总览，本目录放分主题细节。

## 使用者

| 文档 | 内容 |
|---|---|
| [`../README.md`](../README.md) | 项目总览、平台支持矩阵、构建、CLI、作为库嵌入、诊断开关、发布 |
| [`embedding.md`](embedding.md) | 宿主契约：Android JNI 导出、NativeActivity 入口、生命周期、GL/音频要求 |
| [`../examples/embed/`](../examples/embed/) | 最小可编译宿主示例 |
| [`../CHANGELOG.md`](../CHANGELOG.md) | 版本历史 |
| [`remaining-work.md`](remaining-work.md) | HENPRI 移植线的未完成/未验证清单（含哪些必须原版环境） |

## 贡献者

| 文档 | 内容 |
|---|---|
| [`../AGENT.md`](../AGENT.md) | 引擎行为/分层/验证规范（**改动前必读**，中文） |
| [`../AGENTS.md`](../AGENTS.md) | 贡献须知摘要 |
| [`../CONTRIBUTING.md`](../CONTRIBUTING.md) | 红线、构建测试、提交前自查、确定性 A/B 方法 |
| [`releasing.md`](releasing.md) | 发版清单：版本来源、发布前门禁、打包、源码包自包含校验、卫生检查 |

## 引擎内部设计

| 文档 | 内容 |
|---|---|
| [`optimization-tier1.md`](optimization-tier1.md) / [`optimization-tier2.md`](optimization-tier2.md) / [`optimization-tier3.md`](optimization-tier3.md) | 三梯队优化的设计与落地记录 |
| [`menu-wait-review-20261011.md`](menu-wait-review-20261011.md) | 菜单/等待流程的复核记录 |
| [`android-fixes-review-series.md`](android-fixes-review-series.md) | Android 修复系列的评审记录 |
| [`emote-plan.md`](emote-plan.md) / [`emote-detail-plan.md`](emote-detail-plan.md) / [`emote-driver-contract.md`](emote-driver-contract.md) | E-mote 子系统的计划与驱动契约 |
| [`emote-format-evidence.md`](emote-format-evidence.md) / [`emote-capability-evidence.md`](emote-capability-evidence.md) | E-mote 格式与能力证据 |
| [`superpowers/`](superpowers/) | 专题笔记 |

## 与具体移植相关（不属于库本体）

引擎在某个具体作品上的行为对齐记录（含原版二进制的定向逆向）保存在移植工作目录，
不随库发布：

- `ENGINE-REVERSE.md`：从原版可执行文件提取的标签表、字体属性词表、缓动名与覆盖矩阵
- `HANDOFF-*.md` / `VERIFICATION.md`：移植进度与实测证据
