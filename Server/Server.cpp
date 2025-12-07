// Server.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Server.h"
#include <windows.h>

#define MAX_LOADSTRING 100

// Global Variables:

// server includes and variables
static HWND hwndEdit;
static HANDLE hMapFile;
LPVOID pBuf;
char mess[2048];
char* m_mess = mess;
char szBuf[512];
#include <stdio.h>

HANDLE hMutex = CreateMutex(NULL, FALSE, "Global\\Lab6MappingMutex");
HANDLE hEvent = CreateEvent(NULL, FALSE, FALSE, "Global\\Lab6MappingEvent");
HANDLE hStopEvent = CreateEvent(NULL, TRUE, FALSE, "Global\\Lab6StopEvent");
HANDLE hLoopStopEvent = CreateEvent(NULL, TRUE, FALSE, "LoopStoppedEvent");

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
    LoadStringW(hInstance, IDC_SERVER, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_SERVER));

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
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_SERVER));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_SERVER);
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
      320, 150,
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

void ReadMappingFile(HWND hWnd)
{
    pBuf = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (pBuf == NULL) {
        MessageBox(hWnd, "Подання проектованого файлу неможливе", "Map", MB_OK);
        return;
    }
    sprintf_s(mess, "%s\r\n%s\r\n", m_mess, (LPCSTR)pBuf);
    SendMessage(hwndEdit, WM_SETTEXT, 0, (LPARAM)m_mess);
    UnmapViewOfFile(pBuf);
}

DWORD WINAPI EventThread(LPVOID lpParam)
{
    HWND hWnd = (HWND)lpParam;
    HANDLE hEvent = OpenEvent(SYNCHRONIZE, FALSE, "Global\\Lab6MappingEvent");
    HANDLE hStopEvent = OpenEvent(SYNCHRONIZE, FALSE, "Global\\Lab6StopEvent");
    HANDLE hLoopStopEvent = OpenEvent(SYNCHRONIZE, FALSE, "LoopStoppedEvent");

    HANDLE hEvents[2] = { hEvent, hStopEvent };
    if (!hEvent) return 0;
    if (!hStopEvent) {
        CloseHandle(hEvent);
        return 0;
    }
    if (!hLoopStopEvent) {
        CloseHandle(hEvent);
        CloseHandle(hStopEvent);
        return 0;
    }

    while (true) 
    {
        DWORD dwWait = WaitForMultipleObjects(2, hEvents, FALSE, INFINITE);
        if (dwWait == WAIT_OBJECT_0) {
            PostMessage(hWnd, WM_COMMAND, ID_FILEMAPPING_READ, 0);
        }
        else if (dwWait == WAIT_OBJECT_0 + 1) {
            SetEvent(hLoopStopEvent);
            break;
        }
    }

    CloseHandle(hEvent);
    CloseHandle(hStopEvent);
    CloseHandle(hLoopStopEvent);
    return 0;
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
        CreateThread(NULL, 0, EventThread, hWnd, 0, NULL);
        break;
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case ID_FILEMAPPING_START:
                // Створення та перевірка на створення відображення в пам’яті об’єкт
                hMapFile = CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 512, "Lab6FileMapping");
                if (hMapFile == NULL || hMapFile == INVALID_HANDLE_VALUE)
                {
                    MessageBox(hWnd, "Неможливо відкрити відображений у пам'яті об'єкт", "Map", MB_OK);
                    break;
                }
                sprintf_s(mess, "Сервер FileMapping запущено\r\n");
                SendMessage(hwndEdit, WM_SETTEXT, 0, (LPARAM)m_mess);
                break;
            case ID_FILEMAPPING_STOP:
                CloseHandle(hMapFile);
                sprintf_s(mess, "Сервер FileMapping зупинено\r\n");
                SendMessage(hwndEdit, WM_SETTEXT, 0, (LPARAM)m_mess);
                break;
            case ID_FILEMAPPING_READ:
                ReadMappingFile(hWnd);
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
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_DESTROY:
        SetEvent(hStopEvent);
        WaitForSingleObject(hLoopStopEvent, 5000);

        CloseHandle(hStopEvent);
        CloseHandle(hLoopStopEvent);
        CloseHandle(hMutex);
        CloseHandle(hEvent);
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
