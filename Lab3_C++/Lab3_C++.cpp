// Lab3_C++.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Lab3_C++.h"
#include <atomic>
#include <vector>
#include <string>
#include <chrono>


#define MAX_LOADSTRING 100

// Global Variables:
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
    LoadStringW(hInstance, IDC_LAB3C, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_LAB3C));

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

    return (int)msg.wParam;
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

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_LAB3C));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_LAB3C);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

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
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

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

unsigned long long resultFactorial = 1;
double resultTaylor = 0;
int threadAmount = 1;
std::atomic<bool> forceStop = false;
POINT lineStart, lineEnd;
std::vector<std::wstring> leftText;
std::vector<std::wstring> rightText;
HANDLE hFactorialMutex;
HANDLE hTaylorMutex;
HANDLE hTaylorEvent;
bool isStarted = false;

// Input values
int factorial = 20;
double sinx = 2.3;
int maxTaylor = 16;

std::vector<HANDLE> factorialThreads;
std::vector<HANDLE> taylorThreads;
bool isDestroyed = false;

std::chrono::steady_clock::time_point startTime;

struct Thread_Data
{
    HWND hWnd;
    int start;
    int end;
    int id;
};

DWORD WINAPI factorialThreadFunc(LPVOID lpParam)
{
    Thread_Data* data = (Thread_Data*)lpParam;
    unsigned long long result = 1;
    for (int i = data->start; i <= data->end; i++)
    {
        if (forceStop.load()) break;
        result *= i;
        leftText[data->id] = L"Thread " + std::to_wstring(GetCurrentThreadId()) + L" calculations: " + std::to_wstring(result);
        InvalidateRect(data->hWnd, NULL, TRUE);
        Sleep(500);
    }

    WaitForSingleObject(hFactorialMutex, INFINITE);
    resultFactorial *= result;
    leftText[threadAmount] = L"Result: " + std::to_wstring(resultFactorial);
    InvalidateRect(data->hWnd, NULL, TRUE);
    Sleep(500);
    ReleaseMutex(hFactorialMutex);
    delete data;
    return 0;
}

double pow(double x, int n) {
    double r = 1.0;
    for (int i = 0; i < n; i++) r *= x;
    return r;
}

unsigned long long fact(int n) {
    unsigned long long r = 1;
    for (int i = 2; i <= n; i++) r *= i;
    return r;
}

DWORD WINAPI taylorThreadFunc(LPVOID lpParam) {

    Thread_Data* data = (Thread_Data*)lpParam;
    double sum = 0.0;

    for (int k = data->start; k <= data->end; k++) {
        if (forceStop.load()) break;
        int n = 2 * k + 1;

        double term = pow(sinx, n) / (double)fact(n);
        if (k % 2 == 1) term = -term;

        sum += term;

        rightText[data->id] = L"Thread " + std::to_wstring(GetCurrentThreadId()) + L" calculations: " + std::to_wstring(sum);

        InvalidateRect(data->hWnd, NULL, TRUE);
        Sleep(500);
    }

    WaitForSingleObject(hTaylorMutex, INFINITE);
    resultTaylor += sum;
    rightText[threadAmount] = L"Result: " + std::to_wstring(resultTaylor);
    InvalidateRect(data->hWnd, NULL, TRUE);
    Sleep(500);
    ReleaseMutex(hTaylorMutex);
    delete data;
    return 0;
}


DWORD WINAPI waitFactorialThreads(LPVOID lpParam)
{
    Thread_Data* data = (Thread_Data*)lpParam;
    WaitForMultipleObjects(threadAmount, factorialThreads.data(), TRUE, INFINITE);
    leftText.back() = L"Time (s): " + std::to_wstring((double)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - startTime).count() / 1000000);
    InvalidateRect(data->hWnd, NULL, TRUE);
    WaitForSingleObject(hTaylorEvent, INFINITE);
    for (int i = 0; i < threadAmount; i++) {
        CloseHandle(factorialThreads[i]);
    }
    if (isDestroyed)
    {
        CloseHandle(hFactorialMutex);
        CloseHandle(hTaylorMutex);
    }
    forceStop.store(false);
    isStarted = false;
    delete data;
    return 0;
}

DWORD WINAPI waitTaylorThreads(LPVOID lpParam)
{
    Thread_Data* data = (Thread_Data*)lpParam;
    WaitForMultipleObjects(threadAmount, taylorThreads.data(), TRUE, INFINITE);
    SetEvent(hTaylorEvent);
    rightText.back() = L"Time (s): " + std::to_wstring((double)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - startTime).count() / 1000000);
    InvalidateRect(data->hWnd, NULL, TRUE);
    for (int i = 0; i < threadAmount; i++) {
        CloseHandle(taylorThreads[i]);
    }
    delete data;
    return 0;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        leftText.resize(threadAmount);
        rightText.resize(threadAmount);

        for (int i = 0; i < threadAmount; i++)
        {
            leftText[i] = L"New thread";
            rightText[i] = L"New thread";
        }
        leftText.push_back(L"Result: 1");
        rightText.push_back(L"Result: 0");
        leftText.push_back(L"Time (s): 0");
        rightText.push_back(L"Time (s): 0");
        RECT windowRect;
        GetWindowRect(hWnd, &windowRect);
        lineStart.x = (windowRect.right - windowRect.left) / 2;
        lineEnd.x = lineStart.x;
        lineStart.y = 0;
        lineEnd.y = windowRect.bottom - windowRect.top;

        hFactorialMutex = CreateMutex(NULL, FALSE, NULL);
        if (hFactorialMutex == NULL) {
            DestroyWindow(hWnd);
        }
        hTaylorMutex = CreateMutex(NULL, FALSE, NULL);
        if (hTaylorMutex == NULL) {
            DestroyWindow(hWnd);
        }
        hTaylorEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (hTaylorEvent == NULL) {
            DestroyWindow(hWnd);
        }
        break;

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        // Parse the menu selections:
        switch (wmId)
        {
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        case ID_AMOUNT_ADD:
            if (isStarted) return 1;
            threadAmount++;
            leftText.insert(leftText.end() - 2, L"New thread");
            rightText.insert(rightText.end() - 2, L"New thread");
            InvalidateRect(hWnd, NULL, TRUE);
            break;
        case ID_AMOUNT_REMOVE:
            if (isStarted) return 1;
            if (threadAmount > 1)
            {
                threadAmount--;
                leftText.erase(leftText.end() - 3);
                rightText.erase(rightText.end() - 3);
                InvalidateRect(hWnd, NULL, TRUE);
            }
            break;
        case ID_THREADS_START:
        {
            if (isStarted) return 1;
            isStarted = true;
            resultFactorial = 1;
            resultTaylor = 0;
            leftText.back() = L"Time (s): 0";
            rightText.back() = L"Time (s): 0";
            leftText[threadAmount] = L"Result: 1";
            rightText[threadAmount] = L"Result: 0";
            factorialThreads.clear();
            taylorThreads.clear();

            startTime = std::chrono::steady_clock::now();
            ResetEvent(hTaylorEvent);

            for (int i = 0; i < threadAmount; i++)
            {
                Thread_Data* data = new Thread_Data;
                data->hWnd = hWnd;
                data->start = i * factorial / threadAmount + 1;
                data->end = (i + 1) * factorial / threadAmount;
                data->id = i;
                factorialThreads.push_back(CreateThread(NULL, 0, factorialThreadFunc, data, 0, NULL));

                Thread_Data* data2 = new Thread_Data;
                data2->hWnd = hWnd;
                data2->start = i * maxTaylor / threadAmount;
                data2->end = (i + 1) * maxTaylor / threadAmount - 1;
                data2->id = i;
                taylorThreads.push_back(CreateThread(NULL, 0, taylorThreadFunc, data2, 0, NULL));
            }

            Thread_Data* data3 = new Thread_Data;
            data3->hWnd = hWnd;
            CreateThread(NULL, 0, waitFactorialThreads, data3, 0, NULL);
            Thread_Data* data4 = new Thread_Data;
            data4->hWnd = hWnd;
            CreateThread(NULL, 0, waitTaylorThreads, data4, 0, NULL);
        }break;
        case ID_THREADS_STOP:
            if (!isStarted) return 1;
            forceStop.store(true);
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
        MoveToEx(hdc, lineStart.x, lineStart.y, NULL);

        LineTo(hdc, lineEnd.x, lineEnd.y);

        int lineHeight = 20;

        for (int i = 0; i < leftText.size(); i++)
        {
            TextOutW(hdc, 10, 10 + i * lineHeight, leftText[i].c_str(), leftText[i].size());
        }

        for (int i = 0; i < rightText.size(); i++)
        {
            TextOutW(hdc, lineStart.x + 10, 10 + i * lineHeight, rightText[i].c_str(), rightText[i].size());
        }
        EndPaint(hWnd, &ps);
    }
    break;
    case WM_DESTROY:
        if (isStarted)
        {
            forceStop.store(true);
            isDestroyed = true;
        }
        else
        {
            CloseHandle(hFactorialMutex);
            CloseHandle(hTaylorMutex);
        }
        PostQuitMessage(0);
        break;
    case WM_SIZE:
    {
        UINT width = LOWORD(lParam);
        UINT height = HIWORD(lParam);
        lineStart.x = width / 2;
        lineEnd.x = lineStart.x;
        lineStart.y = 0;
        lineEnd.y = height;
        break;
    }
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