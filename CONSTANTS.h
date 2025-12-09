#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <QString>

//地图路径
const std::string MAP_LIBRARY_PATH=PROJECT_ROOT"\\source\\map\\Library_Demo.tmx";
const std::string MAP_ClASSROOM_PATH=PROJECT_ROOT"\\source\\map\\Classroom_Demo.tmx";
const std::string MAP_WORLD_OVERVIEW_PATH=PROJECT_ROOT"\\source\\map\\main.tmx"; //  指向全局地图 TMX
const std::string MAP_PLAYGROUND_PATH=PROJECT_ROOT"\\source\\map\\Playground_Demo.tmx";
const std::string MAP_DORMITORY_PATH=PROJECT_ROOT"\\source\\map\\Dormitory.tmx";
const std::string MAP_CLASSROOM_OPT_PATH=PROJECT_ROOT"\\source\\map\\Classroom_Opt.tmx";
//人物路径
const QString PLAYER_KIANA_IDLE_PATH=PROJECT_ROOT"\\source\\map\\Kiana_stand.png";
const int PLAYER_KIANA_IDLE_FRAME_COUNT=2;
const QString PLAYER_KIANA_WALK_PATH=PROJECT_ROOT"\\source\\map\\Kiana_walk.png";
const int PLAYER_KIANA_WALK_FRAME_COUNT=4;

const QString PLAYER1_KIANA_IDLE_PATH=PROJECT_ROOT"\\source\\map\\Khaslana_Idle.png";
const int PLAYER1_KIANA_IDLE_FRAME_COUNT=2;
const QString PLAYER1_KIANA_WALK_PATH=PROJECT_ROOT"\\source\\map\\Khaslana_Walk.png";
const int PLAYER1_KIANA_WALK_FRAME_COUNT=4;
//人物参数
const int PLAYER_FRAME_WIDTH=32;
const int PLAYER_FRAME_HEIGHT=32;

//界面参数
const int MAINWINDOW_SIZE_X=800;
const int MAINWINDOW_SIZE_Y=600;

//动画
const int TIME_SPAN=16;

//游戏逻辑参数
const float EVENT_TRIGGER_RADIUS = 8.0f;        // 事件触发半径（像素）
const float EVENT_TRIGGER_MIN_MOVE_FACTOR = 0.25f;  // 事件触发后最小移动距离系数（相对于触发半径的平方）
const float NPC_SPEECH_BUBBLE_RADIUS = 32.0f;   // NPC 对话气泡显示半径（像素）
const int NPC_MAX_DIALOGUE_COUNT = 3;           // NPC 最大对话数量（Dialogue1, Dialogue2, Dialogue3）

//反应力游戏参数
const float REACTION_GAME_DIRECTION_TIMEOUT = 0.3f;  // 方向箭头显示时间（秒），超过此时间未按对不得分

//玩家参数
const float PLAYER_DEFAULT_SPAWN_X = 32.0f;     // 玩家默认出生点 X 坐标
const float PLAYER_DEFAULT_SPAWN_Y = 32.0f;     // 玩家默认出生点 Y 坐标
const float PLAYER_ANIMATION_SPEED = 8.0f;      // 玩家动画播放速度
const float PLAYER_MOVE_SPEED = 150.0f;         // 玩家移动速度（像素/秒）

//NPC 对话气泡渲染参数
const int NPC_SPEECH_BUBBLE_FONT_SIZE = 9;      // 对话气泡字体大小
const int NPC_SPEECH_BUBBLE_PADDING = 8;        // 对话气泡内边距（像素）
const int NPC_SPEECH_BUBBLE_MARGIN = 4;        // 对话气泡外边距（像素）
const int NPC_SPEECH_BUBBLE_OFFSET_Y = 10;      // 对话气泡相对 NPC 头顶的向上偏移（像素）
const int NPC_SPEECH_BUBBLE_BORDER_RADIUS = 6;  // 对话气泡圆角半径（像素）
const int NPC_SPEECH_BUBBLE_BORDER_WIDTH = 2;   // 对话气泡边框宽度（像素）
const int NPC_SPEECH_BUBBLE_BORDER_ALPHA = 200; // 对话气泡边框透明度（0-255）
const int NPC_SPEECH_BUBBLE_BG_ALPHA = 220;     // 对话气泡背景透明度（0-255）
const QString NPC_SPEECH_BUBBLE_FONT_FAMILY = "Microsoft YaHei";  // 对话气泡字体（支持中文）

//游戏名称和UI文本
const QString GAME_NAME = "止咳模拟器";                    // 游戏名称
const QString GAME_WINDOW_TITLE = "nju_campus_rpg_game";       // 游戏窗口标题
const QString UI_SELECT_CHARACTER_TITLE = "选择角色";          // 角色选择界面标题
const QString UI_SELECT_CHARACTER_HINT = "请选择一个角色";    // 角色选择提示文本

//主菜单背景图片
const QString MAIN_MENU_BACKGROUND_PATH = PROJECT_ROOT"\\source\\map\\outlook.png";  // 主菜单背景图片路径
const QString MAIN_MENU_TITLE_IMAGE_PATH = PROJECT_ROOT"\\source\\map\\title.png";  // 主菜单标题图片路径（如果为空则显示文本）

//背景音乐路径（BGM）
const QString BGM_PLAYGROUND_PATH = PROJECT_ROOT"\\source\\audio\\main.mp3";  // 操场BGM
const QString BGM_DORMITORY_PATH = PROJECT_ROOT"\\source\\audio\\main.mp3";    // 宿舍BGM
const QString BGM_LIBRARY_PATH = PROJECT_ROOT"\\source\\audio\\main.mp3";        // 图书馆BGM
const QString BGM_CLASSROOM_PATH = PROJECT_ROOT"\\source\\audio\\main.mp3";    // 教室BGM
const QString BGM_MAIN_MENU_PATH = PROJECT_ROOT"\\source\\audio\\main.mp3";    // 主菜单BGM

//音效路径
const QString SFX_CLICK_PATH = PROJECT_ROOT"\\source\\audio\\click.wav";              // 点击音效

//角色信息
const QString PLAYER_KIANA_NAME = "止咳糖浆A";                    // 角色1名称
const QString PLAYER_KIANA_DESCRIPTION = "活泼开朗的少女，以某三字游戏中的角色 琪亚娜：叱咤月海鱼鱼猫 为原型。";  // 角色1介绍
const QString PLAYER_KHASLANA_NAME = "止咳糖浆B";               // 角色2名称
const QString PLAYER_KHASLANA_DESCRIPTION = "稳重的少年，以某六字游戏中的角色 卡厄斯兰那：终将升起的烈阳 为原型。";    // 角色2介绍

// LLM API 配置 (Kimi/Moonshot AI)
const QString LLM_API_URL = "https://api.moonshot.cn/v1/chat/completions";  // Kimi API 完整端点
const QString LLM_API_KEY = "sk-kSBgvddHO1NB18y7ZV0qyqxthKGOFf2vzMnlQT0Z0hiDBcER";  // 请在此处填入你的API密钥，或通过环境变量设置
const QString LLM_MODEL = "moonshot-v1-8k";  // Kimi模型：moonshot-v1-8k, moonshot-v1-32k, moonshot-v1-128k, 或 k2
const int LLM_TIMEOUT_MS = 30000;  // API请求超时时间（毫秒）

#endif // CONSTANTS_H
