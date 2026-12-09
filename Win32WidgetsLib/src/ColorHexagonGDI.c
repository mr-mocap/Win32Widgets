#include "Win32Widgets/ColorHexagonGDI.h"
#include "Win32Widgets/CoordinateSystems.h"
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>


#define OUTPUT_DEBUG_INFO !NDEBUG
#define RETRIEVE_USER_DATA(hwnd) ((InternalColorHexagonState *)GetWindowLongPtr(hwnd, GWLP_USERDATA))

#define PI         3.141592653589793f
#define SQRT_2     1.4142135623730951f
#define SQRT_3     1.7320508075688772f
#define INV_SQRT_2 0.7071067811865475f
#define INV_SQRT_3 0.5773502691896257f
#define TWO_PI     6.2831853071795865f
#define SQRT_3_OVER_2 0.8660254037844386f


// For GradientFill
#pragma comment(lib, "Msimg32")

// Here, even though we refewr to a matrix in row x column,
// we lay out a matrix in column-major order (i.e. last index is
// the components of a column) in memory (since those are the basis vectors)

typedef struct tagMatrix2x3F
{
    FLOAT m[3][2];
} Matrix2x3F;

typedef struct tagInternalColorHexagonState
{
    UNITHSVTRIPLE color;
    TRIVERTEX     vertex[7];
    POINT         center;
    NormalizedDeviceCoords indicator_location;
    INT           indicator_radius_in_pixels;
    SIZE          window_size;
    SIZE          hexagon_size;
    LONG          tri_width;
    LONG          tri_height;
    BOOL          we_are_tracking_mouse;
    HDC           hdcMem;
    HBITMAP       offscreen_bitmap;
} InternalColorHexagonState;

// Function Declarations
void ColorHexagonRenderToOffscreen(HWND , InternalColorHexagonState *);

const LPCWSTR ColorHexagonGDIClassName = _TEXT("ColorHexagonGDI");

// We note that given the defined matrix, then:
// x = r - 1/2 * g - 1/2 * b
// y = b - g
static const Matrix2x3F UNITRGB_TO_WIDGET_UNIT_XY_MATRIX = {
     1.0f,  0.0f,
    -0.5f, -1.0f,
    -0.5f,  1.0f
};

const GRADIENT_TRIANGLE HexagonTriangles[6] = {
    { 0, 1, 6 },
    { 1, 2, 6 },
    { 2, 3, 6 },
    { 3, 4, 6 },
    { 4, 5, 6 },
    { 5, 0, 6 }
};

static FLOAT Clamp(FLOAT input, FLOAT lower_bound, FLOAT upper_bound)
{
    return fminf( fmaxf(input, lower_bound), upper_bound );
}

static POINTF Multiply2x3MatrixByUnitRGBTriple(Matrix2x3F left_matrix, UNITRGBTRIPLE vector_3x1)
{
    POINTF scaled_red_column   = { .x = left_matrix.m[0][0] * vector_3x1.red,   .y = left_matrix.m[0][1] * vector_3x1.red   };
    POINTF scaled_green_column = { .x = left_matrix.m[1][0] * vector_3x1.green, .y = left_matrix.m[1][1] * vector_3x1.green };
    POINTF scaled_blue_column  = { .x = left_matrix.m[2][0] * vector_3x1.blue,  .y = left_matrix.m[2][1] * vector_3x1.blue  };
    POINTF retval              = { .x = scaled_red_column.x + scaled_green_column.x + scaled_blue_column.x,
                                   .y = scaled_red_column.y + scaled_green_column.y + scaled_blue_column.y };

    return retval;
}

static void ConstructInternalColorHexagonState(InternalColorHexagonState *object, HWND hWnd, LPCREATESTRUCT create_struct)
{
    assert(object);

    {
        // White
        object->color.hue = 0.0f;
        object->color.saturation = 0.0f;
        object->color.value = 1.0f;
    }

    {
        // ASSUME: White is the default color
        assert(object->color.hue == 0.0f);
        assert(object->color.saturation == 0.0f);
        assert(object->color.value == 1.0f);

        // Red
        object->vertex[0].x = 0;
        object->vertex[0].y = 0;
        object->vertex[0].Red   = 0xFFFF;
        object->vertex[0].Green = 0x0000;
        object->vertex[0].Blue  = 0x0000;
        object->vertex[0].Alpha = 0x0000;

        // Yellow
        object->vertex[1].x = 0;
        object->vertex[1].y = 0;
        object->vertex[1].Red   = 0xFFFF;
        object->vertex[1].Green = 0xFFFF;
        object->vertex[1].Blue  = 0x0000;
        object->vertex[1].Alpha = 0x0000;

        // Green
        object->vertex[2].x = 0;
        object->vertex[2].y = 0;
        object->vertex[2].Red   = 0x0000;
        object->vertex[2].Green = 0xFFFF;
        object->vertex[2].Blue  = 0x0000;
        object->vertex[2].Alpha = 0x0000;

        // Cyan
        object->vertex[3].x = 0;
        object->vertex[3].y = 0;
        object->vertex[3].Red   = 0x0000;
        object->vertex[3].Green = 0xFFFF;
        object->vertex[3].Blue  = 0xFFFF;
        object->vertex[3].Alpha = 0x0000;

        // Blue
        object->vertex[4].x = 0;
        object->vertex[4].y = 0;
        object->vertex[4].Red   = 0x0000;
        object->vertex[4].Green = 0x0000;
        object->vertex[4].Blue  = 0xFFFF;
        object->vertex[4].Alpha = 0x0000;

        // Magenta
        object->vertex[5].x = 0;
        object->vertex[5].y = 0;
        object->vertex[5].Red   = 0xFFFF;
        object->vertex[5].Green = 0x0000;
        object->vertex[5].Blue  = 0xFFFF;
        object->vertex[5].Alpha = 0x0000;

        // Center (White)
        object->vertex[6].x = 0;
        object->vertex[6].y = 0;
        object->vertex[6].Red   = 0xFFFF;
        object->vertex[6].Green = 0xFFFF;
        object->vertex[6].Blue  = 0xFFFF;
        object->vertex[6].Alpha = 0x0000;
    }

    {
        object->center.x = 0;
        object->center.y = 0;
    }

    {
        object->indicator_location.x = 0.0f;
        object->indicator_location.y = 0.0f;
    }

    object->indicator_radius_in_pixels = 5;

    object->tri_width = 0;
    object->tri_height = 0;

    object->we_are_tracking_mouse = FALSE;

    {
        HDC hdc = GetDC(hWnd);
        HDC hdcMem = CreateCompatibleDC(hdc); // Use DeleteDC() on this for cleanup

        object->hdcMem = hdcMem;
        object->offscreen_bitmap = CreateCompatibleBitmap(hdc, create_struct->cx, create_struct->cy);

        // No need to erase the new bitmap.  That will be done when actually PAINTing.

        ReleaseDC(hWnd, hdc);
    }
}

static void DestructInternalColorHexagonState(InternalColorHexagonState *object)
{
    assert(object);

    BOOL deleted;

    object->indicator_radius_in_pixels = 0;

    {
        object->indicator_location.x = NAN;
        object->indicator_location.y = NAN;
    }

    deleted = DeleteObject(object->offscreen_bitmap);
    object->offscreen_bitmap = 0;

    // What do we do if the bitmap isn't deleted?

    deleted = DeleteDC(object->hdcMem);
    object->hdcMem = 0;

    // What do we do if the DC isn't deleted?
}

static InternalColorHexagonState *NewInternalColorHexagonState(HWND hWnd, LPCREATESTRUCT create_struct)
{
    InternalColorHexagonState *internal_state = (InternalColorHexagonState *)malloc( sizeof(InternalColorHexagonState) );

    ConstructInternalColorHexagonState(internal_state, hWnd, create_struct);
    return internal_state;
}

static void DeleteInternalColorHexagonState(InternalColorHexagonState *object)
{
    DestructInternalColorHexagonState(object);
    free(object);
}

// Methods
void InternalColorHexagonState_SetSize(InternalColorHexagonState *object, SIZE new_window_size, HWND hWnd)
{
    assert(object);

    object->window_size = new_window_size;

    int  width = new_window_size.cx;
    int  height = new_window_size.cy;
    LONG height_2 = height / 2;
    LONG width_2  = width / 2;

    object->tri_width = width_2;

    LONG tri_width_2 = object->tri_width / 2;

    object->tri_height = (LONG)(SQRT_3_OVER_2 * object->tri_width);

    object->tri_height = min(object->tri_height, height_2);
    object->tri_width = (LONG)((object->tri_height / SQRT_3_OVER_2) + 0.5f);
    tri_width_2 = object->tri_width / 2;

    object->hexagon_size.cx = object->tri_width * 2;
    object->hexagon_size.cy = object->tri_height * 2;

    // The -1 is to center the hexagon in the window, since the window coordinates are 0-based
    object->center.x = width_2 - 1;
    object->center.y = height_2 - 1;

    // Center it!

    // Red
    object->vertex[0].x = object->center.x + object->tri_width;
    object->vertex[0].y = object->center.y;

    object->vertex[1].x = object->center.x + tri_width_2;
    object->vertex[1].y = object->center.y - object->tri_height;

    // Green
    object->vertex[2].x = object->center.x - tri_width_2;
    object->vertex[2].y = object->center.y - object->tri_height;

    object->vertex[3].x = object->center.x - object->tri_width;
    object->vertex[3].y = object->center.y;

    // Blue
    object->vertex[4].x = object->center.x - tri_width_2;
    object->vertex[4].y = object->center.y + object->tri_height;

    object->vertex[5].x = object->center.x + tri_width_2;
    object->vertex[5].y = object->center.y + object->tri_height;

    // Center (White)
    object->vertex[6].x = object->center.x;
    object->vertex[6].y = object->center.y;

    // Recreate the offscreen bitmap
    DeleteObject(object->offscreen_bitmap); // First, destroy the old bitmap and memory device context

    // Now recreate it...
    {
        HDC hdc = GetDC(hWnd);

        object->offscreen_bitmap = CreateCompatibleBitmap(hdc, width, height);

        ReleaseDC(hWnd, hdc);
    }

    ColorHexagonRenderToOffscreen(hWnd, object);
}

/** Converts NormalizedDeviceCoords to window coordinates (pixels) for the ColorHexagonGDI widget.
 * 
 *  @param object Pointer to the InternalColorHexagonState structure.
 *  @param coords The coordinates to convert.
 *
 *  @return The corresponding window coordinates.
 *
 *  @note We need this particular function because the hexagon does not necessarily fill the entire window.
 *        The hexagon is centered in the window, and the window may be larger than the hexagon.
 *        Therefore, we need to convert from unit coordinates to window coordinates, taking into account the center of the hexagon in the window.
 */
static POINT InternalColorHexagonState_NormalizedDeviceCoordsToWindowCoords(const InternalColorHexagonState *object, NormalizedDeviceCoords coords)
{
    assert(object);
    assert( NormalizedDeviceCoords_IsNormalized(coords) );

    // Convert the coords to window X/Y coordinates.  These can still be negative (since the original coords can be negative).
    POINT coords_as_window_coords = { .x = (LONG)((object->tri_width * coords.x) + 0.5f),
                                 .y = (LONG)((object->tri_height * coords.y) + 0.5f) };

    // Bring the coords into the window's coordinate system by adding the center of the hexagon in the window.
    POINT final_window_coords = { .x = object->center.x + coords_as_window_coords.x,
                                    .y = object->center.y + coords_as_window_coords.y };

    return final_window_coords;
}

static POINT InternalColorHexagonState_CurrentColorValueToWindowCoords(const InternalColorHexagonState *object)
{
    assert(object);

    UNITRGBTRIPLE    rgb_value  = UnitHSVTripleToUnitRGBTriple(object->color);

    // Calculate the unit_point in the normalized coordinate system of the hexagon.
    // The Value part of the HSV color will end up scaling the hexagon, so we need to account for that.
    UNITPOINT        unit_point = Multiply2x3MatrixByUnitRGBTriple(UNITRGB_TO_WIDGET_UNIT_XY_MATRIX,
                                                                   rgb_value);
    // The unit_point is scaled by the Value component of HSV,
    // so we need to bring it back to the original range of the hexagon by multiplying by 1/value.
    // Basically we are projecting the hexagon size back to the original size (value of 1.0),
    // since the hexagon is scaled by the Value component of HSV.
    FLOAT            inv_value = 1.0f / object->color.value;

    // Bring the unit_point back to the original, full, range of the hexagon by multiplying by 1/value.
    // This is because the hexagon is scaled by the Value component of HSV.
    NormalizedDeviceCoords unit_coords = { .x = unit_point.x * inv_value, .y = unit_point.y * inv_value };

    return InternalColorHexagonState_NormalizedDeviceCoordsToWindowCoords(object, unit_coords);
}

/** Converts window coordinates to normalized device coordinates.
 *
 * @param object Pointer to the InternalColorHexagonState structure
 * @param coords The window coordinate to convert
 *
 * @return The corresponding Normalized Device Coordinate for the given window coordinate.
 */
static NormalizedDeviceCoords InternalColorHexagonState_WindowCoordsToNormalizedDeviceCoords(const InternalColorHexagonState *object, POINT coords)
{
    assert(object);

    // Calculate the x,y coordinates via tri_width (half the width of the hexagon)
    // and tri_height (half the height of the hexagon)
    FLOAT unit_x = (FLOAT)(coords.x - object->center.x) / (FLOAT)object->tri_width;
    FLOAT unit_y = (FLOAT)(coords.y - object->center.y) / (FLOAT)object->tri_height;
    
    // Clamp the unit coordinates to the range [-1.0, 1.0] to ensure they are within the hexagon's bounds
    NormalizedDeviceCoords final_coords = { .x = Clamp(unit_x, -1.0f, 1.0f), .y = Clamp(unit_y, -1.0f, 1.0f) };

    return final_coords;
}

static UNITRGBTRIPLE InternalColorHexagonState_NormalizedDeviceCoordsToRGBUnitVectorPercentagesAtMaxHSVValue(const InternalColorHexagonState *object, NormalizedDeviceCoords coords)
{
    assert( NormalizedDeviceCoords_IsNormalized(coords) );

    // Given that:
    // x = r - 1/2 * g - 1/2 * b   (or simply x = r - 0.5 * (g + b) )
    //​ y = b − g

    // Specifically, every point along the grey axis:
    //  (r, g, b) + t(1, 1, 1)
    //
    // projects to the same (x, y).

    // The amount of grey is:
    // w = (r + g + b) / 3

    // The forward transformation matrix is:
    // | x |   | 1   -1/2 -1/2 |   | r |
    // | y | = | 0   -1    1   | * | g |
    // | w |   | 1/3  1/3  1/3 |   | b |

    // This matrix is invertible.

    // From:
    //
    //  y = b - g
    //
    //  we have
    //
    //  b = g + y
    //
    //  Substituting into
    //
    //  x = r - 1/2 * g - 1/2 * b  (simplified: x = r - 0.5 * (g + b) )
    //
    //  gives
    //
    //  x = r - g - y / 2
    //
    //  so:
    //
    //  r = x + g + y / 2
    //
    // Now use:
    //
    // w = (r + g + b) / 3
    //
    // We substitute r and b to get:
    //
    // w = (x + g + y / 2) + g + (g + y)
    //     -----------------------------
    //                  3
    //
    // and thus:
    //
    // 3w = x + 3 * g + ((3 * y) / 2)
    //
    // Thewrefore:
    //
    // g = w - x / 3 - y / 2
    // b = w - x / 3 + y / 2
    // r = w + (2 * x / 3)
    //
    // (where w is the grey component)

    // Now recover a family of solutions: (with w unknown)
    //
    // Rewrite as:
    //
    // (r, g, b) = ( 2 * x / 3, -1/3 * x - 1/2 * y, -1/3 * x + 1/2 * y ) + w(1, 1, 1)
    //
    // Let's call the first vector
    //
    // q = (qr, qg, qb)

    // Now constrain the solution to the RGB cube.
    //
    // The RGB cube is
    //
    // 0 ≤ r, g, b ≤ 1.0
    //
    // The family of solutions is a line parallel to
    //
    // (1, 1, 1)

    // You need to slide that line until it first hits the cube.
    //
    // For a color picker, the natural choice is the point where the maximum channel equals 1.
    //
    // Compute:
    //
    // qr =  2 * x / 3
    // qg = -1/3 * x - 1/2 * y
    // qb = -1/3 * x + 1/2 * y
    //
    // Then find
    //
    // m = max(qr, qg, qb)
    //
    // Choose w = 1 - m
    //
    // Then
    //
    // r = qr + w
    // g = qg + w
    // b = qb + w
    //
    // Since the largest component of q becomes exactly 1, the resulting RGB lies on the surface of the cube.

    FLOAT qr = 2.0f * coords.x / 3.0f;
    FLOAT qg = -coords.x / 3.0f - coords.y / 2.0f;
    FLOAT qb = -coords.x / 3.0f + coords.y / 2.0f;

    FLOAT w = 1.0f - UnitRGBTripleMaxComponent( ConstructUnitRGBTripleFromFloats(qr, qg, qb) );

    FLOAT r = qr + w;
    FLOAT g = qg + w;
    FLOAT b = qb + w;

    return ConstructUnitRGBTripleFromFloats( r, g, b );
}

static UNITHSVTRIPLE InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(const InternalColorHexagonState *object)
{
    assert(object);

    UNITRGBTRIPLE    rgbValue      = InternalColorHexagonState_NormalizedDeviceCoordsToRGBUnitVectorPercentagesAtMaxHSVValue(object, object->indicator_location);
    UNITHSVTRIPLE    hsvValue      = UnitRGBTripleToUnitHSVTriple(rgbValue);

    hsvValue.value = object->color.value; // Preserve the current Value component

    return hsvValue;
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
                     _TEXT("%s: WM_SIZE { Width: %d, Height: %d }\n"), ColorHexagonGDIClassName, width, height);
        OutputDebugString(buffer);
    }
#endif
    InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);

    if ( pState )
    {
        InternalColorHexagonState_SetSize(pState, (SIZE){ width, height }, hWnd);

        // We don't draw here.
        // We just change the size and then invalidate the window
        // to force a repaint.
        InvalidateRect(hWnd, NULL, TRUE);
    }
}

static void ColorHexagonNotifyValueChanged(HWND hWnd)
{
#if OUTPUT_DEBUG_INFO
    {
        _TCHAR buffer[128];

        _sntprintf_s(buffer,
                     _countof(buffer),
                     _TRUNCATE,
                     _TEXT("%s: CHM_VALUECHANGED\n"),
                     ColorHexagonGDIClassName);
        OutputDebugString(buffer);
    }
#endif
    NMHDR hdr = {
        .hwndFrom = hWnd,
        .idFrom = GetDlgCtrlID(hWnd),
        .code = CHM_VALUECHANGED
    };

    SendMessage( GetParent(hWnd), WM_NOTIFY, hdr.idFrom, (LPARAM)&hdr);
}

static void ColorHexagonDrawColorIndicator(InternalColorHexagonState *pState)
{
    assert(pState);

    const LONG radius = pState->indicator_radius_in_pixels;

    POINT   indicator_in_window_coords = InternalColorHexagonState_CurrentColorValueToWindowCoords(pState);
    HGDIOBJ oldBrush                   = SelectObject(pState->hdcMem, GetStockObject(WHITE_BRUSH));

    Ellipse(pState->hdcMem,
            indicator_in_window_coords.x - radius,
            indicator_in_window_coords.y - radius,
            indicator_in_window_coords.x + radius,
            indicator_in_window_coords.y + radius);
    SelectObject(pState->hdcMem, oldBrush);
}

static void ColorHexagonRenderToOffscreen(HWND hWnd, InternalColorHexagonState *pState)
{
    assert(pState);

    RECT    window_rect;
    HGDIOBJ oldBrush = SelectObject(pState->hdcMem, pState->offscreen_bitmap);

    GetClientRect(hWnd, &window_rect);

    // Erase the background of the window
    {
        HBRUSH  hbrBkGnd;

        hbrBkGnd = CreateSolidBrush( GetSysColor(COLOR_WINDOW) );
        FillRect(pState->hdcMem, &window_rect, hbrBkGnd);
        DeleteObject(hbrBkGnd);
    }

    // Render the hexagon
    {
        SetBkMode(pState->hdcMem, TRANSPARENT);

        // Use the state to draw the hexagon
        GradientFill(pState->hdcMem, (PTRIVERTEX)&(pState->vertex), 7, (PVOID)HexagonTriangles, 6, GRADIENT_FILL_TRIANGLE);

        // Draw the color indicator based on the current HSV color
        ColorHexagonDrawColorIndicator(pState);
    }
    SelectObject(pState->hdcMem, oldBrush);
}

ColorHexagonPaint(HWND hWnd, LPPAINTSTRUCT lpPS, InternalColorHexagonState *pState)
{
    // PAINTing means that we just copy the offscreen image to the visible window.
    //
    // NOTE: The actual underlying image is generated elsewhere.

    assert(pState);

    HBITMAP hbmOld = SelectObject(pState->hdcMem, pState->offscreen_bitmap);

    // Blt the changes to the screen DC
    BitBlt(lpPS->hdc,
           lpPS->rcPaint.left,
           lpPS->rcPaint.top,
           lpPS->rcPaint.right  - lpPS->rcPaint.left,
           lpPS->rcPaint.bottom - lpPS->rcPaint.top,
           pState->hdcMem,
           0,
           0,
           SRCCOPY);

    // Done with off-screen bitmap and DC, so reselect the previous DC
    SelectObject(pState->hdcMem, hbmOld);
}

static void ColorHexagonGDISetIndicatorLocationFromWindowCoords(HWND hWnd, InternalColorHexagonState *pState, POINT window_coordinates)
{
    assert(pState);

    NormalizedDeviceCoords widget_coords = InternalColorHexagonState_WindowCoordsToNormalizedDeviceCoords(pState, window_coordinates);

    pState->indicator_location.x = (FLOAT)widget_coords.x;
    pState->indicator_location.y = (FLOAT)widget_coords.y;
}

static void ColorHexagonHandleMouseLButtonDown(HWND hWnd, int xPos, int yPos, InternalColorHexagonState *pState)
{
    assert(pState);

    // Implementation for handling mouse down event
    pState->we_are_tracking_mouse = TRUE;
    SetCapture(hWnd); // We want to be sure to catch the LButtonUp event
    RECT    window_rect;

    GetClientRect(hWnd, &window_rect);

    POINT mouse_coords = { .x = xPos, .y = yPos };

    ColorHexagonGDISetIndicatorLocationFromWindowCoords(hWnd, pState, mouse_coords);

    UNITHSVTRIPLE hsvValue = InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(pState);

    ColorHexagonGDISetColor(hWnd, hsvValue);
}

static void ColorHexagonHandleMouseLButtonUp(HWND hWnd, int xPos, int yPos, InternalColorHexagonState *pState)
{
    assert(pState);

    // Implementation for handling mouse down event
    pState->we_are_tracking_mouse = FALSE;
    if ( GetCapture() == hWnd ) // If WE have captured the mouse, then release it
        ReleaseCapture();
}

static void ColorHexagonHandleMouseMove(HWND hWnd, int xPos, int yPos, InternalColorHexagonState *pState)
{
    assert(pState);

    // Implementation for handling mouse down event
    if ( pState->we_are_tracking_mouse )
    {
        RECT  window_rect;
        POINT mouse_coords = { .x = xPos, .y = yPos };

        GetClientRect(hWnd, &window_rect);

        ColorHexagonGDISetIndicatorLocationFromWindowCoords(hWnd, pState, mouse_coords);

        UNITHSVTRIPLE hsvValue = InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(pState);

        ColorHexagonGDISetColor(hWnd, hsvValue);
    }
}

static void ColorHexagonRecomputeVertexColors(InternalColorHexagonState *pState, PUNITHSVTRIPLE pColor)
{
    assert(pState);
    assert(pColor);
    assert(IsValidUnitHSVTriple(*pColor));

    // Red
    pState->vertex[0].Red   = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[0].Green = (COLOR16)(0x0000 * pColor->value);
    pState->vertex[0].Blue  = (COLOR16)(0x0000 * pColor->value);

    // Yellow
    pState->vertex[1].Red   = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[1].Green = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[1].Blue  = (COLOR16)(0x0000 * pColor->value);

    // Green
    pState->vertex[2].Red   = (COLOR16)(0x0000 * pColor->value);
    pState->vertex[2].Green = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[2].Blue  = (COLOR16)(0x0000 * pColor->value);

    // Cyan
    pState->vertex[3].Red   = (COLOR16)(0x0000 * pColor->value);
    pState->vertex[3].Green = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[3].Blue  = (COLOR16)(0xFFFF * pColor->value);

    // Blue
    pState->vertex[4].Red   = (COLOR16)(0x0000 * pColor->value);
    pState->vertex[4].Green = (COLOR16)(0x0000 * pColor->value);
    pState->vertex[4].Blue  = (COLOR16)(0xFFFF * pColor->value);

    // Magenta
    pState->vertex[5].Red   = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[5].Green = (COLOR16)(0x0000 * pColor->value);
    pState->vertex[5].Blue  = (COLOR16)(0xFFFF * pColor->value);

    // Center (White)
    pState->vertex[6].Red   = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[6].Green = (COLOR16)(0xFFFF * pColor->value);
    pState->vertex[6].Blue  = (COLOR16)(0xFFFF * pColor->value);
}

static void OnPaint(HWND hWnd, InternalColorHexagonState *pState)
{
    PAINTSTRUCT ps;

    BeginPaint(hWnd, &ps);

    ColorHexagonPaint(hWnd, &ps, pState);

    EndPaint(hWnd, &ps);
}

static LRESULT CALLBACK ColorHexagonWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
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
                         _TEXT("%s: WM_CREATE\n"), ColorHexagonGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        // Store any widget state needed here (i.e. SetWindowLongPtr for user data) if necessary
        {
            InternalColorHexagonState *pState = NewInternalColorHexagonState(hWnd, (LPCREATESTRUCT)lParam);

            SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)pState);
        }
        break;
    case WM_COMMAND:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_COMMAND\n"), ColorHexagonGDIClassName);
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
                         _TEXT("%s: WM_PAINT\n"), ColorHexagonGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);

            if ( pState )
                OnPaint(hWnd, pState);
        }
        break;
    case CHM_SETCOLOR:
        {
            PUNITHSVTRIPLE pColor = (PUNITHSVTRIPLE)lParam;

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: CHM_SETCOLOR { Hue: %f, Saturation: %f, Value: %f }\n"),
                             ColorHexagonGDIClassName,
                             pColor->hue,
                             pColor->saturation,
                             pColor->value);
                OutputDebugString(buffer);
            }
#endif
            {
                InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);

                if ( pState )
                {
                    FLOAT old_value = pState->color.value;

                    pState->color.hue        = pColor->hue;
                    pState->color.saturation = pColor->saturation;
                    pState->color.value      = pColor->value;

                    if ( old_value != pColor->value )
                    {
#if OUTPUT_DEBUG_INFO
                        {
                            _TCHAR buffer[128];

                            _sntprintf_s(buffer,
                                         _countof(buffer),
                                         _TRUNCATE,
                                         _TEXT("%s: CHM_SETCOLOR - Recomputing Hexagon Color because the Value has changed\n"),
                                         ColorHexagonGDIClassName);
                            OutputDebugString(buffer);
                        }
#endif
                        ColorHexagonRecomputeVertexColors(pState, pColor);
                    }

                    // Regenerate the buffered image.
                    //
                    // We MUST do this since the current color indicator might be different
                    // from what it was previously.
                    ColorHexagonRenderToOffscreen(hWnd, pState);

                    InvalidateRect(hWnd, NULL, TRUE); // Force a repaint with the new color
                    ColorHexagonNotifyValueChanged(hWnd);
                }
            }
        }
        break;
    case CHM_GETCOLOR:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);

            if ( pState )
            {
                *(PUNITHSVTRIPLE)lParam = pState->color;

#if OUTPUT_DEBUG_INFO
                {
                    _TCHAR buffer[64];

                    _sntprintf_s(buffer,
                                 _countof(buffer),
                                 _TRUNCATE,
                                 _TEXT("%s: CHM_GETCOLOR { Hue: %f, Saturation: %f, Value: %f }\n"),
                                 ColorHexagonGDIClassName,
                                 pState->color.hue,
                                 pState->color.saturation,
                                 pState->color.value);
                    OutputDebugString(buffer);
                }
#endif
            }
        }
        break;
    case WM_MOUSEMOVE:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_MOUSEMOVE { X: %d, Y: %d, TrackingMouse: %d }\n"),
                             ColorHexagonGDIClassName,
                             xPos,
                             yPos,
                             pState->we_are_tracking_mouse);
                OutputDebugString(buffer);
            }
#endif
            ColorHexagonHandleMouseMove(hWnd, xPos, yPos, pState);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONDOWN { X: %d, Y: %d }\n"),
                             ColorHexagonGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ColorHexagonHandleMouseLButtonDown(hWnd, xPos, yPos, pState);
        }
        break;
    case WM_LBUTTONUP:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONUP { X: %d, Y: %d }\n"),
                             ColorHexagonGDIClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
#endif
            ColorHexagonHandleMouseLButtonUp(hWnd, xPos, yPos, pState);
        }
        break;
    case WM_ACTIVATE:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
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
                             ColorHexagonGDIClassName,
                             state_buffer);
                OutputDebugString(buffer);
            }
#endif
            if ( (state == WA_INACTIVE) && pState->we_are_tracking_mouse )
                pState->we_are_tracking_mouse = FALSE;
        }
        break;
    case WM_DESTROY:
#if OUTPUT_DEBUG_INFO
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_DESTROY\n"), ColorHexagonGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            InternalColorHexagonState *pState = (InternalColorHexagonState *)GetWindowLongPtr(hWnd, GWLP_USERDATA);

            // It's OK to delete NULL, so we don't need to check if pState is NULL before deleting it.
            DeleteInternalColorHexagonState(pState);
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

ATOM ColorHexagonGDIRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = { };

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = ColorHexagonWndProc;
    wcex.hInstance = hInstance;
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszClassName = ColorHexagonGDIClassName;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);

    return RegisterClassEx(&wcex);
}

BOOL ColorHexagonGDIUnregisterClass(HINSTANCE hInstance)
{
    return UnregisterClass(ColorHexagonGDIClassName, hInstance);
}

void ColorHexagonGDISetColor(HWND hwnd, UNITHSVTRIPLE color)
{
    SendMessage(hwnd, CHM_SETCOLOR, 0, (LPARAM)&color);
}

UNITHSVTRIPLE ColorHexagonGDIGetColor(HWND hwnd)
{
    UNITHSVTRIPLE color;

    SendMessage(hwnd, CHM_GETCOLOR, 0, (LPARAM)&color);
    return color;
}
