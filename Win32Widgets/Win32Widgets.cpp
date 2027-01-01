// Win32Widgets.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include <Win32Widgets/ColorHexagonGDI.h>
#include <Win32Widgets/ColorSliderGDI.h>
#include <Win32Widgets/ThumbWheelGDI.h>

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

HWND hColorHexagonWnd = nullptr;
HWND hColorScaleHueWnd = nullptr;
HWND hColorScaleSaturationWnd = nullptr;
HWND hColorScaleValueWnd = nullptr;
HWND hThumbWheelWnd = nullptr;
INT  hThumbWheelHeight = 20;
INT  hColorScaleHeight = 25;
INT  VerticalMargin = 10;
INT  OuterMargin = 10;

PColorSliderSamples HueScaleSamples;
PColorSliderSamples SaturationScaleSamples;
PColorSliderSamples ValueScaleSamples;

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
    LoadStringW(hInstance, IDC_WIN32WIDGETS, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);
    ColorHexagonGDIRegisterClass(hInstance);
    ColorSliderGDIRegisterClass(hInstance);
    ThumbWheelGDIRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_WIN32WIDGETS));

    MSG msg;

    //ColorHexagonGDISetColor( hColorHexagonWnd, UnitRGBTripleToUnitHSVTriple( { .red = 1.0f, .green = 0.0f, .blue = 1.0f } ));
    //ColorHexagonGDISetColor( hColorHexagonWnd, UnitRGBTripleToUnitHSVTriple( { .red = 0.5f, .green = 0.5f, .blue = 0.5f } ));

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
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_WIN32WIDGETS));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = GetSysColorBrush(COLOR_WINDOW);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_WIN32WIDGETS);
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

   HWND hWnd = CreateWindow(szWindowClass,
                            szTitle,
                            WS_OVERLAPPEDWINDOW,
                            0,
                            0,
                            370,
                            650,
                            nullptr,
                            nullptr,
                            hInstance,
                            nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   // Create the ColorHexagon window
   {
       PColorSliderSamples samples = ColorSliderGDINewSamples_2Color(UNITRGB_WHITE, UNITRGB_RED);

       HWND hColorHexagonWnd = CreateWindow(
                                   ColorHexagonGDIClassName,
                                   _TEXT("Color Hexagon"),
                                   WS_CHILD | WS_VISIBLE,
                                   OuterMargin,
                                   OuterMargin,
                                   300,
                                   300,
                                   hWnd,
                                   nullptr,
                                   hInstance,
                                   samples);
       
       if ( !hColorHexagonWnd )
           return FALSE;
       
       ShowWindow(hColorHexagonWnd, nCmdShow);
       UpdateWindow(hColorHexagonWnd);
       ::hColorHexagonWnd = hColorHexagonWnd;
   }
   UNITHSVTRIPLE hsv_color = ColorHexagonGDIGetColor(hColorHexagonWnd);

   // Create the ColorScale window for the Hue
   {
       HueScaleSamples = ColorSliderGDINewSamples_HueValues();

       hColorScaleHueWnd = CreateWindowEx(
                                   WS_EX_CLIENTEDGE,
                                   ColorSliderGDIClassName,
                                   _TEXT("Hue Color Scale"),
                                   WS_CHILD | WS_VISIBLE,
                                   OuterMargin,
                                   OuterMargin + 310 + VerticalMargin,
                                   300,
                                   hColorScaleHeight,
                                   hWnd,
                                   nullptr,
                                   hInstance,
                                   HueScaleSamples);

       ColorSliderGDISetSliderValue(hColorScaleHueWnd, hsv_color.hue, FALSE);

       if ( !hColorScaleHueWnd )
           return FALSE;

       ShowWindow(hColorScaleHueWnd, nCmdShow);
       UpdateWindow(hColorScaleHueWnd);
   }

   // Create the ColorScale window for the Saturation
   {
       SaturationScaleSamples = ColorSliderGDINewSamples_2Color(UNITRGB_WHITE, UNITRGB_RED);

       hColorScaleSaturationWnd = CreateWindowEx(
                                   WS_EX_CLIENTEDGE,
                                   ColorSliderGDIClassName,
                                   _TEXT("Saturation Color Scale"),
                                   WS_CHILD | WS_VISIBLE,
                                   OuterMargin,
                                   OuterMargin + 310 + VerticalMargin + hColorScaleHeight + VerticalMargin,
                                   300,
                                   hColorScaleHeight,
                                   hWnd,
                                   nullptr,
                                   hInstance,
                                   SaturationScaleSamples);

        ColorSliderGDISetSliderValue(hColorScaleSaturationWnd, hsv_color.saturation, FALSE);

       if ( !hColorScaleSaturationWnd )
           return FALSE;

       ShowWindow(hColorScaleSaturationWnd, nCmdShow);
       UpdateWindow(hColorScaleSaturationWnd);
   }

   // Create the ColorScale window for the Value
   {
       ValueScaleSamples = ColorSliderGDINewSamples_2Color(UNITRGB_BLACK, UNITRGB_WHITE);

       hColorScaleValueWnd = CreateWindowEx(
                                   WS_EX_CLIENTEDGE,
                                   ColorSliderGDIClassName,
                                   _TEXT("Value Color Scale"),
                                   WS_CHILD | WS_VISIBLE,
                                   OuterMargin,
                                   OuterMargin + 310 + VerticalMargin + hColorScaleHeight + VerticalMargin + hColorScaleHeight + VerticalMargin,
                                   300,
                                   hColorScaleHeight,
                                   hWnd,
                                   nullptr,
                                   hInstance,
                                   ValueScaleSamples);

        ColorSliderGDISetSliderValue(hColorScaleValueWnd, hsv_color.value, FALSE);

       if ( !hColorScaleValueWnd )
           return FALSE;

       ShowWindow(hColorScaleValueWnd, nCmdShow);
       UpdateWindow(hColorScaleValueWnd);
   }
   {
       hThumbWheelWnd = CreateWindowEx(
                                   WS_EX_CLIENTEDGE,
                                   ThumbWheelGDIClassName,
                                   _TEXT("Thumb Wheel"),
                                   WS_CHILD | WS_VISIBLE,
                                   OuterMargin,
                                   OuterMargin + 310 + VerticalMargin + hColorScaleHeight + VerticalMargin + hColorScaleHeight + VerticalMargin + hColorScaleHeight + VerticalMargin,
                                   80,
                                   hThumbWheelHeight,
                                   hWnd,
                                   nullptr,
                                   hInstance,
                                   nullptr);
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
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            BeginPaint(hWnd, &ps);
            // TODO: Add any drawing code here...
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_SIZE:
        {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);

            int hex_height = height - 3 * hColorScaleHeight - 4 * VerticalMargin - hThumbWheelHeight - 2 * OuterMargin;

            MoveWindow(
                hColorHexagonWnd,
                OuterMargin,
                OuterMargin,
                width - 2 * OuterMargin,
                hex_height,
                TRUE
            );
            MoveWindow(
                hColorScaleHueWnd,
                OuterMargin,
                hex_height + VerticalMargin + OuterMargin,
                width - 2 * OuterMargin,
                hColorScaleHeight,
                TRUE
            );
            MoveWindow(
                hColorScaleSaturationWnd,
                OuterMargin,
                hex_height + VerticalMargin + hColorScaleHeight + VerticalMargin + OuterMargin,
                width - 2 * OuterMargin,
                hColorScaleHeight,
                TRUE
            );
            MoveWindow(
                hColorScaleValueWnd,
                OuterMargin,
                hex_height + (3 * VerticalMargin) + (2 * hColorScaleHeight) + OuterMargin,
                width - 2 * OuterMargin,
                hColorScaleHeight,
                TRUE
            );
            MoveWindow(
                hThumbWheelWnd,
                OuterMargin,
                hex_height + (3 * VerticalMargin) + (3 * hColorScaleHeight) + OuterMargin,
                40,
                hThumbWheelHeight,
                TRUE
            );
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_NOTIFY:
        {
            LPNMHDR callback_data = (LPNMHDR)lParam;

            if ( callback_data->code == CSM_VALUECHANGED )
            {
                // One of the ColorScales changed value
                UNITHSVTRIPLE hsv_color = ColorHexagonGDIGetColor(hColorHexagonWnd);

                if ( callback_data->hwndFrom == hColorScaleHueWnd )
                {
                    hsv_color.hue = ColorSliderGDIGetSliderValue(hColorScaleHueWnd);
                }
                else if ( callback_data->hwndFrom == hColorScaleSaturationWnd )
                {
                    hsv_color.saturation = ColorSliderGDIGetSliderValue(hColorScaleSaturationWnd);
                }
                else if ( callback_data->hwndFrom == hColorScaleValueWnd )
                {
                    hsv_color.value = ColorSliderGDIGetSliderValue(hColorScaleValueWnd);
                }
                ColorHexagonGDISetColor(hColorHexagonWnd, hsv_color, FALSE);
            }
            else if ( callback_data->code == CHM_VALUECHANGED )
            {
                // The ColorHexagon changed value
                UNITHSVTRIPLE hsv_color = ColorHexagonGDIGetColor(hColorHexagonWnd);
                UNITHSVTRIPLE hsv_updated = { .hue = hsv_color.hue, .saturation = 1.0f, .value = 1.0f };
                UNITRGBTRIPLE rgb = UnitHSVTripleToUnitRGBTriple(hsv_updated);

                // First, update the colors of the ColorScale widgets...
                {
                    {
                        // Saturation
                        SaturationScaleSamples->sample[1].color = rgb;
                        ColorSliderGDIUpdateSampleColors(hColorScaleSaturationWnd, SaturationScaleSamples);
                    }
                    {
                        // Value
                        ValueScaleSamples->sample[1].color = rgb;
                        ColorSliderGDIUpdateSampleColors(hColorScaleValueWnd, ValueScaleSamples);
                    }
                }

                ColorSliderGDISetSliderValue(hColorScaleHueWnd, hsv_color.hue, FALSE);
                ColorSliderGDISetSliderValue(hColorScaleSaturationWnd, hsv_color.saturation, FALSE);
                ColorSliderGDISetSliderValue(hColorScaleValueWnd, hsv_color.value, FALSE);
            }
        }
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
