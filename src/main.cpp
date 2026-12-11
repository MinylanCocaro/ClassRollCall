// 全班点名程序（动画版）
// 依赖：Windows 7+，MinGW / Dev-C++ / Visual Studio 2019+
// 源码为 UTF-8，需把字符串字面量按 GBK 编码（MinGW: -fexec-charset=GBK，MSVC: /execution-charset:.936）

// 必须在包含 windows.h 之前取消 Unicode 宏，否则 API 会解析成 ...W 版本，char* 参数无法编译
#undef UNICODE
#undef _UNICODE

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <chrono>
#include <stdexcept>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif


// ---------------- 随机数 ----------------

// 现代 C++ 安全随机数生成器（适配老版本编译器）
std::mt19937& GetRNG() {
    static std::mt19937 gen;
    static bool initialized = false;
    if (!initialized) {
        try {
            std::random_device rd;
            unsigned int seed = rd();
            gen.seed(seed);
        } catch (const std::exception&) {
            // 降级：高精度时钟
            auto now = std::chrono::high_resolution_clock::now();
            auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(
                             now.time_since_epoch()).count();
            gen.seed(static_cast<unsigned int>(nanos));
        } catch (...) {
            // 终极方案
            gen.seed(static_cast<unsigned int>(GetTickCount()));
        }
        initialized = true;
    }
    return gen;
}

// 封装安全的随机数生成函数
int SafeRand(int min, int max) {
    if (max <= min) return min;
    std::uniform_int_distribution<int> dist(min, max);
    return dist(GetRNG());
}

// 回弹缓动
float EaseOutBack(float t) {
    float c1 = 1.70158f, c3 = c1 + 1.0f;
    return 1.0f + c3 * pow(t - 1.0f, 3.0f) + c1 * pow(t - 1.0f, 2.0f);
}

template<typename T> T Clamp(T val, T min, T max) {
    return (val < min) ? min : (val > max) ? max : val;
}

// ---------------- 全局状态 ----------------

enum class AnimState { Idle, Rolling, Settlement };

// 名单：按需修改，保持 "名字" 的形式
std::vector<std::string> nameList = {
    "张三", "李四", "王五", "赵六", "孙七", "周八", "吴九", "郑十",
    "徐一", "钱二", "孙三", "李四1", "周五", "吴六", "郑七", "王八"
};

std::string currentName = "准备就绪";
AnimState animState = AnimState::Idle;

POINT mousePos = {0, 0};
RECT btnRect = {433, 480, 633, 540};
RECT closeBtnRect = {1016, 10, 1056, 50};

DWORD settlementStartTime = 0;
DWORD rollTimerId = 1;
DWORD animTimerId = 2;

const COLORREF ZZZ_YELLOW = RGB(255, 210, 0);
const COLORREF ZZZ_WHITE = RGB(255, 255, 255);
const COLORREF ZZZ_BG = RGB(22, 22, 24);
const COLORREF ZZZ_BLACK = RGB(15, 15, 15);

// ---------------- 绘制 ----------------

void DoPaint(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);

    // 双缓冲，避免闪烁
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

    int shakeX = 0, shakeY = 0;
    float animProgress = 0.0f;
    bool isHitStop = false;

    if (animState == AnimState::Settlement) {
        DWORD elapsed = GetTickCount() - settlementStartTime;
        animProgress = elapsed / 1800.0f;
        if (animProgress > 1.0f) animProgress = 1.0f;

        // 定格 + 抖动
        if (animProgress > 0.40f && animProgress < 0.48f) {
            isHitStop = true;
            animProgress = 0.40f;
        }
        if (!isHitStop && animProgress > 0.48f && animProgress < 0.70f) {
            float t = (animProgress - 0.48f) / 0.22f;
            float intensity = 15.0f * (1.0f - t);
            shakeX = SafeRand(-(int)intensity, (int)intensity);
            shakeY = SafeRand(-(int)intensity, (int)intensity);
        }
    }

    SetViewportOrgEx(memDC, shakeX, shakeY, NULL);

    COLORREF currentBg = ZZZ_BG;
    if (animState == AnimState::Settlement && animProgress >= 0.40f) {
        currentBg = ZZZ_WHITE;
    }

    HBRUSH bgBrush = CreateSolidBrush(currentBg);
    FillRect(memDC, &rc, bgBrush);
    DeleteObject(bgBrush);

    // 结算阶段的斜切色块
    if (animState == AnimState::Settlement && animProgress < 0.40f) {
        int W = rc.right;
        int H = rc.bottom;

        float p_yellow = Clamp(animProgress / 0.25f, 0.0f, 1.0f);
        int w_yellow = (int)(W * p_yellow);
        RECT r_yellow = {0, 0, w_yellow, H};
        HBRUSH hbr_yellow = CreateSolidBrush(ZZZ_YELLOW);
        FillRect(memDC, &r_yellow, hbr_yellow);
        DeleteObject(hbr_yellow);
        if (p_yellow > 0 && p_yellow < 1.0) {
            for (int i = 0; i < 4; i++) {
                int bx = w_yellow + SafeRand(0, 30);
                int by = SafeRand(0, H);
                int bsize = SafeRand(10, 35);
                RECT block = {bx, by, bx + bsize, by + bsize};
                HBRUSH bBrush = CreateSolidBrush(ZZZ_YELLOW);
                FillRect(memDC, &block, bBrush);
                DeleteObject(bBrush);
            }
        }

        float p_white = Clamp((animProgress - 0.15f) / 0.25f, 0.0f, 1.0f);
        int w_white = (int)(W * p_white);
        RECT r_white = {0, 0, w_white, H};
        HBRUSH hbr_white = CreateSolidBrush(ZZZ_WHITE);
        FillRect(memDC, &r_white, hbr_white);
        DeleteObject(hbr_white);
        if (p_white > 0 && p_white < 1.0) {
            for (int i = 0; i < 4; i++) {
                int bx = w_white + SafeRand(0, 30);
                int by = SafeRand(0, H);
                int bsize = SafeRand(10, 35);
                RECT block = {bx, by, bx + bsize, by + bsize};
                HBRUSH bBrush = CreateSolidBrush(ZZZ_WHITE);
                FillRect(memDC, &block, bBrush);
                DeleteObject(bBrush);
            }
        }
    }

    SetBkMode(memDC, TRANSPARENT);

    HFONT hOldFont = (HFONT)GetCurrentObject(memDC, OBJ_FONT);

    // 标题
    HFONT hTitleFont = CreateFont(24, 0, 0, 0, FW_HEAVY, 0, 0, 0, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH, "微软雅黑");
    SelectObject(memDC, hTitleFont);
    SetTextColor(memDC, (currentBg == ZZZ_WHITE) ? RGB(80, 80, 80) : RGB(120, 120, 120));
    DrawText(memDC, "★ TOTALIZE SYSTEM ★", -1, &rc, DT_CENTER | DT_TOP | DT_SINGLELINE);
    SelectObject(memDC, hOldFont);
    DeleteObject(hTitleFont);

    // 名字：缩放 + 故障风
    int baseFontSize = 130;
    int fontSize = 0;
    COLORREF mainColor = ZZZ_WHITE;
    bool doGlitch = false;

    if (animState == AnimState::Settlement) {
        if (animProgress < 0.40f) {
            fontSize = 0;
        } else if (animProgress < 0.48f) {
            fontSize = (int)(baseFontSize * 2.5f);
            mainColor = ZZZ_BLACK;
        } else if (animProgress < 0.80f) {
            float t = (animProgress - 0.48f) / 0.32f;
            float scale = 2.5f - 1.5f * EaseOutBack(t);
            fontSize = (int)(baseFontSize * Clamp(scale, 1.0f, 2.5f));
            mainColor = ZZZ_BLACK;
            doGlitch = true;
        } else {
            fontSize = baseFontSize;
            mainColor = ZZZ_BLACK;
            doGlitch = (SafeRand(0, 7) == 0);
        }
    } else {
        fontSize = baseFontSize;
        mainColor = ZZZ_WHITE;
        doGlitch = false;
    }

    if (fontSize > 0) {
        HFONT hNameFont = CreateFont(fontSize, 0, 0, 0, FW_BLACK, 0, 0, 0, DEFAULT_CHARSET,
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH, "微软雅黑");
        SelectObject(memDC, hNameFont);

        SIZE sz;
        GetTextExtentPoint32(memDC, currentName.c_str(), (int)currentName.length(), &sz);
        int textX = (rc.right - sz.cx) / 2;
        int textY = (rc.bottom - sz.cy) / 2 - 20;

        if (doGlitch) {
            int offset1 = SafeRand(-8, 8);
            int offset2 = SafeRand(-12, 12);
            SetTextColor(memDC, ZZZ_YELLOW);
            TextOut(memDC, textX + offset2, textY, currentName.c_str(), (int)currentName.length());
            SetTextColor(memDC, ZZZ_WHITE);
            TextOut(memDC, textX - offset1, textY, currentName.c_str(), (int)currentName.length());
            SetTextColor(memDC, mainColor);
            TextOut(memDC, textX + offset1, textY, currentName.c_str(), (int)currentName.length());

            for (int i = 0; i < 3; i++) {
                int bx = textX + SafeRand(0, sz.cx);
                int by = textY + SafeRand(0, sz.cy);
                int bw = SafeRand(15, 65);
                int bh = SafeRand(5, 15);
                RECT block = {bx, by, bx + bw, by + bh};
                HBRUSH bBrush = CreateSolidBrush((SafeRand(0, 1) == 0) ? ZZZ_YELLOW : ZZZ_BLACK);
                FillRect(memDC, &block, bBrush);
                DeleteObject(bBrush);
            }
        } else {
            SetTextColor(memDC, mainColor);
            TextOut(memDC, textX, textY, currentName.c_str(), (int)currentName.length());
        }

        SelectObject(memDC, hOldFont);
        DeleteObject(hNameFont);
    }

    SetViewportOrgEx(memDC, 0, 0, NULL);

    // 点名按钮
    bool isHover = PtInRect(&btnRect, mousePos);
    COLORREF btnBg = isHover ? ZZZ_YELLOW : ZZZ_BLACK;
    COLORREF btnTextCol = isHover ? ZZZ_BLACK : ZZZ_WHITE;

    HBRUSH btnBrush = CreateSolidBrush(btnBg);
    if (isHover) {
        RECT btnShadow = {btnRect.left + 5, btnRect.top + 5,
                          btnRect.right + 5, btnRect.bottom + 5};
        HBRUSH shadowBrush = CreateSolidBrush(ZZZ_YELLOW);
        FillRect(memDC, &btnShadow, shadowBrush);
        DeleteObject(shadowBrush);
    }
    FillRect(memDC, &btnRect, btnBrush);
    DeleteObject(btnBrush);

    HFONT hBtnFont = CreateFont(22, 0, 0, 0, FW_HEAVY, 0, 0, 0, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, "微软雅黑");
    SelectObject(memDC, hBtnFont);
    SetTextColor(memDC, btnTextCol);
    std::string btnText = (animState == AnimState::Rolling) ? "停止点名 [SPACE]" : "开始点名 [SPACE]";
    DrawText(memDC, btnText.c_str(), -1, &btnRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(memDC, hOldFont);
    DeleteObject(hBtnFont);

    // 关闭按钮
    bool isCloseHover = PtInRect(&closeBtnRect, mousePos);
    HBRUSH closeBrush = CreateSolidBrush(isCloseHover ? RGB(232, 17, 35) : ZZZ_BLACK);
    FillRect(memDC, &closeBtnRect, closeBrush);
    DeleteObject(closeBrush);

    HFONT hCloseFont = CreateFont(20, 0, 0, 0, FW_HEAVY, 0, 0, 0, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH, "Arial");
    SelectObject(memDC, hCloseFont);
    SetTextColor(memDC, ZZZ_WHITE);
    DrawText(memDC, "X", -1, &closeBtnRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(memDC, hOldFont);
    DeleteObject(hCloseFont);

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

// ---------------- 消息处理 ----------------

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        DoPaint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        break;
    }

    case WM_MOUSEMOVE:
        mousePos.x = GET_X_LPARAM(lParam);
        mousePos.y = GET_Y_LPARAM(lParam);
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_TIMER: {
        if (wParam == rollTimerId) {
            int idx = SafeRand(0, (int)nameList.size() - 1);
            currentName = nameList[idx];
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wParam == animTimerId) {
            DWORD elapsed = GetTickCount() - settlementStartTime;
            float progress = elapsed / 1800.0f;
            if (progress >= 1.0f) {
                KillTimer(hwnd, animTimerId);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
        } else if (wParam == VK_SPACE) {
            KillTimer(hwnd, rollTimerId);
            KillTimer(hwnd, animTimerId);

            if (animState == AnimState::Rolling) {
                animState = AnimState::Settlement;
                settlementStartTime = GetTickCount();
                SetTimer(hwnd, animTimerId, 16, NULL);
            } else {
                animState = AnimState::Rolling;
                SetTimer(hwnd, rollTimerId, 50, NULL);
            }
        }
        break;

    case WM_LBUTTONDOWN:
        if (PtInRect(&closeBtnRect, mousePos)) {
            PostQuitMessage(0);
        } else if (PtInRect(&btnRect, mousePos)) {
            SendMessage(hwnd, WM_KEYDOWN, VK_SPACE, 0);
        }
        break;

    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProc(hwnd, msg, wParam, lParam);
        if (hit == HTCLIENT) {
            POINT pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(hwnd, &pt);
            if (!PtInRect(&btnRect, pt) && !PtInRect(&closeBtnRect, pt)) {
                return HTCAPTION;
            }
        }
        return hit;
    }

    case WM_DESTROY:
        KillTimer(hwnd, rollTimerId);
        KillTimer(hwnd, animTimerId);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ---------------- 入口 ----------------

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    GetRNG();  // 预热随机数生成器

    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "ZZZ_RollNameUI";
    RegisterClass(&wc);

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = 1066, winH = 600;

    HWND hwnd = CreateWindowEx(0, "ZZZ_RollNameUI", "全班点名",
                               WS_POPUP | WS_VISIBLE,
                               (screenW - winW) / 2, (screenH - winH) / 2,
                               winW, winH, NULL, NULL, hInstance, NULL);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
