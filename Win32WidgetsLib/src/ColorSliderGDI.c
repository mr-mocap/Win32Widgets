#include <Win32Widgets/ColorSliderGDI.h>
#include <Win32Widgets/CoordinateSystems.h>
#include <Win32Widgets/MathConstants.h>
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <assert.h>
#include <math.h>

/** @file */

#define OUTPUT_DEBUG_INFO !NDEBUG

// Use after window creation & during widget lifetime
#define RETRIEVE_USER_DATA(hwnd) ((PInternalColorSliderState)GetWindowLongPtr(hwnd, GWLP_USERDATA))

// Use during window creation
#define RETRIEVE_SAMPLES(cs) ((PColorSliderSamples)(cs->lpCreateParams))

#define ALIGN_UP(x, a) (((x) + ((a) - 1)) & ~((a) - 1))

#define COLORSLIDER_MIN_WIDTH  20
#define COLORSLIDER_MIN_HEIGHT 10

// For GradientFill
#pragma comment(lib, "Msimg32")

/** @name Internal Structures
 *  @{
 */

/** The set of vertices and gradient rectangles used in the widget
 *  
 *  @note Memory Strategy:
 *
 *        Allocate a chunk of memory big enough to hold THIS structure PLUS
 *        an array of TRIVERTEX structures AND GRADIENT_RECT structures.
 *
 *        Set 'vertices' to point to the appropriate place in memory (just after
 *        this structure) where the TRIVERTEX array will be.
 *
 *        Set 'mesh' to point to the appropriate place in memory (just after
 *        the TRIVERTEX array) where the GRADIENT_RECT array will be.
 *        
 *  @see GDIPart
 */
typedef struct _Vertices
{
    size_t         vertex_count;
    size_t         rect_count;
    PTRIVERTEX     vertex;
    PGRADIENT_RECT rect;
} Vertices, *PVertices, *LPVertices;

/** The Callback structure used in the ColorScaleGDISetSliderValue mechanism
 * 
 *  @see ColorSliderGDISetScaleValue
 */
typedef struct _SetSliderValueMessage
{
    FLOAT new_slider_value;
    BOOL  callback;
} SetSliderValueMessage, *PSetSliderValueMessage;

/** This is the part of the model that is generic and non-window-system specific
 * 
 *  This is used to hold the general state of the widget in a way that
 *  is independent of any windowing system specifics.
 */
typedef struct _ColorSliderPart
{
    FLOAT indicator_location; // 0 - 1
    BOOL  we_are_tracking_mouse;
    PColorSliderSamples samples;
} ColorSliderPart, *PColorSliderPart, *LPColorSliderPart;

/** This is the part of the model specific for a windowing system
 * 
 *  This holds data necessary for performing operations within a
 *  windowing system.
 */
typedef struct _GDIPart
{
    HDC       hdcMem;
    HBRUSH    color_area_outline_brush;
    HBRUSH    background_brush;
    HPEN      indicator_outline_pen;
    HBRUSH    indicator_fill_brush;
    INT       horizontal_margin;
    INT       vertical_margin;
    HBITMAP   offscreen_bitmap;
    PVertices vertex;
    RECT      color_rect;
} GDIPart, *PGDIPart, *LPGDIPart;

/** The object (model) representing the widget
 * 
 *  It is broken into two parts:
 *     ) A generic part
 *     ) A window system specific part
 * 
 *  The generic part is meant to represent the
 *  widget in the most generic way and independent of
 *  any window system used.
 */
typedef struct _InternalColorSliderState
{
    ColorSliderPart generic_model;
    GDIPart         window_model;
} InternalColorSliderState, *PInternalColorSliderState;

/// @}

/** @name Static Global Variables
 *  @{
 */
const LPCWSTR ColorSliderGDIClassName = _TEXT("ColorSliderGDI");
/// @}

// Function Declarations
void ColorSliderRenderToOffscreen(HWND , InternalColorSliderState *);

static void ConstructColorSliderPart(PColorSliderPart object, PColorSliderSamples s)
{
    assert(object);

    object->indicator_location = 0.0f;
    object->we_are_tracking_mouse = FALSE;
    object->samples = s;
}

static void ConstructVertices(PVertices vertex, PColorSliderSamples samples)
{
    assert(samples->count >= 2);
    assert(vertex->vertex_count == (2 * (samples->count - 1)));
    assert(vertex->rect_count == (samples->count - 1));

    // Each gradient rectangle needs independent upper-left and lower-right vertices.
    for ( size_t i = 0; i < vertex->rect_count; ++i )
    {
        PTRIVERTEX upper_left_vertex  = &vertex->vertex[2 * i];
        PTRIVERTEX lower_right_vertex = &vertex->vertex[2 * i + 1];
        Color16RGBTriple upper_left_color  = UnitRGBTripleToColor16RGBTriple(samples->sample[i].color);
        Color16RGBTriple lower_right_color = UnitRGBTripleToColor16RGBTriple(samples->sample[i + 1].color);

        upper_left_vertex->x = 0;
        upper_left_vertex->y = 0;
        upper_left_vertex->Red   = upper_left_color.red;
        upper_left_vertex->Green = upper_left_color.green;
        upper_left_vertex->Blue  = upper_left_color.blue;
        upper_left_vertex->Alpha = 0x0000;

        lower_right_vertex->x = 0;
        lower_right_vertex->y = 0;
        lower_right_vertex->Red   = lower_right_color.red;
        lower_right_vertex->Green = lower_right_color.green;
        lower_right_vertex->Blue  = lower_right_color.blue;
        lower_right_vertex->Alpha = 0x0000;
    }

    // The GRADIENT_RECT part remains constant during the object's lifetime.
    for ( ULONG i = 0; i < vertex->rect_count; ++i )
    {
        PGRADIENT_RECT pgr = &vertex->rect[i];

        pgr->UpperLeft  = 2 * i;
        pgr->LowerRight = 2 * i + 1;
    }
}

static void RecomputeVertexCoords(PInternalColorSliderState object, SIZE window_size)
{
    PVertices          vertex  = object->window_model.vertex;
    PColorSliderSamples samples = object->generic_model.samples;
    INT h_margin = object->window_model.horizontal_margin;
    INT v_margin = object->window_model.vertical_margin;

    assert(samples->count >= 2);
    assert(vertex->vertex_count == 2 * (samples->count - 1));
    assert(vertex->rect_count == (samples->count - 1));

    // Set color_rect from window_size...
    object->window_model.color_rect.top    = v_margin;
    object->window_model.color_rect.bottom = window_size.cy - v_margin;
    object->window_model.color_rect.left   = h_margin;
    object->window_model.color_rect.right  = window_size.cx - h_margin;

    // Temporary variables to make referring to these a bit easier to read
    INT c_rect_width  = object->window_model.color_rect.right - object->window_model.color_rect.left;
    INT c_rect_height = object->window_model.color_rect.bottom - object->window_model.color_rect.top;

    for (size_t segment = 0; segment < vertex->rect_count; ++segment)
    {
        PColorSliderSample first_sample  = &samples->sample[segment];
        PColorSliderSample second_sample = &samples->sample[segment + 1];
        PTRIVERTEX upper_left_vertex  = &vertex->vertex[2 * segment];
        PTRIVERTEX lower_right_vertex = &vertex->vertex[2 * segment + 1];

        upper_left_vertex->x = (LONG)(first_sample->percentage * c_rect_width) + h_margin;
        upper_left_vertex->y = v_margin;
        lower_right_vertex->x = (LONG)(second_sample->percentage * c_rect_width) + h_margin;
        lower_right_vertex->y = v_margin + c_rect_height;
    }
}

static void RecomputeVertexColorsFromSamples(PVertices vertex, PColorSliderSamples samples)
{
    assert(vertex->vertex_count == samples->count);

    for (size_t i = 0; i < samples->count; ++i)
    {
        PColorSliderSample current_sample = &samples->sample[i];
        PTRIVERTEX        current_vertex = &vertex->vertex[i];
        Color16RGBTriple  c16_rgb        = UnitRGBTripleToColor16RGBTriple(current_sample->color);

        current_vertex->Red   = c16_rgb.red;
        current_vertex->Green = c16_rgb.green;
        current_vertex->Blue  = c16_rgb.blue;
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

static PVertices NewVertices(PColorSliderSamples samples)
{
    // Allocate as one chunk of memory and adjust pointers into the
    // appropriate place...
    size_t rect_count    = samples->count - 1;
    size_t vertex_count  = 2 * rect_count;

    size_t off_vertices  = ALIGN_UP(sizeof(Vertices), _Alignof(TRIVERTEX));
    size_t vertices_size = vertex_count * sizeof(TRIVERTEX);
    size_t off_mesh      = ALIGN_UP(off_vertices + vertices_size,
                                    _Alignof(GRADIENT_RECT));
    size_t mesh_size  = rect_count * sizeof(GRADIENT_RECT);
    size_t total_size = off_mesh + mesh_size;

    PVertices pv = malloc(total_size);

    if ( pv )
    {
        pv->vertex_count = vertex_count;
        pv->rect_count   = rect_count;
        pv->vertex       = (PTRIVERTEX)((size_t)pv + off_vertices);
        pv->rect         = (PGRADIENT_RECT)((size_t)pv + off_mesh);

        ConstructVertices(pv, samples);
    }
    return pv; // Yes, returning NULL is ok
}

static void DeleteVertices(PVertices vertex)
{
    DestructVertices(vertex);
    free(vertex);
}

static void ConstructGDIPart(PGDIPart object, LPCREATESTRUCT create_struct, HWND hWnd)
{
    assert(object);

    {
        HDC hdc = GetDC(hWnd);
        HDC hdcMem = CreateCompatibleDC(hdc); // Use DeleteDC() on this for cleanup

        object->hdcMem = hdcMem;
        object->color_area_outline_brush = CreateSolidBrush( RGB(0, 0, 0) ); // Black outline
        object->background_brush = CreateSolidBrush( RGB(145, 145, 145) ); // Grey background
        object->indicator_outline_pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        object->indicator_fill_brush = CreateSolidBrush( RGB(200, 200, 200) );
        object->offscreen_bitmap = CreateCompatibleBitmap(hdc, create_struct->cx, create_struct->cy);

        object->horizontal_margin = 4;
        object->vertical_margin = 3;
        object->color_rect = (RECT){ .left = 0, .top = 0, .right = 0, .bottom = 0 };

        // No need to erase the new bitmap.  That will be done when actually PAINTing.

        ReleaseDC(hWnd, hdc);
    }
    {
        PColorSliderSamples samps = RETRIEVE_SAMPLES(create_struct);

        PVertices new_verts = NewVertices(samps);

        // Checks here...

        object->vertex = new_verts;
    }
}

static void DestructColorSliderPart(PColorSliderPart object)
{
    assert(object);

    object->indicator_location = NAN;
    object->we_are_tracking_mouse = FALSE;

    ColorSliderGDIDeleteSamples(object->samples);
    object->samples = NULL;
}

static void DestructGDIPart(PGDIPart object)
{
    assert(object);

    {
        DeleteVertices(object->vertex);
        object->vertex = NULL;
    }

    object->horizontal_margin = 0;
    object->vertical_margin = 0;

    object->color_rect = (RECT){ .left = 0, .top = 0, .right = 0, .bottom = 0 };

    BOOL deleted;

    deleted = DeleteObject(object->offscreen_bitmap);
    object->offscreen_bitmap = 0;

    // What do we do if the offscreen_bitmap isn't deleted?

    deleted = DeleteBrush(object->color_area_outline_brush);
    object->color_area_outline_brush = 0;

    deleted = DeleteBrush(object->background_brush);
    object->background_brush = 0;

    deleted = DeletePen(object->indicator_outline_pen);
    object->indicator_outline_pen = 0;

    deleted = DeleteBrush(object->indicator_fill_brush);
    object->indicator_fill_brush = 0;

    deleted = DeleteDC(object->hdcMem);
    object->hdcMem = 0;

    // What do we do if the hdcMem isn't deleted?
}

static void ConstructInternalColorSliderState(PInternalColorSliderState object, HWND hWnd, LPCREATESTRUCT create_struct)
{
    assert(object);

    ConstructColorSliderPart(&object->generic_model, (PColorSliderSamples)create_struct->lpCreateParams);
    ConstructGDIPart(&object->window_model, create_struct, hWnd);
}

static void DestructInternalColorSliderState(PInternalColorSliderState object)
{
    assert(object);

    DestructColorSliderPart(&object->generic_model);
    DestructGDIPart(&object->window_model);
}

static PInternalColorSliderState NewInternalColorSliderState(HWND hWnd, LPCREATESTRUCT create_struct)
{
    PInternalColorSliderState internal_state = (PInternalColorSliderState)malloc( sizeof(InternalColorSliderState) );

    ConstructInternalColorSliderState(internal_state, hWnd, create_struct);
    return internal_state;
}

static void DeleteInternalColorSliderState(PInternalColorSliderState object)
{
    DestructInternalColorSliderState(object);
    free(object);
}

static void InternalColorSliderState_SetSize(PInternalColorSliderState object, SIZE new_window_size, HWND hWnd)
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

    RecomputeVertexCoords(object, new_window_size);
    ColorSliderRenderToOffscreen(hWnd, object);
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
                     _TEXT("%s: WM_SIZE { Width: %d, Height: %d }\n"), ColorSliderGDIClassName, width, height);
        OutputDebugString(buffer);
    }
#endif
    InternalColorSliderState *pState = RETRIEVE_USER_DATA(hWnd);

    if ( pState )
    {
        InternalColorSliderState_SetSize(pState, (SIZE){ width, height }, hWnd);

        // We don't draw here.
        // We just change the size and then invalidate the window
        // to force a repaint.
        InvalidateRect(hWnd, NULL, TRUE);
    }
}

static void ColorScalePaint(HWND hWnd, LPPAINTSTRUCT lpPS, PInternalColorSliderState object)
{
    // PAINTing means that we just copy the offscreen image to the visible window.
    //
    // NOTE: The actual underlying image is generated elsewhere.

    assert(object);

    HBITMAP hbmOld = SelectBitmap(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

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

    // Done with off-screen bitmap and DC, so reselect the previous
    SelectBitmap(object->window_model.hdcMem, hbmOld);
}

static void OnPaint(HWND hWnd, PInternalColorSliderState object)
{
    PAINTSTRUCT ps;

    BeginPaint(hWnd, &ps);

    ColorScalePaint(hWnd, &ps, object);

    EndPaint(hWnd, &ps);
}

static FLOAT WindowCoordsToIndicatorLocation(HWND hWnd, PInternalColorSliderState object, POINT window_coordinates)
{
    assert(object);

    RECT rect;

    GetClientRect(hWnd, &rect);

    // Clamp the POINT to the color_rect
    window_coordinates.x = ClampLONG(window_coordinates.x, object->window_model.color_rect.left, object->window_model.color_rect.right - 1);
    window_coordinates.y = ClampLONG(window_coordinates.y, object->window_model.color_rect.bottom - 1, object->window_model.color_rect.top);

    WIDGETNORMALIZEDCOORDS normalized_coords = WindowCoordsToWidgetNormalizedCoords(window_coordinates,
                                                                                    ClientRectToSize(rect));

    assert(normalized_coords.x >= 0.0f);
    assert(normalized_coords.x <= 1.0f);
    return Clamp(normalized_coords.x, 0.0f, 1.0f);
}

static LONG IndicatorLocationToWindowXCoord(PInternalColorSliderState object)
{
    assert(object);

    SIZE c_rect_size = ClientRectToSize(object->window_model.color_rect);
    LONG h_margin = object->window_model.horizontal_margin;

    SIZE window_size = {
        .cx = c_rect_size.cx + 2 * h_margin,
        .cy = c_rect_size.cy + 2 * object->window_model.vertical_margin
    };

    POINT window_coordinates = WidgetNormalizedCoordsToWindowCoords(
                                      (WIDGETNORMALIZEDCOORDS){ .x = object->generic_model.indicator_location, .y = 0.0f },
                                      window_size);

    //return ClampLONG(window_coordinates.x, h_margin, h_margin + c_rect_size.cx);
    return ClampLONG(window_coordinates.x, object->window_model.color_rect.left, object->window_model.color_rect.right - 1);
}

static void ColorSliderNotifyValueChanged(HWND hWnd)
{
#if OUTPUT_DEBUG_INFO
    {
        _TCHAR buffer[128];

        _sntprintf_s(buffer,
                     _countof(buffer),
                     _TRUNCATE,
                     _TEXT("%s: CSM_VALUECHANGED\n"),
                     ColorSliderGDIClassName);
        OutputDebugString(buffer);
    }
#endif
    NMHDR hdr = {
        .hwndFrom = hWnd,
        .idFrom = GetDlgCtrlID(hWnd),
        .code = CSM_VALUECHANGED
    };

    SendMessage( GetParent(hWnd), WM_NOTIFY, hdr.idFrom, (LPARAM)&hdr);
}

static void ColorSliderHandleMouseLButtonDown(HWND hWnd, int xPos, int yPos, PInternalColorSliderState object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = TRUE;
    SetCapture(hWnd); // We want to be sure to catch the LButtonUp event

    FLOAT indicator_location = WindowCoordsToIndicatorLocation(hWnd, object, (POINT){ .x = xPos, .y = yPos });

    ColorSliderGDISetSliderValue(hWnd, indicator_location, TRUE);
}

static void ColorSliderHandleMouseLButtonUp(HWND hWnd, int xPos, int yPos, PInternalColorSliderState object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = FALSE;
    if ( GetCapture() == hWnd ) // If WE have captured the mouse, then release it
        ReleaseCapture();
}

static void ColorSliderHandleMouseMove(HWND hWnd, int xPos, int yPos, PInternalColorSliderState object)
{
    assert(object);

    // Implementation for handling mouse down event
    if ( object->generic_model.we_are_tracking_mouse )
    {
        FLOAT indicator_location = WindowCoordsToIndicatorLocation(hWnd, object, (POINT){ .x = xPos, .y = yPos });

        ColorSliderGDISetSliderValue(hWnd, indicator_location, TRUE);
    }
}

static void ColorSliderDrawColorIndicator(PInternalColorSliderState object, SIZE window_rect)
{
    assert(object);
    assert(window_rect.cx >= 0);
    assert(window_rect.cy >= 0);

    HDC    hdc = object->window_model.hdcMem;
    HPEN   hOldPen   = SelectPen(hdc, object->window_model.indicator_outline_pen);
    HBRUSH hOldBrush = SelectBrush(hdc, object->window_model.indicator_fill_brush);

    FLOAT   unit_position = object->generic_model.indicator_location;
    LONG    indicator_in_window_coords = IndicatorLocationToWindowXCoord(object);
    LONG    triangle_height     = (LONG)(window_rect.cy * 0.5f + 0.5f);
    LONG    triangle_base_width = (LONG)(triangle_height / SQRT_3_OVER_2 + 0.5f);
    LONG    half_base_w         = triangle_base_width / 2;

#if OUTPUT_DEBUG_INFO
    // Debug printing the size change
    {
        _TCHAR buffer[256];

        _sntprintf_s(buffer,
                     _countof(buffer),
                     _TRUNCATE,
                     _TEXT("%s: DrawIndicator { Position: %f , X-Coord: %d, Tri-Width: %d, Tri-Height: %d, ColorScale Max X: %d }\n"),
                     ColorSliderGDIClassName,
                     object->generic_model.indicator_location,
                     indicator_in_window_coords,
                     triangle_base_width,
                     triangle_height,
                     object->window_model.color_rect.right);
        OutputDebugString(buffer);
    }
#endif
    // NOTE: 'window_rect' is a SIZE, which is 1 GREATER than the window coords.
    LONG    bottom_window_coord = window_rect.cy - 1;

    POINT   triangle_points[3] = {
        { .x = indicator_in_window_coords, .y = bottom_window_coord - triangle_height - 1}, // Top of triangle
        { .x = indicator_in_window_coords - half_base_w, .y = bottom_window_coord - 1}, // Bottom-Left
        { .x = indicator_in_window_coords + half_base_w, .y = bottom_window_coord - 1}  // Bottom-Right
    };

    BOOL success = Polygon(hdc, triangle_points, 3);

    SelectBrush(hdc, hOldBrush);
    SelectPen(hdc, hOldPen);
}

static void ColorSliderRenderToOffscreen(HWND hWnd, PInternalColorSliderState object)
{
    assert(object);

    RECT    window_rect;
    HBITMAP oldBrush = SelectBitmap(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

    GetClientRect(hWnd, &window_rect);

    // Erase the background of the window
    FillRect(object->window_model.hdcMem, &window_rect, object->window_model.background_brush);

    // Render the slider
    {
        SetBkMode(object->window_model.hdcMem, TRANSPARENT);

        // Use the state to draw the slider
        GradientFill(object->window_model.hdcMem,
                     object->window_model.vertex->vertex,
                     (ULONG)object->window_model.vertex->vertex_count,
                     (PVOID)object->window_model.vertex->rect,
                     (ULONG)object->window_model.vertex->rect_count,
                     GRADIENT_FILL_RECT_H);
        FrameRect(object->window_model.hdcMem,
                  &object->window_model.color_rect,
                  object->window_model.color_area_outline_brush);

        // Draw the color indicator based on the current HSV color
        ColorSliderDrawColorIndicator(object, ClientRectToSize(window_rect));
    }
    SelectBitmap(object->window_model.hdcMem, oldBrush);
}

static LRESULT CALLBACK ColorSliderGDIWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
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
                         _TEXT("%s: WM_CREATE\n"), ColorSliderGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        // Store any widget state needed here (i.e. SetWindowLongPtr for user data) if necessary
        {
            InternalColorSliderState *object = NewInternalColorSliderState(hWnd, (LPCREATESTRUCT)lParam);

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
                             _TEXT("%s: WM_DPICHANGED\n"), ColorSliderGDIClassName);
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
                         _TEXT("%s: WM_PAINT\n"), ColorSliderGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);

            if ( object )
                OnPaint(hWnd, object);
        }
        break;
    case WM_MOUSEMOVE:
        {
            InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_MOUSEMOVE { X: %d, Y: %d, TrackingMouse: %d }\n"),
                             ColorSliderGDIClassName,
                             xPos,
                             yPos,
                             object->generic_model.we_are_tracking_mouse);
                OutputDebugString(buffer);
            }
#endif
            ColorSliderHandleMouseMove(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONDOWN { X: %d, Y: %d }\n"),
                             ColorSliderGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ColorSliderHandleMouseLButtonDown(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONUP:
        {
            InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONUP { X: %d, Y: %d }\n"),
                             ColorSliderGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ColorSliderHandleMouseLButtonUp(hWnd, xPos, yPos, object);
        }
        break;
    case WM_ACTIVATE:
        {
            InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);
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
                             ColorSliderGDIClassName,
                             state_buffer);
                OutputDebugString(buffer);
            }
#endif
            if ( (state == WA_INACTIVE) && object->generic_model.we_are_tracking_mouse )
                object->generic_model.we_are_tracking_mouse = FALSE;
        }
        break;
    case CSM_GETPERCENTAGE:
        {
            InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);

            if ( object )
            {
                *(PFLOAT)lParam = object->generic_model.indicator_location;

#if OUTPUT_DEBUG_INFO
                {
                    _TCHAR buffer[64];

                    _sntprintf_s(buffer,
                                 _countof(buffer),
                                 _TRUNCATE,
                                 _TEXT("%s: CSM_GETPERCENTAGE { Percentage: %f }\n"),
                                 ColorSliderGDIClassName,
                                 object->generic_model.indicator_location);
                    OutputDebugString(buffer);
                }
#endif
            }
        }
        break;
    case CSM_SETPERCENTAGE:
        {
            PSetSliderValueMessage    p_msg = (PSetSliderValueMessage)lParam;
            PInternalColorSliderState object = RETRIEVE_USER_DATA(hWnd);

            assert(p_msg);

            if ( object )
            {
                FLOAT new_value = p_msg->new_slider_value;

                if ( FloatIsNormalized(new_value) )
                {
                    FLOAT old_value = object->generic_model.indicator_location;

                    object->generic_model.indicator_location = new_value;

                    if ( old_value != new_value )
                    {
                        // Regenerate the buffered image.
                        //
                        // We MUST do this since the current indicator might be different
                        // from what it was previously.
                        ColorSliderRenderToOffscreen(hWnd, object);

                        InvalidateRect(hWnd, NULL, TRUE); // Force a repaint with the new color

                        // Only do this when the value actually changes AND a callback is requested.
                        if ( p_msg->callback )
                            ColorSliderNotifyValueChanged(hWnd);
                    }
                }
            }
        }
        break;
    case WM_WINDOWPOSCHANGING:
        {
            LPWINDOWPOS lpWPos = (LPWINDOWPOS)lParam;

            if ( (lpWPos->cx <= COLORSLIDER_MIN_WIDTH) || (lpWPos->cy <= COLORSLIDER_MIN_HEIGHT) )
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
                         _TEXT("%s: WM_DESTROY\n"), ColorSliderGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            InternalColorSliderState *object = (InternalColorSliderState *)GetWindowLongPtr(hWnd, GWLP_USERDATA);

            // It's OK to delete NULL, so we don't need to check if pState is NULL before deleting it.
            DeleteInternalColorSliderState(object);
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

ATOM ColorSliderGDIRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = { };

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = ColorSliderGDIWndProc;
    wcex.hInstance = hInstance;
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszClassName = ColorSliderGDIClassName;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);

    return RegisterClassEx(&wcex);
}

BOOL ColorSliderGDIUnregisterClass(HINSTANCE hInstance)
{
    return UnregisterClass(ColorSliderGDIClassName, hInstance);
}

PColorSliderSamples ColorSliderGDINewSamples(INT sample_count)
{
    // At LEAST 2 samples are necessary...
    if ( sample_count <= 1 )
        return NULL;

    PColorSliderSamples samples = (PColorSliderSamples)malloc( sizeof(*samples) + sample_count * sizeof(ColorSliderSample) );

    samples->count = sample_count;
    for (INT i = 0; i < sample_count; ++i)
    {
        FLOAT p = (FLOAT)i / (FLOAT)sample_count;

        samples->sample[i].percentage = p;
        samples->sample[i].color = UNITRGB_WHITE;
    }
    return samples;
}

PColorSliderSamples ColorSliderGDINewSamples_2Color(UNITRGBTRIPLE left_color, UNITRGBTRIPLE right_color)
{
    PColorSliderSamples samples = (PColorSliderSamples)malloc( sizeof(*samples) + 2 * sizeof(ColorSliderSample) );

    samples->count = 2;

    samples->sample[0].percentage = 0.0f;
    samples->sample[0].color = left_color;

    samples->sample[1].percentage = 1.0f;
    samples->sample[1].color = right_color;

    return samples;
}

PColorSliderSamples ColorSliderGDINewSamples_HueValues()
{
    PColorSliderSamples samples = (PColorSliderSamples)malloc( sizeof(*samples) + 7 * sizeof(ColorSliderSample) );

    samples->count = 7;

    samples->sample[0].percentage = 0.0f;
    samples->sample[0].color = UNITRGB_RED;

    samples->sample[1].percentage = 1.0f / 6.0f;
    samples->sample[1].color = UNITRGB_YELLOW;

    samples->sample[2].percentage = 2.0f / 6.0f;
    samples->sample[2].color = UNITRGB_GREEN;

    samples->sample[3].percentage = 3.0f / 6.0f;
    samples->sample[3].color = UNITRGB_CYAN;

    samples->sample[4].percentage = 4.0f / 6.0f;
    samples->sample[4].color = UNITRGB_BLUE;

    samples->sample[5].percentage = 5.0f / 6.0f;
    samples->sample[5].color = UNITRGB_MAGENTA;

    samples->sample[6].percentage = 1.0f;
    samples->sample[6].color = UNITRGB_RED;

    return samples;
}

void ColorSliderGDIDeleteSamples(PColorSliderSamples samples)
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

FLOAT ColorSliderGDIGetSliderValue(HWND hWnd)
{
    FLOAT slider_value;

    SendMessage(hWnd, CSM_GETPERCENTAGE, 0, (LPARAM)&slider_value);
    return slider_value;
}

void ColorSliderGDISetSliderValue(HWND hWnd, FLOAT percentage, BOOL callback)
{
    SetSliderValueMessage cb_data = {
        .new_slider_value = percentage,
        .callback = callback
    };

    SendMessage(hWnd, CSM_SETPERCENTAGE, 0, (LPARAM)&cb_data);
}

void ColorSliderGDIUpdateSampleColors(HWND hWnd, PColorSliderSamples updated_samples)
{
    InternalColorSliderState *object = RETRIEVE_USER_DATA(hWnd);

    // Only update if the sample counts match...
    if ( object->generic_model.samples->count == updated_samples->count )
    {
        // Copy the values into the local model ONLY if updated_samples
        // is NOT the samples in this model...
        if ( object->generic_model.samples != updated_samples )
        {
            // TODO
        }
        RecomputeVertexColorsFromSamples(object->window_model.vertex, updated_samples);
        ColorSliderRenderToOffscreen(hWnd, object);
        InvalidateRect(hWnd, NULL, TRUE);
    }
}
