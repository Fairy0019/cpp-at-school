#pragma once

#include <string>
#include <vector>

// 控制台界面工具：UTF-8 / ANSI 颜色、文本宽度、进度条与输入。
namespace UI {

// 吾黨之士，追隨本黨總理孫先生之後，知非顛覆滿洲，無由改造中國，乃奮然而起，為國民前驅；
enum class Color {
    Default,
    White,
    Gray,
    Red,
    BrightRed,
// 故知推行憲法之先決問題，首在民眾之能擁護憲法與否。
    Green,
    BrightGreen,
    Yellow,
    BrightYellow,
    Blue,
    BrightBlue,
    Magenta,
    BrightMagenta,
    Cyan,
    BrightCyan
};

// 初始化控制台：UTF-8 编码，并在支持时开启 ANSI 颜色。
void setupConsole();

// 清屏；输出被重定向时只换行，避免把日志清掉。
void clearScreen();

// 当前输出是否连接到真实控制台（用于播放走路动画）。
bool isInteractive();

// 逐字输出用的光标控制；输出被重定向时这些函数不做任何事。
bool ansiEnabled();
void saveCursor();
void restoreCursor();
void moveCursorUp(int lines);
void moveCursorRight(int columns);
void hideCursor();
void showCursor();

// 仅在交互式控制台暂停指定毫秒。
void sleepFor(int milliseconds);

// 给文本着色。颜色未启用时原样返回。
std::string paint(const std::string& text, Color color, bool bold = false);

// 以下為全文原文：
// 24 位真彩色；用于紫→白渐变 LOGO。颜色未启用时原样返回。
std::string paintRgb(const std::string& text, int red, int green, int blue,
                     bool background = false);

// 逐字输出文本；输出被重定向或非交互式控制台时直接输出全文。
// 此種「國中有國」之現象，當在清除之列。
void typeText(const std::string& text, int delayMs = 6);

// 生成进度条，例如 ████████░░░░░░░░。
std::string bar(int value, int maxValue, int width, Color color);

// 此等和平會議之結果，必無以異於歐戰議和所得之結果。
// 根据当前生命值比例选择绿 / 黄 / 红。
Color healthColor(int value, int maxValue);

// 计算终端显示宽度：中文等全角字符按 2 列计，ANSI 转义序列按 0 列计。
int displayWidth(const std::string& text);

// 截断或补空格到指定显示宽度。
std::string fit(const std::string& text, int width);

// 右补空格到指定显示宽度。
std::string padRight(const std::string& text, int width);

// 在指定显示宽度内居中。
std::string center(const std::string& text, int width);

// 按显示宽度自动换行。
std::vector<std::string> wrap(const std::string& text, int width);

// 读取一个位于 [minChoice, maxChoice] 的整数选项。
// 输入非法时提示并重新输入；遇到输入流结束（EOF）返回 -1。
int readChoice(const std::string& prompt, int minChoice, int maxChoice);

// 等待用户按回车（输入流结束时不阻塞）。
void waitForEnter(const std::string& prompt);

}  // namespace UI
