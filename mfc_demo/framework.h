// header.h: 标准系统包含文件的包含文件，
// 或特定于项目的包含文件
//

#pragma once

#include "targetver.h"
#define WIN32_LEAN_AND_MEAN             // 从 Windows 头文件中排除极少使用的内容
// Windows 头文件
#include <windows.h>
#include <mmsystem.h>
// C 运行时头文件
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <vector>
#include <map>
#include <algorithm>
#include <cmath>

// 多媒体库
#pragma comment(lib, "winmm.lib")

// 音频播放参数
#define SAMPLE_RATE 44100
#define BITS_PER_SAMPLE 16
#define CHANNELS 1

// 录制的音符信息
struct RecordedNote {
    int keyIndex;
    DWORD startTime;
    DWORD duration;
    RecordedNote() : keyIndex(-1), startTime(0), duration(0) {}
    RecordedNote(int idx, DWORD start, DWORD dur) : keyIndex(idx), startTime(start), duration(dur) {}
};
