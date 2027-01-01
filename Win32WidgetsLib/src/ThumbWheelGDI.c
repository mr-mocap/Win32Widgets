#include <Win32Widgets/ThumbWheelGDI.h>
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

/** @file **/

#define OUTPUT_DEBUG_INFO !NDEBUG
#define RETRIEVE_USER_DATA(hwnd) ((PInternalThumbWheelState)GetWindowLongPtr(hwnd, GWLP_USERDATA))

#define WIDGET_MIN_WIDTH  40
#define WIDGET_MIN_HEIGHT 10

/** @name Internal Structures
 *  @{
 */

typedef struct _ThumbWheelPart
{
    BOOL we_are_tracking_mouse;
} ThumbWheelPart, *PThumbWheelPart;

typedef struct _GDIPart
{
    HDC       hdcMem;
    HBITMAP   offscreen_bitmap;
    HBRUSH    background_brush;
} GDIPart, *PGDIPart;

typedef struct _InternalThumbWheelState
{
    ThumbWheelPart generic_model;
    GDIPart        window_model;
} InternalThumbWheelState, *PInternalThumbWheelState;

/// @}

// Function Declarations
void ThumbWheelGDIRenderToOffscreen(HWND , PInternalThumbWheelState);

/** @name Static Global Variables
 *
 * @{
 */
const LPCWSTR ThumbWheelGDIClassName = _TEXT("ThumbWheelGDI");

/// @}

static void ConstructThumbWheelPart(PThumbWheelPart object)
{
    assert(object);
    
    object->we_are_tracking_mouse = FALSE;
}

static void ConstructGDIPart(PGDIPart object, LPCREATESTRUCT create_struct, HWND hWnd)
{
    assert(object);

    {
        HDC hdc    = GetDC(hWnd);
        HDC hdcMem = CreateCompatibleDC(hdc); // Use DeleteDC() on this for cleanup

        object->hdcMem = hdcMem;
        object->offscreen_bitmap = CreateCompatibleBitmap(hdc, create_struct->cx, create_struct->cy);

        // No need to erase the new bitmap.  That will be done when actually PAINTing.

        ReleaseDC(hWnd, hdc);
    }
}

static void ConstructInternalThumbWheelState(PInternalThumbWheelState object, HWND hWnd, LPCREATESTRUCT create_struct)
{
    assert(object);

    ConstructThumbWheelPart(&object->generic_model);
    ConstructGDIPart(&object->window_model, create_struct, hWnd);
}

static void DestructThumbWheelPart(PThumbWheelPart object)
{
    assert(object);

    object->we_are_tracking_mouse = FALSE;
}

static void DestructGDIPart(PGDIPart object)
{
    assert(object);

    BOOL deleted;

    deleted = DeleteObject(object->offscreen_bitmap);
    object->offscreen_bitmap = 0;

    // We didn't allocate these
    object->background_brush = 0;

    deleted = DeleteDC(object->hdcMem);
    object->hdcMem = 0;
}

static void DestructInternalThumbWheelState(PInternalThumbWheelState object)
{
    assert(object);

    DestructThumbWheelPart(&object->generic_model);
    DestructGDIPart(&object->window_model);
}

static PInternalThumbWheelState NewInternalThumbWheelState(HWND hWnd, LPCREATESTRUCT create_struct)
{
    PInternalThumbWheelState internal_state = (InternalThumbWheelState *)malloc( sizeof(InternalThumbWheelState) );

    ConstructInternalThumbWheelState(internal_state, hWnd, create_struct);
    return internal_state;
}

static void DeleteInternalThumbWheelState(PInternalThumbWheelState object)
{
    DestructInternalThumbWheelState(object);
    free(object);
}

static void ThumbWheelRenderToOffscreen(HWND hWnd, PInternalThumbWheelState object)
{
    assert(object);

    RECT    window_rect;
    HGDIOBJ oldBrush = SelectObject(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

    GetClientRect(hWnd, &window_rect);

    // Erase the background of the window
    FillRect(object->window_model.hdcMem, &window_rect, object->window_model.background_brush);

    // Render the ThumbWheel
    {
    }
    SelectObject(object->window_model.hdcMem, oldBrush);
}

void InternalThumbWheelState_SetSize(PInternalThumbWheelState object, SIZE new_window_size, HWND hWnd)
{
    assert(object);

    // Recreate the offscreen bitmap
    DeleteObject(object->window_model.offscreen_bitmap); // First, destroy the old bitmap and memory device context

    // Now recreate it...
    {
        HDC hdc = GetDC(hWnd);

        object->window_model.offscreen_bitmap = CreateCompatibleBitmap(hdc, new_window_size.cx, new_window_size.cy);

        ReleaseDC(hWnd, hdc);
    }

    ThumbWheelRenderToOffscreen(hWnd, object);
}

static void ThumbWheelGDIPaint(HWND hWnd, LPPAINTSTRUCT lpPS, const PInternalThumbWheelState object)
{
    // PAINTing means that we just copy the offscreen image to the visible window.
    //
    // NOTE: The actual underlying image is generated elsewhere.

    assert(object);
#if 0
    HBITMAP hbmOld = SelectObject(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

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

    // Done with off-screen bitmap and DC, so reselect the previous DC
    SelectObject(object->window_model.hdcMem, hbmOld);
#endif
}

static void OnPaint(HWND hWnd, const PInternalThumbWheelState object)
{
    PAINTSTRUCT ps;

    BeginPaint(hWnd, &ps);

    ThumbWheelGDIPaint(hWnd, &ps, object);

    EndPaint(hWnd, &ps);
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
                     _TEXT("%s: WM_SIZE { Width: %d, Height: %d }\n"), ThumbWheelGDIClassName, width, height);
        OutputDebugString(buffer);
    }
#endif
    PInternalThumbWheelState pState = RETRIEVE_USER_DATA(hWnd);

    if ( pState )
    {
        InternalThumbWheelState_SetSize(pState, (SIZE){ width, height }, hWnd);

        // We don't draw here.
        // We just change the size and then invalidate the window
        // to force a repaint.
        InvalidateRect(hWnd, NULL, TRUE);
    }
}

static void ThumbWheelGDIHandleMouseLButtonDown(HWND hWnd, int xPos, int yPos, PInternalThumbWheelState object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = TRUE;
    SetCapture(hWnd); // We want to be sure to catch the LButtonUp event
    RECT    window_rect;

    GetClientRect(hWnd, &window_rect);

    POINT mouse_coords = { .x = xPos, .y = yPos };

}

static void ThumbWheelGDIHandleMouseLButtonUp(HWND hWnd, int xPos, int yPos, PInternalThumbWheelState object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = FALSE;
    if ( GetCapture() == hWnd ) // If WE have captured the mouse, then release it
        ReleaseCapture();
}

static void ThumbWheelGDIHandleMouseMove(HWND hWnd, int xPos, int yPos, PInternalThumbWheelState object)
{
    assert(object);

    // Implementation for handling mouse down event
    if ( object->generic_model.we_are_tracking_mouse )
    {
#if 0
        ColorHexagonGDISetIndicatorLocationFromWindowCoords(hWnd, object, (POINT){ .x = xPos, .y = yPos });

        UNITHSVTRIPLE hsvValue = InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(object);

        ColorHexagonGDISetColor(hWnd, hsvValue, TRUE);
#endif
    }
}

static LRESULT CALLBACK ThumbWheelGDIWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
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
                         _TEXT("%s: WM_CREATE\n"), ThumbWheelGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        // Store any widget state needed here (i.e. SetWindowLongPtr for user data) if necessary
        {
            InternalThumbWheelState *object = NewInternalThumbWheelState(hWnd, (LPCREATESTRUCT)lParam);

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
                             _TEXT("%s: WM_DPICHANGED\n"), ThumbWheelGDIClassName);
                OutputDebugString(buffer);
            }
#endif
            // TODO: Handle DPI change if necessary. This may involve resizing the control and redrawing it to accommodate the new DPI settings.
            // https://learn.microsoft.com/cs-cz/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows?redirectedfrom=MSDN
        }
        break;
    case WM_COMMAND:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_COMMAND\n"), ThumbWheelGDIClassName);
            OutputDebugString(buffer);
        }
#endif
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
                         _TEXT("%s: WM_PAINT\n"), ThumbWheelGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            PInternalThumbWheelState object = RETRIEVE_USER_DATA(hWnd);

            if ( object )
                OnPaint(hWnd, object);
        }
        break;
    case WM_MOUSEMOVE:
        {
            PInternalThumbWheelState object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_MOUSEMOVE { X: %d, Y: %d, TrackingMouse: %d }\n"),
                             ThumbWheelGDIClassName,
                             xPos,
                             yPos,
                             object->generic_model.we_are_tracking_mouse);
                OutputDebugString(buffer);
            }
#endif
            ThumbWheelGDIHandleMouseMove(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            PInternalThumbWheelState object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONDOWN { X: %d, Y: %d }\n"),
                             ThumbWheelGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ThumbWheelGDIHandleMouseLButtonDown(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONUP:
        {
            PInternalThumbWheelState object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONUP { X: %d, Y: %d }\n"),
                             ThumbWheelGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ThumbWheelGDIHandleMouseLButtonUp(hWnd, xPos, yPos, object);
        }
        break;
    case WM_WINDOWPOSCHANGING:
        {
            LPWINDOWPOS lpWPos = (LPWINDOWPOS)lParam;

            if ( (lpWPos->cx <= WIDGET_MIN_WIDTH) || (lpWPos->cy <= WIDGET_MIN_HEIGHT) )
                lpWPos->flags |= SWP_NOSIZE;
        }
        break;
    case WM_DESTROY:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_DESTROY\n"), ThumbWheelGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            PInternalThumbWheelState object = RETRIEVE_USER_DATA(hWnd);

            // It's OK to delete NULL, so we don't need to check if pState is NULL before deleting it.
            DeleteInternalThumbWheelState(object);
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

ATOM ThumbWheelGDIRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = { };

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = ThumbWheelGDIWndProc;
    wcex.hInstance = hInstance;
    wcex.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wcex.lpszClassName = ThumbWheelGDIClassName;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);

    return RegisterClassEx(&wcex);
}

BOOL ThumbWheelGDIUnregisterClass(HINSTANCE hInstance)
{
    return UnregisterClass(ThumbWheelGDIClassName, hInstance);
}
