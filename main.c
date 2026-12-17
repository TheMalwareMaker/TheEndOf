#include <windows.h>
#include <stdlib.h>
#include <time.h>
#include <mmeapi.h>

#define ID_TIMER_GDI 1
#define ID_TIMER_FASE 2

#define FASE_1 1
#define FASE_2 2

int g_faseAttuale = FASE_1;
int g_textX = 100;
int g_textY = 100;
int g_screenWidth = 800;
int g_screenHeight = 600;

// Gestione Audio Bytebeat
HWAVEOUT hWaveOut = NULL;
#define AUDIO_BUFFER_SIZE 240000 
unsigned char audioBuffer[AUDIO_BUFFER_SIZE];
WAVEHDR waveHeader;

// Genera l'audio in base alla fase corrente (8000Hz)
void GeneraBytebeat(int fase) {
    for (DWORD t = 0; t < AUDIO_BUFFER_SIZE; t++) {
        if (fase == FASE_1) {
            audioBuffer[t] = (unsigned char)(10 * (t >> 7 | t | t >> 6) + 4 * (t & t >> 13 | t >> 6));
        } else {
            audioBuffer[t] = (unsigned char)((t >> 2) * (t >> 5) | t >> 5);
        }
    }
}

void AvviaAudio(int fase) {
    WAVEFORMATEX wfx;
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = 8000;
    wfx.nAvgBytesPerSec = 8000;
    wfx.nBlockAlign = 1;
    wfx.wBitsPerSample = 8;
    wfx.cbSize = 0;

    if (waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
        GeneraBytebeat(fase);
        
        waveHeader.lpData = (LPSTR)audioBuffer;
        waveHeader.dwBufferLength = AUDIO_BUFFER_SIZE;
        waveHeader.dwBytesRecorded = 0;
        waveHeader.dwUser = 0;
        
        // CORREZIONE: I flag vanno in dwFlags, il conteggio in dwLoops
        if (fase == FASE_2) {
            waveHeader.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
            waveHeader.dwLoops = 999; 
        } else {
            waveHeader.dwFlags = 0;
            waveHeader.dwLoops = 0;
        }

        waveOutPrepareHeader(hWaveOut, &waveHeader, sizeof(WAVEHDR));
        waveOutWrite(hWaveOut, &waveHeader, sizeof(WAVEHDR));
    }
}

void FermaAudio() {
    if (hWaveOut) {
        waveOutReset(hWaveOut);
        waveOutUnprepareHeader(hWaveOut, &waveHeader, sizeof(WAVEHDR));
        waveOutClose(hWaveOut);
        hWaveOut = NULL;
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        srand((unsigned int)time(NULL));
        g_screenWidth = GetSystemMetrics(SM_CXSCREEN);
        g_screenHeight = GetSystemMetrics(SM_CYSCREEN);
        AvviaAudio(FASE_1);
        SetTimer(hwnd, ID_TIMER_GDI, 300, NULL); 
        SetTimer(hwnd, ID_TIMER_FASE, 10000, NULL); // 10 secondi per Fase 1
        return 0;
    }
    case WM_TIMER: {
        if (wParam == ID_TIMER_GDI) {
            if (g_faseAttuale == FASE_1) {
                g_textX = rand() % (g_screenWidth - 150);
                g_textY = rand() % (g_screenHeight - 50);
                InvalidateRect(hwnd, NULL, TRUE); 
            } else {
                InvalidateRect(hwnd, NULL, FALSE);
            }
        } else if (wParam == ID_TIMER_FASE) {
            g_faseAttuale = FASE_2;
            KillTimer(hwnd, ID_TIMER_FASE);
            FermaAudio();
            AvviaAudio(FASE_2);
            
            KillTimer(hwnd, ID_TIMER_GDI);
            SetTimer(hwnd, ID_TIMER_GDI, 10, NULL); // Velocizza lo screenmelt
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        
        if (g_faseAttuale == FASE_1) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 0, 0));
            HFONT hFont = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, "Arial");
            HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
            TextOut(hdc, g_textX, g_textY, "GDI", 3);
            SelectObject(hdc, hOldFont);
            DeleteObject(hFont);
        } else if (g_faseAttuale == FASE_2) {
            int x = rand() % g_screenWidth;
            int width = rand() % 40 + 20; 
            int offset_y = rand() % 6 + 2; 
            
            HDC hdcScreen = GetDC(NULL);
            if (hdcScreen) {
                BitBlt(hdc, x, offset_y, width, g_screenHeight - offset_y, hdcScreen, x, 0, SRCCOPY);
                ReleaseDC(NULL, hdcScreen);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(hwnd, ID_TIMER_GDI);
        KillTimer(hwnd, ID_TIMER_FASE);
        FermaAudio();
        PostQuitMessage(0);
        return 0;
        
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        }
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "GdiScreenmeltNoBlackClass";
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(1));
    
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST,
        CLASS_NAME, NULL, WS_POPUP,
        0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
        NULL, NULL, hInstance, NULL
    );

    SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    ShowWindow(hwnd, nCmdShow);

    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
