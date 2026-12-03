# 文档索引

本仓库交付的是 **HENPRI 在 Mac 上的运行时**。只想玩游戏，读前两份就够了；后面是维护现有实现的资料，不是玩家安装步骤。

## 玩家与复验者

- [在 Mac 上从零构建和运行](macos.md)：编译工具、游戏数据位置、隔离存档和排障。
- [HENPRI 可玩状态](henpri-status.md)：作者实测设备、验证过什么、怎样回报另一次游玩。**当前状态以此页为准。**

## 修改或理解运行时

- [从启动到读档：代码与工具地图](engine-reference.md) · [引擎维护手册](engine-maintenance.md) · [合成回归与贡献约定](../CONTRIBUTING.md)。
- [变更记录](../CHANGELOG.md)、[打包检查](releasing.md)、[第三方组件](../THIRD_PARTY_NOTICES.md)。
- [嵌入接口与 Android 宿主合同](embedding.md)、[最小嵌入示例](../examples/embed/)：保留的开发接口，不是 HENPRI 的其他平台支持声明。

## 历史与专题资料

下列页面保留调试当时的假设、失败和修正。引用旧结果时请带上日期，不将它们当作当前待办。

| 主题 | 从这里读 |
|---|---|
| 存读档与菜单 | [VM 状态与 12 月 3 日收口](vm-save-semantics.md) · [历史验收清单与巡检](remaining-work.md) · [菜单等待调查](menu-wait-review-20261011.md) |
| E-mote | [已证实的能力与边界](emote-capability-evidence.md) · [格式证据](emote-format-evidence.md) · [驱动接口](emote-driver-contract.md) · [历史计划](emote-plan.md) / [细目](emote-detail-plan.md) |
| 代码演化 | 优化笔记 [第一](optimization-tier1.md)、[第二](optimization-tier2.md)、[第三](optimization-tier3.md) 梯队 · [Android 历史修复](android-fixes-review-series.md) · [早期设计笔记](superpowers/) |

带游戏画面的对照图、真实存档和本地测试数据不随仓库发布。回报问题时请贴脱敏的步骤、日志片段或哈希，而不是上传资料本身。
