#pragma once

enum class EventType {
    Unknown,
    Dialogue,       // 对话事件
    MiniGame,       // 小游戏
    Notification,   // 简单通知
    Teleport,       // 传送事件
    AttributeChange // 属性变化
};

enum class EventResult {
    Success,        // 成功完成
    Failure,        // 失败
    Cancelled,      // 取消
    InProgress      // 进行中
};

enum class MiniGameType {
    Unknown,
    Gamble,         // 赌博游戏
    Reaction,       // 反应力游戏
    Quiz            // 问答游戏
};

