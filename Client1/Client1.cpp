// Client1.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Client1.h"
#include <windows.h>
#include <winspool.h>

#define MAX_LOADSTRING 100

// Global Variables:

// client includes and variables
static HWND hwndEdit;
static HANDLE hMapFile;
LPVOID pBuf;
//char mess[2048];
//char* m_mess = mess;
char szBuf[512];
#include <stdio.h>
LRESULT cbWritten;

HANDLE hMutex = OpenMutex(SYNCHRONIZE, FALSE, "Global\\Lab6MappingMutex");
HANDLE hEvent = OpenEvent(EVENT_MODIFY_STATE, FALSE, "Global\\Lab6MappingEvent");

HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_CLIENT1, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_CLIENT1));

    MSG msg;

    // Main message loop:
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
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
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
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_CLIENT1));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_CLIENT1);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      750, 150,
      430, 275,
      nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        hwndEdit = CreateWindowExW(
            0, L"EDIT", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL,
            10, 10, 400, 200,
            hWnd, nullptr, hInst, nullptr);
        break;
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case ID_FILEMAPPING_SEND:
                // формування повідомлення для відправлення
                cbWritten = SendMessageA(hwndEdit, WM_GETTEXTLENGTH, 0, 0) + 1;
                SendMessageA(hwndEdit, WM_GETTEXT, (WPARAM)cbWritten, (LPARAM)szBuf);
                // підготовка проекції
                hMapFile = OpenFileMapping(FILE_MAP_ALL_ACCESS, FALSE, "Lab6FileMapping");
                if (hMapFile == NULL || hMapFile == INVALID_HANDLE_VALUE)
                {
                    MessageBox(hWnd, "Неможливо відкрити відображений у пам'яті об'єкт", "Map", MB_OK);
                    break;
                }
                pBuf = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 512);
                if (pBuf == NULL)
                {
                    MessageBox(hWnd, "Подання проектованого файлу неможливе", "Map", MB_OK);
                    break;
                }
                // Вхід у критичну ділянку
                    // Захоплення м'ютекса
                WaitForSingleObject(hMutex, INFINITE);
                // безпосередня проекція
                CopyMemory((PVOID)pBuf, szBuf, sizeof(szBuf));
                    // Звільнення м'ютекса
                ReleaseMutex(hMutex);
                // Вихід з критичної ділянки
                // Сигнал серверу
                SetEvent(hEvent);
                UnmapViewOfFile(pBuf);
                CloseHandle(hMapFile);
                MessageBox(hWnd, "Дані надіслано успішно!", "Info", MB_OK);
                break;
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // TODO: Add any drawing code that uses hdc here...

            // Роздільна здатність екрана
            int screenW = GetSystemMetrics(SM_CXSCREEN);
            int screenH = GetSystemMetrics(SM_CYSCREEN);

            // Наявність принтера
            DWORD needed = 0, returned = 0;
            const char* printerStr = "";

            EnumPrinters(PRINTER_ENUM_LOCAL, NULL, 1, NULL, 0, &needed, &returned);

            if (!needed) {
                printerStr = "не наявний";
            }
            else {
                BYTE* buffer = new BYTE[needed];
                if (EnumPrinters(PRINTER_ENUM_LOCAL, NULL, 1, buffer, needed, &needed, &returned)) {
                    printerStr = (returned > 0) ? "наявний" : "не наявний";
                }
                delete[] buffer;
            }
            
            // Глибина кольору
            HDC hdcDepth = GetDC(hWnd);
            int colorDepth = GetDeviceCaps(hdcDepth, BITSPIXEL);
            ReleaseDC(hWnd, hdcDepth);

            wsprintf(szBuf, "Дані Клієнта №1:\r\n"
                "Роздільна здатність екрана: %d x %d\r\n"
                "Наявність принтера: %s\r\n"
                "Глибина кольору: %d біт(и)",
                screenW, screenH,
                printerStr,
                colorDepth
            );
            
            SendMessage(hwndEdit, WM_SETTEXT, 0, (LPARAM)szBuf);
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_DESTROY:
        CloseHandle(hEvent);
        CloseHandle(hMutex);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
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
