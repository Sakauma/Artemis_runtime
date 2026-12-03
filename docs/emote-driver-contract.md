# E-mote 播放

人物模型由 [EmotePlayer](../src/render/emote_player.h) 驱动。Lua 脚本按帧指定时间，播放器内部按毫秒计时：60 帧对应 1 秒。改淡入淡出或表情更新时，先确认传给播放器的数值已经换算过。

`PlayTimeline` 的两个标志位含义不同：bit 0 控制是否保留其他正在播放的时间轴，bit 1 使用独立的差分控制。两者都不是“加入队列”。淡出到零时，时间轴会停止。

接口和格式的详细记录：[驱动行为（含 E3）](notes/emote-driver-contract.md) · [槽位表](notes/emote-driver-slots.csv) · [模型格式](notes/emote-format-evidence.md) · [功能测试](notes/emote-capability-evidence.md)。
