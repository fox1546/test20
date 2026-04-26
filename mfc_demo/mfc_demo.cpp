// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"

#define MAX_LOADSTRING 100

// 全局变量:
HINSTANCE hInst;                                // 当前实例
WCHAR szTitle[MAX_LOADSTRING];                  // 标题栏文本
WCHAR szWindowClass[MAX_LOADSTRING];            // 主窗口类名

// 电子琴按键定义
// 按键 "asdfghjkl;'" 对应从低到高的音频
struct PianoKey {
    TCHAR keyChar;
    int frequency;
    RECT rect;
    BOOL isPressed;
    int noteIndex;
};

std::vector<PianoKey> g_pianoKeys;
std::vector<std::pair<int, DWORD>> g_recordedNotes; // 音符索引和时间戳
BOOL g_isRecording = FALSE;
BOOL g_isPlayingBack = FALSE;
DWORD g_recordStartTime = 0;
HWND g_hWndMain = NULL;

// 菜单命令ID
#define IDM_PLAYBACK    32771
#define IDM_RESTART     32772
#define IDM_RECORD      32773

// 此代码模块中包含的函数的前向声明:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

// 电子琴函数声明
void InitPianoKeys();
void DrawPianoKeys(HDC hdc, HWND hWnd);
int FindKeyByChar(TCHAR keyChar);
int FindKeyByPoint(int x, int y);
void PlayNote(int keyIndex);
void StartRecording();
void StopRecording();
void Playback();
void Restart();
DWORD GetCurrentTimeMs();

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: 在此处放置代码。

    // 初始化全局字符串
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // 执行应用程序初始化:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    // 主消息循环:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  函数: MyRegisterClass()
//
//  目标: 注册窗口类。
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   函数: InitInstance(HINSTANCE, int)
//
//   目标: 保存实例句柄并创建主窗口
//
//   注释:
//
//        在此函数中，我们在全局变量中保存实例句柄并
//        创建和显示主程序窗口。
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // 将实例句柄存储在全局变量中

   // 初始化电子琴按键
   InitPianoKeys();

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, 1000, 400, nullptr, nullptr, hInstance, nullptr);

   g_hWndMain = hWnd;

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  函数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目标: 处理主窗口的消息。
//
//  WM_COMMAND  - 处理应用程序菜单
//  WM_PAINT    - 绘制主窗口
//  WM_DESTROY  - 发送退出消息并返回
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        {
            // 创建菜单
            HMENU hMenu = CreateMenu();
            HMENU hSubMenu = CreatePopupMenu();
            
            AppendMenuW(hSubMenu, MF_STRING, IDM_RECORD, L"开始录音(&R)");
            AppendMenuW(hSubMenu, MF_STRING, IDM_PLAYBACK, L"回放(&P)");
            AppendMenuW(hSubMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hSubMenu, MF_STRING, IDM_RESTART, L"重新开始(&N)");
            AppendMenuW(hSubMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hSubMenu, MF_STRING, IDM_ABOUT, L"关于(&A)...");
            AppendMenuW(hSubMenu, MF_STRING, IDM_EXIT, L"退出(&X)");
            
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hSubMenu, L"操作(&O)");
            SetMenu(hWnd, hMenu);
        }
        break;
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // 分析菜单选择:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDM_RECORD:
                if (g_isRecording)
                {
                    StopRecording();
                    // 更新菜单文本
                    HMENU hMenu = GetMenu(hWnd);
                    HMENU hSubMenu = GetSubMenu(hMenu, 0);
                    ModifyMenuW(hSubMenu, IDM_RECORD, MF_BYCOMMAND | MF_STRING, IDM_RECORD, L"开始录音(&R)");
                    DrawMenuBar(hWnd);
                }
                else
                {
                    StartRecording();
                    // 更新菜单文本
                    HMENU hMenu = GetMenu(hWnd);
                    HMENU hSubMenu = GetSubMenu(hMenu, 0);
                    ModifyMenuW(hSubMenu, IDM_RECORD, MF_BYCOMMAND | MF_STRING, IDM_RECORD, L"停止录音(&S)");
                    DrawMenuBar(hWnd);
                }
                break;
            case IDM_PLAYBACK:
                Playback();
                break;
            case IDM_RESTART:
                Restart();
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_KEYDOWN:
        {
            if (g_isPlayingBack) break;
            
            TCHAR keyChar = (TCHAR)wParam;
            int keyIndex = FindKeyByChar(keyChar);
            if (keyIndex != -1 && !g_pianoKeys[keyIndex].isPressed)
            {
                g_pianoKeys[keyIndex].isPressed = TRUE;
                PlayNote(keyIndex);
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        break;
    case WM_KEYUP:
        {
            TCHAR keyChar = (TCHAR)wParam;
            int keyIndex = FindKeyByChar(keyChar);
            if (keyIndex != -1)
            {
                g_pianoKeys[keyIndex].isPressed = FALSE;
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        break;
    case WM_LBUTTONDOWN:
        {
            if (g_isPlayingBack) break;
            
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            int keyIndex = FindKeyByPoint(x, y);
            if (keyIndex != -1 && !g_pianoKeys[keyIndex].isPressed)
            {
                g_pianoKeys[keyIndex].isPressed = TRUE;
                PlayNote(keyIndex);
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        break;
    case WM_LBUTTONUP:
        {
            for (size_t i = 0; i < g_pianoKeys.size(); i++)
            {
                if (g_pianoKeys[i].isPressed)
                {
                    g_pianoKeys[i].isPressed = FALSE;
                }
            }
            InvalidateRect(hWnd, NULL, FALSE);
        }
        break;
    case WM_MOUSEMOVE:
        {
            if (wParam & MK_LBUTTON)
            {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);
                int keyIndex = FindKeyByPoint(x, y);
                
                // 检查是否有新的按键被按下
                for (size_t i = 0; i < g_pianoKeys.size(); i++)
                {
                    if ((int)i == keyIndex)
                    {
                        if (!g_pianoKeys[i].isPressed && !g_isPlayingBack)
                        {
                            g_pianoKeys[i].isPressed = TRUE;
                            PlayNote((int)i);
                        }
                    }
                    else
                    {
                        g_pianoKeys[i].isPressed = FALSE;
                    }
                }
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // 绘制电子琴按键
            DrawPianoKeys(hdc, hWnd);
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_SIZE:
        {
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// “关于”框的消息处理程序。
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

// 初始化电子琴按键
void InitPianoKeys()
{
    // 定义按键 "asdfghjkl;'" 对应的频率（C大调音阶）
    // C4=261.63, D4=293.66, E4=329.63, F4=349.23, G4=392.00, A4=440.00, B4=493.88
    // C5=523.25, D5=587.33, E5=659.25, F5=698.46
    g_pianoKeys = {
        { _T('a'), 262, {0, 0, 0, 0}, FALSE, 0 },   // C4
        { _T('s'), 294, {0, 0, 0, 0}, FALSE, 1 },   // D4
        { _T('d'), 330, {0, 0, 0, 0}, FALSE, 2 },   // E4
        { _T('f'), 349, {0, 0, 0, 0}, FALSE, 3 },   // F4
        { _T('g'), 392, {0, 0, 0, 0}, FALSE, 4 },   // G4
        { _T('h'), 440, {0, 0, 0, 0}, FALSE, 5 },   // A4
        { _T('j'), 494, {0, 0, 0, 0}, FALSE, 6 },   // B4
        { _T('k'), 523, {0, 0, 0, 0}, FALSE, 7 },   // C5
        { _T('l'), 587, {0, 0, 0, 0}, FALSE, 8 },   // D5
        { _T(';'), 659, {0, 0, 0, 0}, FALSE, 9 },   // E5
        { _T('\''), 698, {0, 0, 0, 0}, FALSE, 10 }  // F5
    };
}

// 绘制电子琴按键
void DrawPianoKeys(HDC hdc, HWND hWnd)
{
    RECT clientRect;
    GetClientRect(hWnd, &clientRect);
    
    int keyCount = (int)g_pianoKeys.size();
    int keyWidth = (clientRect.right - clientRect.left) / (keyCount + 2); // 留一些边距
    int keyHeight = (clientRect.bottom - clientRect.top) - 100; // 底部留空间显示状态
    int startX = (clientRect.right - clientRect.left - keyCount * keyWidth) / 2;
    int startY = 50;
    
    // 创建画笔和画刷
    HPEN hBlackPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
    HPEN hGrayPen = CreatePen(PS_SOLID, 1, RGB(128, 128, 128));
    HBRUSH hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH hYellowBrush = CreateSolidBrush(RGB(255, 255, 0));
    HBRUSH hLightGrayBrush = CreateSolidBrush(RGB(211, 211, 211));
    
    HFONT hFont = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Arial"));
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetBkMode(hdc, TRANSPARENT);
    
    // 绘制每个按键
    for (int i = 0; i < keyCount; i++)
    {
        g_pianoKeys[i].rect.left = startX + i * keyWidth;
        g_pianoKeys[i].rect.top = startY;
        g_pianoKeys[i].rect.right = startX + (i + 1) * keyWidth - 2;
        g_pianoKeys[i].rect.bottom = startY + keyHeight;
        
        // 选择画刷和画笔
        HBRUSH hBrush;
        HPEN hPen;
        
        if (g_pianoKeys[i].isPressed)
        {
            hBrush = hYellowBrush;
            hPen = hBlackPen;
        }
        else
        {
            hBrush = hWhiteBrush;
            hPen = hGrayPen;
        }
        
        // 绘制按键背景
        SelectObject(hdc, hBrush);
        SelectObject(hdc, hPen);
        Rectangle(hdc, g_pianoKeys[i].rect.left, g_pianoKeys[i].rect.top,
            g_pianoKeys[i].rect.right, g_pianoKeys[i].rect.bottom);
        
        // 绘制按键字符
        TCHAR keyText[2] = { g_pianoKeys[i].keyChar, _T('\0') };
        RECT textRect = g_pianoKeys[i].rect;
        textRect.top = textRect.bottom - 60;
        
        // 调整字符显示（对于分号和引号）
        if (g_pianoKeys[i].keyChar == _T(';'))
        {
            keyText[0] = _T(';');
        }
        else if (g_pianoKeys[i].keyChar == _T('\''))
        {
            keyText[0] = _T('\'');
        }
        
        // 转换为大写显示
        if (g_pianoKeys[i].keyChar >= _T('a') && g_pianoKeys[i].keyChar <= _T('z'))
        {
            keyText[0] = g_pianoKeys[i].keyChar - _T('a') + _T('A');
        }
        
        SetTextColor(hdc, RGB(0, 0, 0));
        DrawTextW(hdc, keyText, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        
        // 绘制频率
        TCHAR freqText[16];
        _stprintf_s(freqText, _T("%d Hz"), g_pianoKeys[i].frequency);
        textRect.top = textRect.bottom - 30;
        HFONT hSmallFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Arial"));
        SelectObject(hdc, hSmallFont);
        DrawTextW(hdc, freqText, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DeleteObject(hSmallFont);
        SelectObject(hdc, hFont);
    }
    
    // 绘制状态信息
    RECT statusRect;
    statusRect.left = 20;
    statusRect.top = startY + keyHeight + 20;
    statusRect.right = clientRect.right - 20;
    statusRect.bottom = clientRect.bottom - 20;
    
    TCHAR statusText[256];
    if (g_isRecording)
    {
        _stprintf_s(statusText, _T("正在录音... 已录制 %d 个音符"), (int)g_recordedNotes.size());
        SetTextColor(hdc, RGB(255, 0, 0));
    }
    else if (g_isPlayingBack)
    {
        _stprintf_s(statusText, _T("正在回放..."));
        SetTextColor(hdc, RGB(0, 128, 0));
    }
    else if (g_recordedNotes.size() > 0)
    {
        _stprintf_s(statusText, _T("已录制 %d 个音符。按键盘或点击按键演奏，使用菜单进行录音、回放或重新开始。"), 
            (int)g_recordedNotes.size());
        SetTextColor(hdc, RGB(0, 0, 0));
    }
    else
    {
        _tcscpy_s(statusText, _T("按键盘或点击按键演奏，使用菜单进行录音、回放或重新开始。"));
        SetTextColor(hdc, RGB(0, 0, 0));
    }
    
    HFONT hStatusFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Arial"));
    SelectObject(hdc, hStatusFont);
    DrawTextW(hdc, statusText, -1, &statusRect, DT_LEFT | DT_TOP | DT_WORDBREAK);
    
    // 清理
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
    DeleteObject(hStatusFont);
    DeleteObject(hBlackPen);
    DeleteObject(hGrayPen);
    DeleteObject(hWhiteBrush);
    DeleteObject(hYellowBrush);
    DeleteObject(hLightGrayBrush);
}

// 根据字符查找按键索引
int FindKeyByChar(TCHAR keyChar)
{
    // 转换为小写进行比较
    TCHAR lowerChar = keyChar;
    if (lowerChar >= _T('A') && lowerChar <= _T('Z'))
    {
        lowerChar = lowerChar - _T('A') + _T('a');
    }
    
    for (size_t i = 0; i < g_pianoKeys.size(); i++)
    {
        if (g_pianoKeys[i].keyChar == lowerChar)
        {
            return (int)i;
        }
    }
    return -1;
}

// 根据坐标查找按键索引
int FindKeyByPoint(int x, int y)
{
    for (size_t i = 0; i < g_pianoKeys.size(); i++)
    {
        if (x >= g_pianoKeys[i].rect.left && x <= g_pianoKeys[i].rect.right &&
            y >= g_pianoKeys[i].rect.top && y <= g_pianoKeys[i].rect.bottom)
        {
            return (int)i;
        }
    }
    return -1;
}

// 播放音符
void PlayNote(int keyIndex)
{
    if (keyIndex < 0 || keyIndex >= (int)g_pianoKeys.size()) return;
    
    int frequency = g_pianoKeys[keyIndex].frequency;
    int duration = 300; // 音符持续时间（毫秒）
    
    // 使用Beep函数播放声音
    Beep(frequency, duration);
    
    // 录音
    if (g_isRecording)
    {
        DWORD currentTime = GetCurrentTimeMs();
        g_recordedNotes.push_back(std::make_pair(keyIndex, currentTime - g_recordStartTime));
    }
}

// 开始录音
void StartRecording()
{
    g_isRecording = TRUE;
    g_recordStartTime = GetCurrentTimeMs();
    g_recordedNotes.clear();
    
    if (g_hWndMain)
    {
        InvalidateRect(g_hWndMain, NULL, FALSE);
    }
}

// 停止录音
void StopRecording()
{
    g_isRecording = FALSE;
    
    if (g_hWndMain)
    {
        InvalidateRect(g_hWndMain, NULL, FALSE);
    }
}

// 回放线程
DWORD WINAPI PlaybackThread(LPVOID lpParam)
{
    if (g_recordedNotes.empty()) return 0;
    
    g_isPlayingBack = TRUE;
    
    // 按时间排序
    std::vector<std::pair<int, DWORD>> sortedNotes = g_recordedNotes;
    std::sort(sortedNotes.begin(), sortedNotes.end(), 
        [](const std::pair<int, DWORD>& a, const std::pair<int, DWORD>& b) {
            return a.second < b.second;
        });
    
    DWORD startTime = GetCurrentTimeMs();
    size_t currentNoteIndex = 0;
    
    while (currentNoteIndex < sortedNotes.size() && g_isPlayingBack)
    {
        DWORD currentTime = GetCurrentTimeMs() - startTime;
        
        // 检查是否需要播放下一个音符
        while (currentNoteIndex < sortedNotes.size() && 
               sortedNotes[currentNoteIndex].second <= currentTime)
        {
            int keyIndex = sortedNotes[currentNoteIndex].first;
            
            // 更新界面显示
            if (g_hWndMain)
            {
                // 先重置所有按键
                for (size_t i = 0; i < g_pianoKeys.size(); i++)
                {
                    g_pianoKeys[i].isPressed = FALSE;
                }
                // 高亮当前按键
                g_pianoKeys[keyIndex].isPressed = TRUE;
                InvalidateRect(g_hWndMain, NULL, FALSE);
            }
            
            // 播放音符
            int frequency = g_pianoKeys[keyIndex].frequency;
            Beep(frequency, 100);
            
            currentNoteIndex++;
        }
        
        // 短暂休眠
        Sleep(10);
    }
    
    // 重置所有按键状态
    for (size_t i = 0; i < g_pianoKeys.size(); i++)
    {
        g_pianoKeys[i].isPressed = FALSE;
    }
    
    g_isPlayingBack = FALSE;
    
    if (g_hWndMain)
    {
        InvalidateRect(g_hWndMain, NULL, FALSE);
    }
    
    return 0;
}

// 回放
void Playback()
{
    if (g_recordedNotes.empty())
    {
        MessageBoxW(g_hWndMain, _T("没有录制的音符可以回放！"), _T("提示"), MB_OK | MB_ICONINFORMATION);
        return;
    }
    
    if (g_isPlayingBack)
    {
        return;
    }
    
    // 创建回放线程
    HANDLE hThread = CreateThread(NULL, 0, PlaybackThread, NULL, 0, NULL);
    if (hThread)
    {
        CloseHandle(hThread);
    }
}

// 重新开始
void Restart()
{
    g_recordedNotes.clear();
    g_isRecording = FALSE;
    g_isPlayingBack = FALSE;
    
    // 重置所有按键状态
    for (size_t i = 0; i < g_pianoKeys.size(); i++)
    {
        g_pianoKeys[i].isPressed = FALSE;
    }
    
    // 更新菜单
    if (g_hWndMain)
    {
        HMENU hMenu = GetMenu(g_hWndMain);
        HMENU hSubMenu = GetSubMenu(hMenu, 0);
        ModifyMenuW(hSubMenu, IDM_RECORD, MF_BYCOMMAND | MF_STRING, IDM_RECORD, L"开始录音(&R)");
        DrawMenuBar(g_hWndMain);
        InvalidateRect(g_hWndMain, NULL, FALSE);
    }
}

// 获取当前时间（毫秒）
DWORD GetCurrentTimeMs()
{
    return GetTickCount();
}
