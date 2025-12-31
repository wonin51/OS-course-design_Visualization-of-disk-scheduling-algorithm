#include <graphics.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <string>
#include <sstream>
#include <iostream>
#include <conio.h>
#include <chrono>
using namespace std;

// 磁盘调度算法可视化模拟程序
// 支持 FCFS、SSTF、SCAN、LOOK 四种算法，带有动画和交互输入界面
// 使用 EasyX 图形库进行界面绘制
// 包含窗口尺寸、磁道范围、颜色、字体等界面相关参数

// 全局常量
const int WIN_WIDTH = 1200;
const int WIN_HEIGHT = 800;
const int TRACK_MIN = 0;//最小磁道数
const int TRACK_MAX = 200;//最大磁道数
const int MARGIN = 80;
bool inputMode = false;  // 输入模式标志
string inputBuffer = ""; // 输入缓冲区
int customTrackMin = TRACK_MIN;  // 自定义最小寻道长度
int customTrackMax = TRACK_MAX;  // 自定义最大寻道长度
vector<int> customRequests;      // 自定义请求数组
int initialHeadPosition = 53;  // 默认初始磁头位置

enum InputField {
    FIELD_REQUESTS,
    FIELD_MIN_TRACK,
    FIELD_MAX_TRACK,
    FIELD_CURRENT_HEAD,
    FIELD_COUNT
};

int currentInputField = FIELD_REQUESTS;  // 当前选中的输入字段

// 字体大小定义
const int TITLE_FONT_SIZE = 36;
const int HEADER_FONT_SIZE = 28;
const int NORMAL_FONT_SIZE = 22;
const int SMALL_FONT_SIZE = 18;

// 颜色定义
const COLORREF BG_COLOR = RGB(245, 245, 245);// 背景，浅灰
const COLORREF PANEL_COLOR = RGB(250, 250, 250);// 面板，浅灰
const COLORREF HEAD_COLOR = RGB(220, 50, 50);// 磁头，红色
const COLORREF PENDING_COLOR = RGB(70, 130, 220);// 等待，蓝色
const COLORREF COMPLETED_COLOR = RGB(60, 180, 75);// 完成，绿色
const COLORREF PATH_COLOR = RGB(100, 150, 255);// 路径，浅蓝
const COLORREF TRACK_COLOR = RGB(80, 80, 80);// 磁道，深灰
const COLORREF TEXT_COLOR = RGB(40, 40, 40);// 文字，深灰
const COLORREF TITLE_COLOR = RGB(40, 60, 100);// 标题，深蓝
const COLORREF HIGHLIGHT_COLOR = RGB(0, 120, 215);// 高亮，亮蓝
const COLORREF SUBTITLE_COLOR = RGB(80, 100, 140);// 副标题，灰蓝

// 全局变量
// 包含当前磁头位置、请求队列、动画状态、算法选择等运行时数据
int currentHead = 53;
vector<int> requests = { 98, 138, 37, 122, 14, 124, 65, 67 };
vector<int> servedRequests;
vector<pair<int, int>> seekPath;
int totalSeek = 0;
int currentAlgorithm = 0;
int currentStep = 0;
bool autoMode = false;
bool algorithmCompleted = false;

// 动画相关变量
int animatingHead = 53;
bool isAnimating = false;
int animationProgress = 0;
const int ANIMATION_DURATION = 60;
pair<int, int> currentAnimationPath;

// 方向变量
int scanDirection = 1;// 1表示向内，-1表示向外
int lookDirection = 1;

const char* algorithmNames[] = { "FCFS", "SSTF", "SCAN", "LOOK" };

// 函数声明
void initFonts();                      // 初始化字体
void drawEnhancedInterface();          // 绘制主界面
void drawEnhancedTrack();              // 绘制磁道轴
void drawEnhancedHead();               // 绘制静态磁头
void drawAnimatedHead();               // 绘制动画磁头
void drawEnhancedRequests();           // 绘制磁道请求点
void drawEnhancedSeekPath();           // 绘制寻道路径
void drawEnhancedInfoPanel();          // 绘制信息面板
void drawAlgorithmComparison();        // 绘制算法比较面板
void drawStatistics();                 // 绘制统计信息（寻道顺序）
void executeNextStep();                // 执行算法的下一步
void resetAlgorithm();                 // 重置算法状态
int calculateNextRequestFCFS();        // 计算FCFS算法的下一个请求
int calculateNextRequestSSTF();        // 计算SSTF算法的下一个请求
int calculateNextRequestSCAN();        // 计算SCAN算法的下一个请求
int calculateNextRequestLOOK();        // 计算LOOK算法的下一个请求
void processInput();                   // 处理主循环中的输入
void updateAnimation();                // 更新动画状态
void drawInputPanel();                 // 绘制参数输入面板
void processInputMode();               // 处理输入模式下的键盘事件
void applyCustomSettings();            // 应用自定义设置
void parseInputRequests();             // 解析输入的请求字符串
void applyCurrentFieldInput();         // 应用当前输入框的内容

// 主程序入口，初始化图形界面并进入主循环，处理绘制、输入和算法执行
int main()
{
    initgraph(WIN_WIDTH, WIN_HEIGHT);
    setbkcolor(BG_COLOR);
    initFonts();
    BeginBatchDraw();// 开始批量绘制，减少闪烁
    while (true) {
        cleardevice();
        if (isAnimating) {
            updateAnimation();
        }
        drawEnhancedInterface();// 绘制主界面
        drawEnhancedTrack();// 绘制磁道轴
        drawEnhancedRequests();// 绘制磁道请求点
        drawEnhancedSeekPath();// 绘制寻道路径

        if (isAnimating) {
            drawAnimatedHead();// 绘制动画磁头
        }
        else {
            drawEnhancedHead();// 绘制静态磁头
        }

        drawEnhancedInfoPanel();// 绘制信息面板
        drawAlgorithmComparison();// 绘制算法比较面板
        drawStatistics();// 绘制统计信息（寻道顺序）

        if (inputMode) {
            drawInputPanel();// 绘制输入面板
        }

        processInput();// 处理输入

        if (inputMode) {
            processInputMode();// 处理输入模式下的键盘事件
        }
        else if (autoMode && !algorithmCompleted && !isAnimating) {
            executeNextStep();
            Sleep(800);
        }

        FlushBatchDraw();// 刷新批量绘制内容

        ExMessage msg;
        if (peekmessage(&msg, EX_KEY)) {
            if (msg.message == WM_KEYDOWN) {
                if (inputMode) {
                    // 输入模式下的特殊处理在 processInputMode() 中
                }
                else {
                    switch (msg.vkcode) {
                    case '1': currentAlgorithm = 0; resetAlgorithm(); break;
                    case '2': currentAlgorithm = 1; resetAlgorithm(); break;
                    case '3': currentAlgorithm = 2; resetAlgorithm(); break;
                    case '4': currentAlgorithm = 3; resetAlgorithm(); break;
                    case VK_SPACE: autoMode = !autoMode; break;
                    case VK_RETURN:
                        if (!autoMode && !algorithmCompleted && !isAnimating) {
                            executeNextStep();
                        }
                        break;
                    case 'R':
                    case 'r':
                        resetAlgorithm();
                        break;
                    case 'I':
                    case 'i':
                        inputMode = true;
                        inputBuffer = "";
                        break;
                    case VK_ESCAPE:
                        closegraph();
                        return 0;
                    }
                }
            }
        }

        Sleep(16);
    }

    EndBatchDraw();
    closegraph();
    return 0;
}

// 初始化字体样式，设置界面显示效果
void initFonts() {
    LOGFONT f;
    gettextstyle(&f);
    f.lfQuality = ANTIALIASED_QUALITY;//抗锯齿
    f.lfOutPrecision = OUT_TT_PRECIS;
    f.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    f.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;

    f.lfHeight = NORMAL_FONT_SIZE;
    f.lfWeight = FW_NORMAL;
    _tcscpy_s(f.lfFaceName, _T("宋体"));
    settextstyle(&f);
    settextcolor(TEXT_COLOR);
    setbkmode(TRANSPARENT);
}

// 绘制主界面顶部、算法选择、模式切换和帮助说明
void drawEnhancedInterface() {
    setfillcolor(RGB(50, 70, 110));
    solidrectangle(0, 0, WIN_WIDTH, 110);

    LOGFONT titleFont;
    gettextstyle(&titleFont);
    titleFont.lfHeight = TITLE_FONT_SIZE + 2;
    titleFont.lfWeight = FW_BOLD;
    titleFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(titleFont.lfFaceName, _T("楷体"));
    settextstyle(&titleFont);

    settextcolor(WHITE);
    outtextxy(30, 35, "磁盘调度算法");

    LOGFONT nameFont;
    gettextstyle(&nameFont);
    nameFont.lfHeight = NORMAL_FONT_SIZE;
    nameFont.lfWeight = FW_BOLD;
    nameFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(nameFont.lfFaceName, _T("楷体"));
    settextstyle(&nameFont);
    outtextxy(WIN_WIDTH - 550, 8, "王滢");
    outtextxy(WIN_WIDTH - 550 + 30, 8 + 22, "韩笑");
    outtextxy(WIN_WIDTH - 550 + 30 + 30, 8 + 22 + 22, "王静文");
    outtextxy(WIN_WIDTH - 550 + 30 + 30 + 30, 8 + 22 + 22 + 22, "罗高捷");

    setfillcolor(HIGHLIGHT_COLOR);
    solidroundrect(WIN_WIDTH - 320, 25, WIN_WIDTH - 30, 85, 15, 15);

    LOGFONT algoFont;
    gettextstyle(&algoFont);
    algoFont.lfHeight = HEADER_FONT_SIZE;
    algoFont.lfWeight = FW_BOLD;
    algoFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(algoFont.lfFaceName, _T("宋体"));
    settextstyle(&algoFont);

    settextcolor(WHITE);
    char algoText[50];
    sprintf_s(algoText, "当前算法:  %s", algorithmNames[currentAlgorithm]);
    outtextxy(WIN_WIDTH - 300, 45, algoText);


    setfillcolor(RGB(240, 245, 250));
    solidroundrect(20, WIN_HEIGHT - 70, WIN_WIDTH - 20, WIN_HEIGHT - 15, 10, 10);
    setlinecolor(RGB(180, 190, 210));
    roundrect(20, WIN_HEIGHT - 70, WIN_WIDTH - 20, WIN_HEIGHT - 15, 10, 10);

    LOGFONT helpFont;
    gettextstyle(&helpFont);
    helpFont.lfHeight = NORMAL_FONT_SIZE;
    helpFont.lfWeight = FW_BOLD;
    helpFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(helpFont.lfFaceName, _T("宋体"));
    settextstyle(&helpFont);

    settextcolor(TEXT_COLOR);
    outtextxy(40 + 40, WIN_HEIGHT - 52, "i:输入磁道序列    1-4:切换算法    Space:自动/手动    Enter:下一步    R:重置    ESC:退出");
}

// 绘制磁道刻度轴和当前磁头位置
void drawEnhancedTrack() {
    setfillcolor(RGB(248, 250, 252));
    //左上右下
    solidroundrect(40, 400 - 10, WIN_WIDTH - 40, WIN_HEIGHT - 110 + 36, 10, 10);
    setlinecolor(RGB(200, 210, 220));
    roundrect(40, 400 - 10, WIN_WIDTH - 40, WIN_HEIGHT - 110 + 36, 10, 10);

    // 使用自定义范围
    int trackMin = customTrackMin;
    int trackMax = customTrackMax;
    int range = trackMax - trackMin;

    // 安全检查，确保范围有效
    if (range <= 0) {
        trackMin = 0;
        trackMax = 200;
        range = 200;
    }

    // 磁道背景
    setfillcolor(RGB(252, 253, 255));
    solidrectangle(MARGIN - 20, WIN_HEIGHT - 160, WIN_WIDTH - MARGIN + 20, WIN_HEIGHT - 80);

    // 磁道轴
    setlinecolor(RGB(60, 80, 110));
    setlinestyle(PS_SOLID, 4);
    line(MARGIN, WIN_HEIGHT - 120, WIN_WIDTH - MARGIN, WIN_HEIGHT - 120);

    // 动态计算刻度间隔
    int majorStep, minorStep;

    if (range > 500) {
        majorStep = 100;
        minorStep = 50;
    }
    else if (range > 200) {
        majorStep = 50;
        minorStep = 25;
    }
    else if (range > 100) {
        majorStep = 20;
        minorStep = 10;
    }
    else if (range > 50) {
        majorStep = 10;
        minorStep = 5;
    }
    else if (range > 20) {
        majorStep = 5;
        minorStep = 1;
    }
    else {
        majorStep = 2;
        minorStep = 1;
    }

    //绘制刻度
    setlinestyle(PS_SOLID, 3);

    for (int i = trackMin; i <= trackMax; i += minorStep)
    {
        int x = MARGIN + (i - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;

        if (i % majorStep == 0)
        {
            // 主刻度
            setlinecolor(RGB(40, 60, 100));
            line(x, WIN_HEIGHT - 135, x, WIN_HEIGHT - 105);

            // 智能标签显示：避免过于密集
            bool showLabel = true;
            if (range > 200)
            {
                showLabel = (i % (majorStep * 2) == 0);
            }
            else if (range > 100)
            {
                showLabel = (i % majorStep == 0);
            }

            if (showLabel)
            {
                char num[10];
                sprintf_s(num, "%d", i);

                LOGFONT trackFont;
                gettextstyle(&trackFont);
                trackFont.lfHeight = SMALL_FONT_SIZE + 2;
                trackFont.lfWeight = FW_BOLD;
                trackFont.lfQuality = ANTIALIASED_QUALITY;
                _tcscpy_s(trackFont.lfFaceName, _T("宋体"));
                settextstyle(&trackFont);

                settextcolor(RGB(30, 50, 90));
                outtextxy(x - textwidth(num) / 2, WIN_HEIGHT - 155, num);
            }
        }
        else {
            // 次刻度
            setlinecolor(RGB(100, 120, 150));
            line(x, WIN_HEIGHT - 125, x, WIN_HEIGHT - 115);
        }
    }

    // 绘制当前磁头位置的特别标记
    if (currentHead >= trackMin && currentHead <= trackMax) {
        int headX = MARGIN + (currentHead - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;
        setlinecolor(HEAD_COLOR);
        setlinestyle(PS_SOLID, 2);
        line(headX, WIN_HEIGHT - 105, headX, WIN_HEIGHT - 95);
    }
}

// 绘制静态磁头（非动画状态）
void drawEnhancedHead() {
    int trackMin = customTrackMin;
    int trackMax = customTrackMax;
    int range = trackMax - trackMin;

    if (range <= 0) return;

    int x = MARGIN + (currentHead - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;

    // 3D磁头效果
    setfillcolor(RGB(180, 180, 180));
    solidcircle(x + 4, WIN_HEIGHT - 120 + 4, 14);

    setfillcolor(HEAD_COLOR);
    solidcircle(x, WIN_HEIGHT - 120, 14);

    setfillcolor(RGB(255, 255, 255, 100));
    solidcircle(x - 4, WIN_HEIGHT - 124, 5);

    LOGFONT headFont;
    gettextstyle(&headFont);
    headFont.lfHeight = NORMAL_FONT_SIZE;
    headFont.lfWeight = FW_NORMAL;
    headFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(headFont.lfFaceName, _T("宋体"));
    settextstyle(&headFont);

    char headText[10];
    sprintf_s(headText, "%d", currentHead);
    settextcolor(HEAD_COLOR);

    setfillcolor(RGB(255, 255, 255, 200));
    solidroundrect(x - 30, WIN_HEIGHT - 190, x + 30, WIN_HEIGHT - 160, 5, 5);

    outtextxy(x - textwidth(headText) / 2, WIN_HEIGHT - 185, headText);
}

// 绘制磁头移动动画效果
void drawAnimatedHead() {
    int trackMin = customTrackMin;
    int trackMax = customTrackMax;
    int range = trackMax - trackMin;

    if (range <= 0) return;

    int fromX = MARGIN + (currentAnimationPath.first - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;
    int toX = MARGIN + (currentAnimationPath.second - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;

    float progress = (float)animationProgress / ANIMATION_DURATION;
    int currentX = fromX + (int)((toX - fromX) * progress);

    setfillcolor(RGB(180, 180, 180));
    solidcircle(currentX + 4, WIN_HEIGHT - 120 + 4, 14);

    setfillcolor(HEAD_COLOR);
    solidcircle(currentX, WIN_HEIGHT - 120, 14);

    setfillcolor(RGB(255, 255, 255, 100));
    solidcircle(currentX - 4, WIN_HEIGHT - 124, 5);

    int animatingTrack = currentAnimationPath.first +
        (int)((currentAnimationPath.second - currentAnimationPath.first) * progress);

    LOGFONT animFont;
    gettextstyle(&animFont);
    animFont.lfHeight = NORMAL_FONT_SIZE;
    animFont.lfWeight = FW_NORMAL;
    animFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(animFont.lfFaceName, _T("宋体"));
    settextstyle(&animFont);

    char headText[10];
    sprintf_s(headText, "%d", animatingTrack);
    settextcolor(HEAD_COLOR);

    setfillcolor(RGB(255, 255, 255, 200));
    solidroundrect(currentX - 30, WIN_HEIGHT - 190, currentX + 30, WIN_HEIGHT - 160, 5, 5);

    outtextxy(currentX - textwidth(headText) / 2, WIN_HEIGHT - 185, headText);

    int barWidth = 200;
    int barHeight = 10;
    int barX = WIN_WIDTH - barWidth - 50;
    int barY = WIN_HEIGHT - 180;

    setfillcolor(RGB(220, 220, 220));
    solidrectangle(barX, barY, barX + barWidth, barY + barHeight);

    setfillcolor(PATH_COLOR);
    solidrectangle(barX, barY, barX + (int)(barWidth * progress), barY + barHeight);

    LOGFONT progressFont;
    gettextstyle(&progressFont);
    progressFont.lfHeight = SMALL_FONT_SIZE;
    progressFont.lfWeight = FW_BOLD;
    progressFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(progressFont.lfFaceName, _T("宋体"));
    settextstyle(&progressFont);

    settextcolor(TEXT_COLOR);
    char progressText[50];
    sprintf_s(progressText, "寻道中: %d%%", (int)(progress * 100));
    outtextxy(barX, barY - 25, progressText);
}

// 绘制所有请求点（未完成和已完成），并显示标签
void drawEnhancedRequests() {
    int trackMin = customTrackMin;
    int trackMax = customTrackMax;
    int range = trackMax - trackMin;

    if (range <= 0) return;

    struct LabelInfo {
        int x;
        int y;
        int width;
    };
    vector<LabelInfo> drawnLabels;

    LOGFONT reqFont;
    gettextstyle(&reqFont);
    reqFont.lfHeight = NORMAL_FONT_SIZE;
    reqFont.lfWeight = FW_NORMAL;
    reqFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(reqFont.lfFaceName, _T("黑体"));
    settextstyle(&reqFont);

    for (int req : requests) {
        if (req < trackMin || req > trackMax) continue;

        int x = MARGIN + (req - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;

        setfillcolor(PENDING_COLOR);
        solidcircle(x, WIN_HEIGHT - 120, 10);

        if (!isAnimating) {
            setlinecolor(PENDING_COLOR);
            setlinestyle(PS_SOLID, 2);
            int pulseSize = 16 + (int)(8 * sin(GetTickCount() * 0.002));//0.01-
            circle(x, WIN_HEIGHT - 120, pulseSize);
        }

        char reqText[10];
        sprintf_s(reqText, "%d", req);
        int textWidth = textwidth(reqText);

        int y = WIN_HEIGHT - 150;
        for (const auto& label : drawnLabels) {
            if (abs(x - label.x) < textWidth + label.width) {
                //y = label.y - 30;
                x = label.x + label.width + 10;
                break;
            }
        }

        setfillcolor(RGB(255, 255, 255, 200));
        solidroundrect(x - textWidth / 2 - 5, y - 5, x + textWidth / 2 + 5, y + 25, 5, 5);

        settextcolor(PENDING_COLOR);
        outtextxy(x - textWidth / 2, y, reqText);
        drawnLabels.push_back({ x, y, textWidth });
    }

    for (int req : servedRequests) {
        if (req < trackMin || req > trackMax) continue;

        int x = MARGIN + (req - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;

        setfillcolor(COMPLETED_COLOR);
        solidcircle(x, WIN_HEIGHT - 120, 10);

        char reqText[10];
        sprintf_s(reqText, "%d", req);
        int textWidth = textwidth(reqText);

        int y = WIN_HEIGHT - 150;
        for (const auto& label : drawnLabels) {
            if (abs(x - label.x) < textWidth + label.width) {
                //y = label.y - 30;
                x = label.x + label.width + 10;
                break;
            }
        }

        setfillcolor(RGB(255, 255, 255, 200));
        solidroundrect(x - textWidth / 2 - 5, y - 5 + 70, x + textWidth / 2 + 5, y + 25 + 50, 5, 5);

        settextcolor(COMPLETED_COLOR);
        outtextxy(x - textWidth / 2, y + 40 + 10, reqText);
        drawnLabels.push_back({ x, y, textWidth });
    }
}

// 绘制磁头寻道路径及步骤标记
void drawEnhancedSeekPath() {
    if (seekPath.empty()) return;

    int trackMin = customTrackMin;
    int trackMax = customTrackMax;
    int range = trackMax - trackMin;

    if (range <= 0) return;

    setlinestyle(PS_SOLID, 3);
    const int START_Y = WIN_HEIGHT - 200;
    const int PATH_SPACING = 25;

    for (int i = 0; i < seekPath.size(); i++) {
        const auto& path = seekPath[i];
        int fromX = MARGIN + (path.first - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;
        int toX = MARGIN + (path.second - trackMin) * (WIN_WIDTH - 2 * MARGIN) / range;

        int pathY = START_Y - i * PATH_SPACING;
        int colorValue = 150 - i * 15;
        if (colorValue < 50) colorValue = 50;
        setlinecolor(RGB(colorValue, colorValue + 50, 255));

        line(fromX, pathY, toX, pathY);

        if (fromX < toX) {
            line(toX, pathY, toX - 10, pathY - 5);
            line(toX, pathY, toX - 10, pathY + 5);
        }
        else {
            line(toX, pathY, toX + 10, pathY - 5);
            line(toX, pathY, toX + 10, pathY + 5);
        }

        char stepText[10];
        sprintf_s(stepText, "%d", i + 1);
        settextcolor(RGB(colorValue, colorValue + 50, 255));

        LOGFONT stepFont;
        gettextstyle(&stepFont);
        stepFont.lfHeight = NORMAL_FONT_SIZE;
        stepFont.lfWeight = FW_NORMAL;
        stepFont.lfQuality = ANTIALIASED_QUALITY;
        _tcscpy_s(stepFont.lfFaceName, _T("宋体"));
        settextstyle(&stepFont);

        int textX, textY;
        if (fromX < toX) {
            textX = toX - 25;
        }
        else {
            textX = toX + 5;
        }
        textY = pathY - 25;

        outtextxy(textX, textY, stepText);

        setlinestyle(PS_DOT, 1);
        setlinecolor(RGB(150, 150, 150));
        line(fromX, pathY, fromX, WIN_HEIGHT - 120);
        line(toX, pathY, toX, WIN_HEIGHT - 120);
        setlinestyle(PS_SOLID, 3);
    }
}

// 绘制右侧信息面板，显示当前状态、统计数据等

void drawEnhancedInfoPanel() {
    setfillcolor(RGB(248, 250, 252));
    solidroundrect(WIN_WIDTH - 350, 120, WIN_WIDTH - 40, 350 - 30, 15, 15);
    setlinecolor(RGB(200, 210, 220));
    roundrect(WIN_WIDTH - 350, 120, WIN_WIDTH - 40, 350 - 30, 15, 15);

    LOGFONT titleFont;
    gettextstyle(&titleFont);
    titleFont.lfHeight = HEADER_FONT_SIZE;
    titleFont.lfWeight = FW_BOLD;
    titleFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(titleFont.lfFaceName, _T("华文中宋"));
    settextstyle(&titleFont);

    settextcolor(TITLE_COLOR);
    outtextxy(WIN_WIDTH - 330, 130, "调度信息");

    LOGFONT infoFont;
    gettextstyle(&infoFont);
    infoFont.lfHeight = NORMAL_FONT_SIZE;
    infoFont.lfWeight = FW_BOLD;
    infoFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(infoFont.lfFaceName, _T("宋体"));
    settextstyle(&infoFont);

    int yPos = 180;
    char infoText[100];

    sprintf_s(infoText, "   当前磁道: %d", currentHead);
    settextcolor(RGB(70, 100, 150));
    outtextxy(WIN_WIDTH - 350, yPos, infoText);

    yPos += 30;
    sprintf_s(infoText, "   总寻道长度: %d", totalSeek);
    settextcolor(RGB(80, 120, 180));
    outtextxy(WIN_WIDTH - 350, yPos, infoText);

    yPos += 30;
    if (!servedRequests.empty()) {
        double avgSeek = (double)totalSeek / servedRequests.size();
        sprintf_s(infoText, "   平均寻道长度: %.2f", avgSeek);
    }
    else {
        sprintf_s(infoText, "   平均寻道长度: 0.00");
    }
    settextcolor(RGB(90, 140, 200));
    outtextxy(WIN_WIDTH - 350, yPos, infoText);

    yPos += 30;
    sprintf_s(infoText, "   完成进度: %d/%d", servedRequests.size(), servedRequests.size() + requests.size());
    settextcolor(RGB(100, 160, 220));
    outtextxy(WIN_WIDTH - 350, yPos, infoText);

    if (algorithmCompleted) {
        LOGFONT completeFont;
        gettextstyle(&completeFont);
        completeFont.lfHeight = HEADER_FONT_SIZE;
        completeFont.lfWeight = FW_EXTRABOLD;
        completeFont.lfQuality = ANTIALIASED_QUALITY;
        _tcscpy_s(completeFont.lfFaceName, _T("楷体"));
        settextstyle(&completeFont);

        settextcolor(RGB(59, 140, 24));
        outtextxy(WIN_WIDTH - 330, yPos + 70, "执行完成!");
    }
}


void drawAlgorithmComparison() {
    setfillcolor(RGB(248, 250, 252));
    solidroundrect(40, 120, WIN_WIDTH - 360, 320, 15, 15);
    setlinecolor(RGB(200, 210, 220));
    roundrect(40, 120, WIN_WIDTH - 360, 320, 15, 15);

    LOGFONT modeFont;
    gettextstyle(&modeFont);
    modeFont.lfHeight = NORMAL_FONT_SIZE;
    modeFont.lfWeight = FW_BOLD;
    _tcscpy_s(modeFont.lfFaceName, _T("宋体"));
    settextstyle(&modeFont);

    settextcolor(BLACK);
    char modeText[50];
    sprintf_s(modeText, "模式: [%s]", autoMode ? "自动执行" : "手动控制");
    outtextxy(WIN_WIDTH - 360 - 200, 320 - 30, modeText);

    LOGFONT titleFont;
    gettextstyle(&titleFont);
    titleFont.lfHeight = HEADER_FONT_SIZE;
    titleFont.lfWeight = FW_BOLD;
    titleFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(titleFont.lfFaceName, _T("华文中宋"));
    settextstyle(&titleFont);

    settextcolor(TITLE_COLOR);
    outtextxy(60, 130, "算法比较");

    LOGFONT algoFont;
    gettextstyle(&algoFont);
    algoFont.lfHeight = NORMAL_FONT_SIZE;
    algoFont.lfWeight = FW_BOLD;
    algoFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(algoFont.lfFaceName, _T("华文中宋"));
    settextstyle(&algoFont);

    LOGFONT describeFont;
    gettextstyle(&describeFont);
    describeFont.lfHeight = SMALL_FONT_SIZE;
    describeFont.lfWeight = FW_BOLD;
    describeFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(describeFont.lfFaceName, _T("宋体"));
    settextstyle(&describeFont);

    // 绘制算法列表
    int yPos = 170;
    for (int i = 0; i < 4; i++) {
        if (i == currentAlgorithm) {
            settextcolor(HIGHLIGHT_COLOR);
            outtextxy(80, yPos, "· ");
        }
        else {
            settextcolor(TEXT_COLOR);
            outtextxy(80, yPos, "  ");
        }

        char algoInfo[100];
        switch (i) {
        case 0: sprintf_s(algoInfo, "FCFS - 先来先服务"); break;
        case 1: sprintf_s(algoInfo, "SSTF - 最短寻道时间优先"); break;
        case 2: sprintf_s(algoInfo, "SCAN - 电梯算法"); break;
        case 3: sprintf_s(algoInfo, "LOOK - 改进电梯算法"); break;
        }
        settextstyle(&algoFont);
        outtextxy(100, yPos, algoInfo);
        yPos += 35;
    }

    // 绘制当前选中算法的描述信息
    settextstyle(&describeFont);
    settextcolor(TEXT_COLOR);
    int descY = 170;

    char describeInfo[500];
    switch (currentAlgorithm) {
    case 0:
        sprintf_s(describeInfo, "   优点：公平；如果请求访问的磁道比较");
        outtextxy(WIN_WIDTH - 360 - 450, descY, describeInfo);
        sprintf_s(describeInfo, "集中的话，算法性能还算过的去；");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 20, describeInfo);

        sprintf_s(describeInfo, "   缺点：如果有大量进程竞争使用磁盘，");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 50, describeInfo);
        sprintf_s(describeInfo, "请求访问的磁道很分散，则FCFS在性能上很差。");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 70, describeInfo);
        sprintf_s(describeInfo, "寻道时间长。");
        break;
    case 1:
        sprintf_s(describeInfo, "   优点：平均寻道时间较短，整体性能较好；");
        outtextxy(WIN_WIDTH - 360 - 450, descY, describeInfo);

        sprintf_s(describeInfo, "   缺点：可能产生“饥饿 ”现象。");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 30, describeInfo);
        break;
    case 2:
        sprintf_s(describeInfo, "   优点：兼顾公平性和效率，不会产生饥饿");
        outtextxy(WIN_WIDTH - 360 - 450, descY, describeInfo);
        sprintf_s(describeInfo, "现象；");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 20, describeInfo);
        sprintf_s(describeInfo, "   缺点：当磁头移动到一端时，即使没有请");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 40, describeInfo);
        sprintf_s(describeInfo, "求也需要移动到端点。");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 60, describeInfo);
        break;
    case 3:
        sprintf_s(describeInfo, "   优点：SCAN算法的改进版，只在有请求的");
        outtextxy(WIN_WIDTH - 360 - 450, descY, describeInfo);
        sprintf_s(describeInfo, "方向移动；");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 20, describeInfo);

        sprintf_s(describeInfo, "   缺点：实现比SCAN稍复杂，但避免了不必");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 50, describeInfo);
        sprintf_s(describeInfo, "要的移动。");
        outtextxy(WIN_WIDTH - 360 - 450, descY + 70, describeInfo);
        break;
    }
}

//寻道顺序→
// 显示寻道顺序（已完成的请求）
void drawStatistics()
{
    LOGFONT statFont;
    gettextstyle(&statFont);
    statFont.lfHeight = NORMAL_FONT_SIZE;
    statFont.lfWeight = FW_BOLD;
    statFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(statFont.lfFaceName, _T("宋体"));
    settextstyle(&statFont);

    settextcolor(TEXT_COLOR);
    char orderText[200] = "寻道顺序: ";

    setfillcolor(RGB(248, 250, 252));
    solidroundrect(40, 330, WIN_WIDTH - 360, 380, 10, 10);
    setlinecolor(RGB(200, 210, 220));
    roundrect(40, 330, WIN_WIDTH - 360, 380, 10, 10);

    outtextxy(60, 340 + 5, orderText);
    if (servedRequests.size() > 1)
    {
        for (int i = 0; i < (int)servedRequests.size(); i++)
        {
            char temp[10];
            sprintf_s(temp, "%d", servedRequests[i]);
            strcat_s(orderText, temp);
            if (i < (int)servedRequests.size() - 1)
            {
                strcat_s(orderText, " → ");
            }
        }
        outtextxy(60, 340 + 5, orderText);
    }
}

// 更新动画进度，控制磁头移动
void updateAnimation()
{
    animationProgress++;
    if (animationProgress >= ANIMATION_DURATION)
    {
        isAnimating = false;
        animationProgress = 0;
        currentHead = currentAnimationPath.second;
    }
}

// 执行算法下一步，计算下一个请求并更新状态
void executeNextStep() {
    // 检查请求队列是否为空，如果为空则标记算法完成并返回
    if (requests.empty()) {
        algorithmCompleted = true;
        return;
    }

    int nextTrack = -1;        // 存储计算得到的下一个磁道位置，初始化为-1表示无效值
    int fromTrack = currentHead; // 记录当前磁头位置作为移动起点

    // 根据当前选择的算法类型，调用相应的计算函数获取下一个要访问的磁道
    switch (currentAlgorithm) {
    case 0: nextTrack = calculateNextRequestFCFS(); break;  // 先来先服务算法
    case 1: nextTrack = calculateNextRequestSSTF(); break;  // 最短寻道时间优先算法
    case 2: nextTrack = calculateNextRequestSCAN(); break;  // 电梯扫描算法
    case 3: nextTrack = calculateNextRequestLOOK(); break;  // 改进电梯算法
    }

    // 如果成功获取到有效的下一个磁道位置
    if (nextTrack != -1) {
        isAnimating = true;             // 启动动画状态标志
        animationProgress = 0;           // 重置动画进度为初始状态
        currentAnimationPath = { fromTrack, nextTrack };  // 设置当前动画路径（起点到终点）

        int seekLength = abs(nextTrack - currentHead);  // 计算本次寻道长度（绝对距离）
        totalSeek += seekLength;         // 累加到总寻道长度中
        seekPath.push_back({ fromTrack, nextTrack });  // 将本次移动路径添加到历史记录中

        // 在请求队列中查找该磁道位置并移除（标记为已处理）
        auto it = find(requests.begin(), requests.end(), nextTrack);
        if (it != requests.end()) {
            requests.erase(it);                      // 从待处理队列中移除
            servedRequests.push_back(nextTrack);     // 添加到已处理队列中
        }
    }

    // 再次检查请求队列是否为空（可能在本次处理后变为空）
    if (requests.empty()) {
        algorithmCompleted = true;  // 如果所有请求都已处理，标记算法执行完成
    }
}

// 重置算法状态，恢复初始请求和参数
void resetAlgorithm() {
    if (customRequests.empty()) {
        requests = { 98, 138, 37, 122, 14, 124, 65, 67 };
    }
    else {
        requests = customRequests;
    }

    servedRequests.clear();
    seekPath.clear();
    totalSeek = 0;
    currentHead = initialHeadPosition;  // 使用保存的初始磁头位置
    algorithmCompleted = false;
    isAnimating = false;
    animationProgress = 0;
    scanDirection = 1;
    lookDirection = 1;
}

// FCFS算法：返回队首请求
int calculateNextRequestFCFS() {
    return requests[0];
}

// SSTF算法：返回距离当前磁头最近的请求
int calculateNextRequestSSTF() {
    int closest = requests[0];
    int minDistance = abs(closest - currentHead);

    for (int req : requests) {
        int distance = abs(req - currentHead);
        if (distance < minDistance) {
            minDistance = distance;
            closest = req;
        }
    }
    return closest;
}

// SCAN算法：模拟磁头向一个方向移动，优先处理该方向上的请求
int calculateNextRequestSCAN() {
    vector<int> innerRequests, outerRequests;

    for (int req : requests) {
        if (req <= currentHead) innerRequests.push_back(req);
        else outerRequests.push_back(req);
    }

    if (scanDirection == 1) {
        if (!innerRequests.empty()) {
            sort(innerRequests.begin(), innerRequests.end(), greater<int>());
            return innerRequests[0];
        }
        else {
            scanDirection = -1;
            return customTrackMin;
        }
    }
    else {
        if (!outerRequests.empty()) {
            sort(outerRequests.begin(), outerRequests.end());
            return outerRequests[0];
        }
        else {
            scanDirection = 1;
            return customTrackMax;
        }
    }
}

// LOOK算法：类似SCAN，但只移动到最远请求，不到边界
int calculateNextRequestLOOK() {
    vector<int> innerRequests, outerRequests;

    for (int req : requests) {
        if (req <= currentHead) innerRequests.push_back(req);
        else outerRequests.push_back(req);
    }

    if (lookDirection == 1) {
        if (!innerRequests.empty()) {
            sort(innerRequests.begin(), innerRequests.end(), greater<int>());
            return innerRequests[0];
        }
        else if (!outerRequests.empty()) {
            lookDirection = -1;
            sort(outerRequests.begin(), outerRequests.end());
            return outerRequests[0];
        }
    }
    else {
        if (!outerRequests.empty()) {
            sort(outerRequests.begin(), outerRequests.end());
            return outerRequests[0];
        }
        else if (!innerRequests.empty()) {
            lookDirection = 1;
            sort(innerRequests.begin(), innerRequests.end(), greater<int>());
            return innerRequests[0];
        }
    }
    return requests[0];
}

// 绘制参数输入面板，支持请求数组、磁道范围、磁头位置的交互输入
void drawInputPanel() {
    setfillcolor(RGB(0, 0, 0, 128));
    solidrectangle(0, 0, WIN_WIDTH, WIN_HEIGHT);

    setfillcolor(WHITE);
    solidroundrect(200, 150, WIN_WIDTH - 200, WIN_HEIGHT - 150, 20, 20);
    setlinecolor(RGB(100, 100, 100));
    roundrect(200, 150, WIN_WIDTH - 200, WIN_HEIGHT - 150, 20, 20);

    LOGFONT titleFont;
    gettextstyle(&titleFont);
    titleFont.lfHeight = TITLE_FONT_SIZE;
    titleFont.lfWeight = FW_BOLD;
    titleFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(titleFont.lfFaceName, _T("华文中宋"));
    settextstyle(&titleFont);

    settextcolor(TITLE_COLOR);
    outtextxy(300 + 150, 170, "磁道序列参数设置");

    LOGFONT normalFont;
    gettextstyle(&normalFont);
    normalFont.lfHeight = NORMAL_FONT_SIZE;
    normalFont.lfWeight = FW_BOLD;
    normalFont.lfQuality = ANTIALIASED_QUALITY;
    _tcscpy_s(normalFont.lfFaceName, _T("宋体"));
    settextstyle(&normalFont);

    settextcolor(TEXT_COLOR);
    outtextxy(250, 220 + 20, "请求数组 (逗号分隔):");

    setfillcolor(RGB(240, 240, 240));
    solidrectangle(250, 250 + 20, WIN_WIDTH - 250, 300 + 20);
    setlinecolor(currentInputField == FIELD_REQUESTS ? HIGHLIGHT_COLOR : RGB(150, 150, 150));
    rectangle(250, 250 + 20, WIN_WIDTH - 250, 300 + 20);

    settextcolor(BLACK);
    if (currentInputField == FIELD_REQUESTS && inputBuffer.empty()) {
        settextcolor(RGB(150, 150, 150));
        outtextxy(260, 260 + 20, "请输入请求数组...");
    }
    else if (currentInputField == FIELD_REQUESTS) {
        settextcolor(BLACK);
        outtextxy(260, 260 + 20, inputBuffer.c_str());
    }
    else {
        if (customRequests.empty()) {
            settextcolor(RGB(150, 150, 150));
            outtextxy(260, 260 + 20, "未设置");
        }
        else {
            settextcolor(BLACK);
            string displayText = "";
            for (int i = 0; i < (int)customRequests.size(); i++) {
                displayText += to_string(customRequests[i]);
                if (i < (int)customRequests.size() - 1)displayText += ",";
            }
            
            outtextxy(260, 260 + 20, displayText.c_str());
        }
    }

    outtextxy(250, 320 + 30, "最小寻道长度:");
    setfillcolor(RGB(240, 240, 240));
    solidrectangle(400, 320 + 20, 550, 370 + 20);
    setlinecolor(currentInputField == FIELD_MIN_TRACK ? HIGHLIGHT_COLOR : RGB(150, 150, 150));
    rectangle(400, 320 + 20, 550, 370 + 20);

    settextcolor(BLACK);
    if (currentInputField == FIELD_MIN_TRACK) {
        outtextxy(410, 330 + 20, inputBuffer.c_str());
    }
    else {
        outtextxy(410, 330 + 20, to_string(customTrackMin).c_str());
    }

    outtextxy(250, 390 + 30, "最大寻道长度:");
    setfillcolor(RGB(240, 240, 240));
    solidrectangle(400, 390 + 20, 550, 440 + 20);
    setlinecolor(currentInputField == FIELD_MAX_TRACK ? HIGHLIGHT_COLOR : RGB(150, 150, 150));
    rectangle(400, 390 + 20, 550, 440 + 20);

    settextcolor(BLACK);
    if (currentInputField == FIELD_MAX_TRACK) {
        outtextxy(410, 400 + 20, inputBuffer.c_str());
    }
    else {
        outtextxy(410, 400 + 20, to_string(customTrackMax).c_str());
    }

    outtextxy(250, 460 + 30, "当前磁头位置:");
    setfillcolor(RGB(240, 240, 240));
    solidrectangle(400, 460 + 20, 550, 510 + 20);
    setlinecolor(currentInputField == FIELD_CURRENT_HEAD ? HIGHLIGHT_COLOR : RGB(150, 150, 150));
    rectangle(400, 460 + 20, 550, 510 + 20);

    settextcolor(BLACK);
    if (currentInputField == FIELD_CURRENT_HEAD) {
        outtextxy(410, 470 + 20, inputBuffer.c_str());
    }
    else {
        outtextxy(410, 470 + 20, to_string(currentHead).c_str());
    }

    static int cursorBlink = 0;
    cursorBlink = (cursorBlink + 1) % 60;
    if (cursorBlink < 30) {
        int cursorX = 0, cursorY = 0;
        switch (currentInputField) {
        case FIELD_REQUESTS:
            cursorX = 260 + textwidth(inputBuffer.c_str());
            cursorY = 260 + 20;
            break;
        case FIELD_MIN_TRACK:
            cursorX = 410 + textwidth(inputBuffer.c_str());
            cursorY = 330 + 20;
            break;
        case FIELD_MAX_TRACK:
            cursorX = 410 + textwidth(inputBuffer.c_str());
            cursorY = 400 + 20;
            break;
        case FIELD_CURRENT_HEAD:
            cursorX = 410 + textwidth(inputBuffer.c_str());
            cursorY = 470 + 20;
            break;
        }
        setlinecolor(BLACK);
        line(cursorX, cursorY, cursorX, cursorY + 30);
    }

    settextcolor(RED);
    outtextxy(250, 530 + 30, "操作说明: 输入完当前字段后请按Enter确认，自动切换至下一行");
    settextcolor(SUBTITLE_COLOR);
    outtextxy(250, 530 + 60, "Enter-确认  ESC-取消  Backspace-删除  Tab-切换字段");
}

// 处理输入模式下的键盘事件，实现字段切换和数据录入
void processInputMode() {
    ExMessage msg;
    while (peekmessage(&msg, EX_KEY)) {
        if (msg.message == WM_KEYDOWN) {
            switch (msg.vkcode) {
            case VK_RETURN:  // 确认当前字段输入
                applyCurrentFieldInput();  // 应用当前字段的输入

                // 修改前：自动切换到下一个字段
                // currentInputField = (currentInputField + 1) % FIELD_COUNT;

                // 修改后：只有在不是最后一个字段时才切换到下一个
                if (currentInputField < FIELD_CURRENT_HEAD) {
                    currentInputField = currentInputField + 1;
                }
                else {
                    // 已经是最后一个字段，退出输入模式
                    inputMode = false;
                    resetAlgorithm();  // 使用新的参数重置算法
                }

                inputBuffer = "";  // 清空输入缓冲区
                break;

            case VK_ESCAPE:  // 取消输入
                inputMode = false;
                break;

            case VK_BACK:    // 退格键
                if (!inputBuffer.empty()) {
                    inputBuffer.pop_back();
                }
                break;

            case VK_TAB:     // Tab键切换字段
                applyCurrentFieldInput();  // 先保存当前字段的输入
                currentInputField = (currentInputField + 1) % FIELD_COUNT;
                inputBuffer = "";  // 清空输入缓冲区
                break;

            default:
                // 处理字符输入
                if (currentInputField == FIELD_REQUESTS) {
                    // 请求数组字段：允许数字和逗号
                    if (msg.vkcode >= '0' && msg.vkcode <= '9') {
                        inputBuffer += (char)msg.vkcode;
                    }
                    else if (msg.vkcode == VK_OEM_COMMA || msg.vkcode == 188) {
                        inputBuffer += ',';
                    }
                }
                else {
                    // 其他字段：只允许数字
                    if (msg.vkcode >= '0' && msg.vkcode <= '9') {
                        inputBuffer += (char)msg.vkcode;
                    }
                }
                break;
            }
        }
        peekmessage(&msg, EX_KEY);  // 清除消息
    }
}

// 解析输入的请求数组字符串，转换为整数列表
void parseInputRequests() {
    customRequests.clear();        // 清空自定义请求数组，准备接收新数据
    if (inputBuffer.empty()) return; // 如果输入缓冲区为空，直接返回

    stringstream ss(inputBuffer);  // 使用字符串流处理输入缓冲区内容
    string token;                  // 用于存储分割后的单个标记

    // 使用逗号作为分隔符，逐个提取标记
    while (getline(ss, token, ',')) {
        // 清理空格和无效字符：移除token中的所有空格字符
        token.erase(remove(token.begin(), token.end(), ' '), token.end());
        if (!token.empty()) {      // 检查清理后的token是否非空
            try {
                int value = stoi(token);  // 将字符串转换为整数
                // 范围验证：检查值是否在自定义磁道范围内
                if (value >= customTrackMin && value <= customTrackMax) {
                    customRequests.push_back(value);  // 将有效值添加到请求数组
                }
            }
            catch (...) {
                // 忽略转换错误：当stoi转换失败时（如非数字字符），静默跳过
            }
        }
    }

    // 去重处理：移除相邻的重复元素
    customRequests.erase(unique(customRequests.begin(), customRequests.end()),
        customRequests.end());
}

// 应用自定义参数到主请求队列
void applyCustomSettings() {
    if (!customRequests.empty()) {
        requests = customRequests;
    }
}

// 根据当前输入字段，将输入内容应用到对应参数
void applyCurrentFieldInput() {
    if (inputBuffer.empty()) return;

    switch (currentInputField) {
    case FIELD_REQUESTS:
        parseInputRequests();  // 解析请求数组
        break;
    case FIELD_MIN_TRACK:
        try {
            int value = stoi(inputBuffer);
            if (value >= 0 && value <= 1000) {  // 设置合理范围
                customTrackMin = value;
            }
        }
        catch (...) {
            // 忽略无效输入
        }
        break;
    case FIELD_MAX_TRACK:
        try {
            int value = stoi(inputBuffer);
            if (value >= customTrackMin && value <= 1000) {
                customTrackMax = value;
            }
        }
        catch (...) {
            // 忽略无效输入
        }
        break;
    case FIELD_CURRENT_HEAD:
        try {
            int value = stoi(inputBuffer);
            if (value >= customTrackMin && value <= customTrackMax) {
                currentHead = value;
                initialHeadPosition = value;  // 保存用户设置的磁头位置
            }
        }
        catch (...) {
            // 忽略无效输入
        }
        break;
    }

    inputBuffer = "";  // 清空输入缓冲区
}

// 主循环输入处理（此处为空，实际输入在 processInputMode 中处理）
void processInput() {
    // 空函数
}