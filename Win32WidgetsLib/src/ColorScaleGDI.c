#include <Win32Widgets/ColorScaleGDI.h>
#include <Win32Widgets/CoordinateSystems.h>
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <assert.h>
#include <math.h>

#define OUTPUT_DEBUG_INFO !NDEBUG
#define RETRIEVE_USER_DATA(hwnd) ((InternalColorScaleState *)GetWindowLongPtr(hwnd, GWLP_USERDATA))
#define RETRIEVE_SAMPLES(cs) ((PColorScaleSamples)(cs->lpCreateParams))

#define ALIGN_UP(x, a) (((x) + ((a) - 1)) & ~((a) - 1))

// For GradientFill
#pragma comment(lib, "Msimg32")

//  Memory strategy:
//  Allocate a chunk of memory big enough to hold THIS structure PLUS
//  an array of TRIVERTEX structures AND GRADIENT_RECT structures.
//
//  Set 'vertices' to point to the appropriate place in memory (just after
//  this structure) where the TRIVERTEX array will be.
//
//  Set 'mesh' to point to the appropriate place in memory (just after
//  the TRIVERTEX array) where the GRADIENT_RECT array will be.
typedef struct _Vertices
{
    size_t         vertex_count;
    size_t         rect_count;
    PTRIVERTEX     vertex;
    PGRADIENT_RECT rect;
} Vertices, *PVertices, *LPVertices;

typedef struct _ColorScalePart
{
    FLOAT indicator_location;
    BOOL  we_are_tracking_mouse;
    PColorScaleSamples samples;
} ColorScalePart, *PColorScalePart, *LPColorScalePart;

typedef struct _GDIPart
{
    HDC       hdcMem;
    HBITMAP   offscreen_bitmap;
    PVertices vertex;
} GDIPart, *PGDIPart, *LPGDIPart;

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

// Function Declarations
void ColorScaleRenderToOffscreen(HWND , InternalColorScaleState *);

static void ConstructColorScalePart(ColorScalePart *object, PColorScaleSamples s)
{
    assert(object);

    object->indicator_location = 0.0f;
    object->we_are_tracking_mouse = FALSE;
    object->samples = s;
}

static void ConstructVertices(PVertices vertex, PColorScaleSamples samples)
{
    assert(samples->count >= 2);
    assert(vertex->vertex_count == samples->count);
    assert(vertex->rect_count == (samples->count - 1));

    // The TRIVERTEX part...
    // Set the colors...
    for ( size_t i = 0; i < vertex->vertex_count; ++i )
    {
        PTRIVERTEX       ptv = &vertex->vertex[i];
        Color16RGBTriple color16_rgbtriple = UnitRGBTripleToColor16RGBTriple(samples->sample[i].color);

        // Default values for now...
        ptv->x = 0;
        ptv->y = 0;

        ptv->Red   = color16_rgbtriple.red;
        ptv->Green = color16_rgbtriple.green;
        ptv->Blue  = color16_rgbtriple.blue;
        ptv->Alpha = 0x0000;
    }

    // The GRADIENT_RECT part...
    // NOTE: This will remain constant during the object's lifetime.
    {
        for ( ULONG i = 0; i < vertex->rect_count; ++i )
        {
            PGRADIENT_RECT pgr = &vertex->rect[i];

            pgr->UpperLeft  = (ULONG)i;
            pgr->LowerRight = (ULONG)(i + 1);
        }
    }
}

static void RecomputeVertexCoords(PVertices vertex, PColorScaleSamples samples, SIZE window_size)
{
    assert(samples->count >= 2);
    assert(vertex->vertex_count == samples->count);

    for (ULONG chunk = 0; chunk < vertex->vertex_count; ++chunk)
    {
        INT corresponding_sample_index = chunk * 2;

        // Upper-Left
        {
            PTRIVERTEX        upper_left_vertex = &vertex->vertex[chunk];
            PColorScaleSample s                 = &samples->sample[corresponding_sample_index];

            upper_left_vertex->x = (LONG)(s->percentage * window_size.cx);
            upper_left_vertex->y = 0;
        }
        
        // Lower-Right
        {
            PTRIVERTEX        lower_right_vertex = &vertex->vertex[chunk + 1];
            PColorScaleSample s                  = &samples->sample[corresponding_sample_index + 1];

            lower_right_vertex->x = (LONG)(s->percentage * window_size.cx);
            lower_right_vertex->y = window_size.cy;
        }
    }
}

static void DestructVertices(PVertices vertex)
{
    // TRIVERTEX part...
    {
        TRIVERTEX empty_vert = {
            .x = 0,
            .y = 0,
            .Red = 0,
            .Green = 0,
            .Blue = 0,
            .Alpha = 0
        };

        for ( size_t i = 0; i < vertex->vertex_count; ++i )
        {
            PTRIVERTEX current_vertex = &vertex->vertex[i];

            *current_vertex = empty_vert;
        }
        vertex->vertex_count = 0;
    }

    // GRADIENT_RECT part...
    {
        GRADIENT_RECT empty_rect = {
            .UpperLeft  = 0,
            .LowerRight = 0
        };

        for ( size_t i = 0; i < vertex->rect_count; ++i )
        {
            PGRADIENT_RECT pgr = &vertex->rect[i];

            *pgr = empty_rect;
        }
    }
}

static PVertices NewVertices(PColorScaleSamples samples)
{
    // Allocate as one chunk of memory and adjust pointers into the
    // appropriate place...
    size_t vertex_count  = samples->count;
    size_t rect_count    = samples->count - 1;

    size_t off_vertices = ALIGN_UP(sizeof(Vertices), _Alignof(TRIVERTEX));
    size_t off_mesh     = ALIGN_UP(off_vertices + vertex_count * sizeof(TRIVERTEX),
                                   _Alignof(GRADIENT_RECT));
    size_t total_size = off_mesh + rect_count * sizeof(GRADIENT_RECT);

    PVertices pv = malloc(total_size);

    if ( pv )
    {
        pv->vertex_count = vertex_count;
        pv->rect_count   = rect_count;
        pv->vertex = (PTRIVERTEX)((char *)pv + off_vertices);
        pv->rect     = (PGRADIENT_RECT)((char *)pv + off_mesh);

        ConstructVertices(pv, samples);
    }
    return pv; // Yes, returning NULL is ok
}

static void DeleteVertices(PVertices vertex)
{
    DestructVertices(vertex);
    free(vertex);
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
    {
        PColorScaleSamples samps = RETRIEVE_SAMPLES(create_struct);

        PVertices new_verts = NewVertices(samps);

        // Checks here...

        object->vertex = new_verts;
    }
}

static void DestructColorScalePart(ColorScalePart *object)
{
    assert(object);

    object->indicator_location = NAN;
    object->we_are_tracking_mouse = FALSE;

    ColorScaleGDIDeleteSamples(object->samples);
    object->samples = NULL;
}

static void DestructGDIPart(GDIPart *object)
{
    assert(object);

    {
        DeleteVertices(object->vertex);
        object->vertex = NULL;
    }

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

    ConstructColorScalePart(&object->generic_model, (PColorScaleSamples)create_struct->lpCreateParams);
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

    // Recreate the offscreen bitmap
    DeleteObject(object->window_model.offscreen_bitmap); // First, destroy the old bitmap and memory device context

    // Now recreate it...
    {
        HDC hdc = GetDC(hWnd);

        object->window_model.offscreen_bitmap = CreateCompatibleBitmap(hdc, new_window_size.cx, new_window_size.cy);

        ReleaseDC(hWnd, hdc);
    }

    RecomputeVertexCoords(object->window_model.vertex, object->generic_model.samples, new_window_size);
    ColorScaleRenderToOffscreen(hWnd, object);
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

static void ColorScaleRenderToOffscreen(HWND hWnd, InternalColorScaleState *object)
{
    assert(object);

    RECT    window_rect;
    HGDIOBJ oldBrush = SelectObject(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

    GetClientRect(hWnd, &window_rect);

    // Erase the background of the window
    {
        HBRUSH  hbrBkGnd;

        hbrBkGnd = CreateSolidBrush( GetSysColor(COLOR_WINDOW) );
        FillRect(object->window_model.hdcMem, &window_rect, hbrBkGnd);
        DeleteObject(hbrBkGnd);
    }

    // Render the scale
    {
        SetBkMode(object->window_model.hdcMem, TRANSPARENT);

        // Use the state to draw the hexagon
        GradientFill(object->window_model.hdcMem,
                     object->window_model.vertex->vertex,
                     (ULONG)object->window_model.vertex->vertex_count,
                     object->window_model.vertex->rect,
                     (ULONG)object->window_model.vertex->rect_count,
                     GRADIENT_FILL_RECT_H);

        // Draw the color indicator based on the current HSV color
        //ColorHexagonDrawColorIndicator(object);
    }
    SelectObject(object->window_model.hdcMem, oldBrush);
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

PColorScaleSamples ColorScaleGDINewSamples(INT sample_count)
{
    // At LEAST 2 samples are necessary...
    if ( sample_count <= 1 )
        return NULL;

    PColorScaleSamples samples = (PColorScaleSamples)malloc( sizeof(*samples) + sample_count * sizeof(ColorScaleSample) );

    samples->count = sample_count;
    for (INT i = 0; i < sample_count; ++i)
    {
        FLOAT p = (FLOAT)i / (FLOAT)sample_count;

        samples->sample[i].percentage = p;
        samples->sample[i].color = UNITRGB_WHITE;
    }
    return samples;
}

PColorScaleSamples ColorScaleGDINewSamples_2Color(UNITRGBTRIPLE left_color, UNITRGBTRIPLE right_color)
{
    PColorScaleSamples samples = (PColorScaleSamples)malloc( sizeof(*samples) + 2 * sizeof(ColorScaleSample) );

    samples->count = 2;

    samples->sample[0].percentage = 0.0f;
    samples->sample[0].color = left_color;

    samples->sample[1].percentage = 1.0f;
    samples->sample[1].color = right_color;

    return samples;
}

PColorScaleSamples ColorScaleGDINewSamples_6Color(UNITRGBTRIPLE color_one,
                                                  UNITRGBTRIPLE color_two,
                                                  UNITRGBTRIPLE color_three,
                                                  UNITRGBTRIPLE color_four,
                                                  UNITRGBTRIPLE color_five,
                                                  UNITRGBTRIPLE color_six)
{
    PColorScaleSamples samples = (PColorScaleSamples)malloc( sizeof(*samples) + 6 * sizeof(ColorScaleSample) );

    samples->count = 6;

    samples->sample[0].percentage = 0.0f;
    samples->sample[0].color = color_one;

    samples->sample[1].percentage = 1.0f / 6.0f;
    samples->sample[1].color = color_two;

    samples->sample[2].percentage = 2.0f / 6.0f;
    samples->sample[2].color = color_three;

    samples->sample[3].percentage = 3.0f / 6.0f;
    samples->sample[3].color = color_four;

    samples->sample[4].percentage = 4.0f / 6.0f;
    samples->sample[4].color = color_five;

    samples->sample[4].percentage = 1.0f;
    samples->sample[4].color = color_six;

    return samples;
}

void ColorScaleGDIDeleteSamples(PColorScaleSamples samples)
{
    for ( INT i = 0; i < samples->count; ++i)
    {
        samples->sample[i].percentage = NAN;

        samples->sample[i].color.red   = NAN;
        samples->sample[i].color.green = NAN;
        samples->sample[i].color.blue  = NAN;
    }
    samples->count = 0;
    free(samples);
}
