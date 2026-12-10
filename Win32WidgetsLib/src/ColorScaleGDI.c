#include <Win32Widgets/ColorScaleGDI.h>
#include <Win32Widgets/CoordinateSystems.h>
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>

#define OUTPUT_DEBUG_INFO !NDEBUG
#define RETRIEVE_USER_DATA(hwnd) ((InternalColorScaleState *)GetWindowLongPtr(hwnd, GWLP_USERDATA))

// For GradientFill
#pragma comment(lib, "Msimg32")

typedef struct _ColorScalePart
{
    FLOAT indicator_location;
    BOOL  we_are_tracking_mouse;
} ColorScalePart;

typedef struct _GDIPart
{
    HDC       hdcMem;
    HBITMAP   offscreen_bitmap;
} GDIPart;

typedef struct _InternalColorScaleState
{
    ColorScalePart generic_model;
    GDIPart        window_model;
} InternalColorScaleState;

/** @name Static Global Variables
 *  @{
 */
const LPCWSTR ColorScaleGDIClassName = _TEXT("ColorScaleGDI");
/// @}

static void ConstructColorScalePart(ColorScalePart *object)
{
    assert(object);

    object->indicator_location = 0.0f;
    object->we_are_tracking_mouse = FALSE;
}

static void ConstructGDIPart(GDIPart *object, LPCREATESTRUCT create_struct, HWND hWnd)
{
    assert(object);

    {
        HDC hdc = GetDC(hWnd);
        HDC hdcMem = CreateCompatibleDC(hdc); // Use DeleteDC() on this for cleanup

        object->hdcMem = hdcMem;
        object->offscreen_bitmap = CreateCompatibleBitmap(hdc, create_struct->cx, create_struct->cy);

        // No need to erase the new bitmap.  That will be done when actually PAINTing.

        ReleaseDC(hWnd, hdc);
    }
}

static void DestructColorScalePart(ColorScalePart *object)
{
    assert(object);

    object->indicator_location = NAN;
    object->we_are_tracking_mouse = FALSE;
}

static void DestructGDIPart(GDIPart *object)
{
    assert(object);

    BOOL deleted;

    deleted = DeleteObject(object->offscreen_bitmap);
    object->offscreen_bitmap = 0;

    // What do we do if the offscreen_bitmap isn't deleted?

    deleted = DeleteDC(object->hdcMem);
    object->hdcMem = 0;

    // What do we do if the hdcMem isn't deleted?
}

static void ConstructInternalColorScaleState(InternalColorScaleState *object, HWND hWnd, LPCREATESTRUCT create_struct)
{
    assert(object);

    ConstructColorScalePart(&object->generic_model);
    ConstructGDIPart(&object->window_model, create_struct, hWnd);
}

static void DestructInternalColorScaleState(InternalColorScaleState *object)
{
    assert(object);

    DestructColorScalePart(&object->generic_model);
    DestructGDIPart(&object->window_model);
}

static InternalColorScaleState *NewInternalColorScaleState(HWND hWnd, LPCREATESTRUCT create_struct)
{
    InternalColorScaleState *internal_state = (InternalColorScaleState *)malloc( sizeof(InternalColorScaleState) );

    ConstructInternalColorScaleState(internal_state, hWnd, create_struct);
    return internal_state;
}

static void DeleteInternalColorScaleState(InternalColorScaleState *object)
{
    DestructInternalColorScaleState(object);
    free(object);
}

void InternalColorScaleState_SetSize(InternalColorScaleState *object, SIZE new_window_size, HWND hWnd)
{
    assert(object);

}

static void OnSize(HWND hWnd, UINT state, int width, int height)
{
#if OUTPUT_DEBUG_INFO
    // Debug printing the size change
    {
        _TCHAR buffer[64];

        _sntprintf_s(buffer,
                     _countof(buffer),
                     _TRUNCATE,
                     _TEXT("%s: WM_SIZE { Width: %d, Height: %d }\n"), ColorScaleGDIClassName, width, height);
        OutputDebugString(buffer);
    }
#endif
    InternalColorScaleState *pState = RETRIEVE_USER_DATA(hWnd);

    if ( pState )
    {
        InternalColorScaleState_SetSize(pState, (SIZE){ width, height }, hWnd);

        // We don't draw here.
        // We just change the size and then invalidate the window
        // to force a repaint.
        InvalidateRect(hWnd, NULL, TRUE);
    }
}

static void ColorScalePaint(HWND hWnd, LPPAINTSTRUCT lpPS, InternalColorScaleState *object)
{
    // PAINTing means that we just copy the offscreen image to the visible window.
    //
    // NOTE: The actual underlying image is generated elsewhere.

    assert(object);

    HBITMAP hbmOld = SelectObject(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

#if 0
    // Blt the changes to the screen DC
    BitBlt(lpPS->hdc,
           lpPS->rcPaint.left,
           lpPS->rcPaint.top,
           lpPS->rcPaint.right  - lpPS->rcPaint.left,
           lpPS->rcPaint.bottom - lpPS->rcPaint.top,
           object->window_model.hdcMem,
           0,
           0,
           SRCCOPY);
#endif

    // Done with off-screen bitmap and DC, so reselect the previous DC
    SelectObject(object->window_model.hdcMem, hbmOld);
}

static void OnPaint(HWND hWnd, InternalColorScaleState *object)
{
    PAINTSTRUCT ps;

    BeginPaint(hWnd, &ps);

    ColorScalePaint(hWnd, &ps, object);

    EndPaint(hWnd, &ps);
}

static void ColorScaleHandleMouseLButtonDown(HWND hWnd, int xPos, int yPos, InternalColorScaleState *object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = TRUE;
    SetCapture(hWnd); // We want to be sure to catch the LButtonUp event
    RECT    window_rect;

    GetClientRect(hWnd, &window_rect);

    POINT mouse_coords = { .x = xPos, .y = yPos };
}

static void ColorScaleHandleMouseLButtonUp(HWND hWnd, int xPos, int yPos, InternalColorScaleState *object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = FALSE;
    if ( GetCapture() == hWnd ) // If WE have captured the mouse, then release it
        ReleaseCapture();
}

static void ColorScaleHandleMouseMove(HWND hWnd, int xPos, int yPos, InternalColorScaleState *object)
{
    assert(object);

    // Implementation for handling mouse down event
    if ( object->generic_model.we_are_tracking_mouse )
    {
    }
}

static LRESULT CALLBACK ColorScaleWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch ( message )
    {
    case WM_CREATE:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_CREATE\n"), ColorScaleGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        // Store any widget state needed here (i.e. SetWindowLongPtr for user data) if necessary
        {
            InternalColorScaleState *object = NewInternalColorScaleState(hWnd, (LPCREATESTRUCT)lParam);

            SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)object);
        }
        break;
    case WM_DPICHANGED:
        {
#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_DPICHANGED\n"), ColorScaleGDIClassName);
                OutputDebugString(buffer);
            }
#endif
            // TODO: Handle DPI change if necessary. This may involve resizing the control and redrawing it to accommodate the new DPI settings.
            // https://learn.microsoft.com/cs-cz/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows?redirectedfrom=MSDN
        }
        break;
    case WM_SIZE:
        {
            int width = LOWORD(lParam);  // Macro to get the low-order word.
            int height = HIWORD(lParam); // Macro to get the high-order word.

            // Respond to the message:
            OnSize(hWnd, (UINT)wParam, width, height);
        }
        break;
    case WM_ERASEBKGND:
        return (LRESULT)1; // Say we handled it (will be handled in the WM_PAINT via Double-Buffering
        break;
    case WM_PAINT:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_PAINT\n"), ColorScaleGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            InternalColorScaleState *object = RETRIEVE_USER_DATA(hWnd);

            if ( object )
                OnPaint(hWnd, object);
        }
        break;
    case WM_MOUSEMOVE:
        {
            InternalColorScaleState *object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_MOUSEMOVE { X: %d, Y: %d, TrackingMouse: %d }\n"),
                             ColorScaleGDIClassName,
                             xPos,
                             yPos,
                             object->generic_model.we_are_tracking_mouse);
                OutputDebugString(buffer);
            }
#endif
            ColorScaleHandleMouseMove(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            InternalColorScaleState *object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONDOWN { X: %d, Y: %d }\n"),
                             ColorScaleGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ColorScaleHandleMouseLButtonDown(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONUP:
        {
            InternalColorScaleState *object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONUP { X: %d, Y: %d }\n"),
                             ColorScaleGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ColorScaleHandleMouseLButtonUp(hWnd, xPos, yPos, object);
        }
        break;
    case WM_ACTIVATE:
        {
            InternalColorScaleState *object = RETRIEVE_USER_DATA(hWnd);
            int state = GET_WM_ACTIVATE_STATE(wParam, lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR state_buffer[16];

                switch ( state )
                {
                case WA_ACTIVE:
                    _sntprintf_s(state_buffer,
                                 _countof(state_buffer),
                                 _TRUNCATE,
                                 _TEXT("WA_ACTIVE"));
                    break;
                case WA_CLICKACTIVE:
                    _sntprintf_s(state_buffer,
                                 _countof(state_buffer),
                                 _TRUNCATE,
                                 _TEXT("WA_CLICKACTIVE"));
                    break;
                case WA_INACTIVE:
                    _sntprintf_s(state_buffer,
                                 _countof(state_buffer),
                                 _TRUNCATE,
                                 _TEXT("WA_INACTIVE"));
                    break;
                default:
                    _sntprintf_s(state_buffer,
                                 _countof(state_buffer),
                                 _TRUNCATE,
                                 _TEXT("NOT DEFINED"));
                    break;
                }

                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_ACTIVATE { New State: %s }\n"),
                             ColorScaleGDIClassName,
                             state_buffer);
                OutputDebugString(buffer);
            }
#endif
            if ( (state == WA_INACTIVE) && object->generic_model.we_are_tracking_mouse )
                object->generic_model.we_are_tracking_mouse = FALSE;
        }
        break;
    case WM_DESTROY:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_DESTROY\n"), ColorScaleGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            InternalColorScaleState *object = (InternalColorScaleState *)GetWindowLongPtr(hWnd, GWLP_USERDATA);

            // It's OK to delete NULL, so we don't need to check if pState is NULL before deleting it.
            DeleteInternalColorScaleState(object);
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

ATOM ColorScaleGDIRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = { };

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = ColorScaleWndProc;
    wcex.hInstance = hInstance;
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszClassName = ColorScaleGDIClassName;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);

    return RegisterClassEx(&wcex);
}

BOOL ColorScaleGDIUnregisterClass(HINSTANCE hInstance)
{
    return UnregisterClass(ColorScaleGDIClassName, hInstance);
}
