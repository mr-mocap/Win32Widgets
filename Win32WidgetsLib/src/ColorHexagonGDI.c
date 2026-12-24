#include <Win32Widgets/ColorHexagonGDI.h>
#include <Win32Widgets/CoordinateSystems.h>
#include <Win32Widgets/MathConstants.h>
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <limits.h>


/** @file */

#define OUTPUT_DEBUG_INFO !NDEBUG
#define RETRIEVE_USER_DATA(hwnd) ((PInternalColorHexagonState)GetWindowLongPtr(hwnd, GWLP_USERDATA))

#define HEXAGON_MIN_WIDTH  30
#define HEXAGON_MIN_HEIGHT 30

// Color Constants
#define RED_UNITRGBTRIPLE   (UNITRGBTRIPLE){ 1.0f, 0.0f, 0.0f }
#define GREEN_UNITRGBTRIPLE (UNITRGBTRIPLE){ 0.0f, 1.0f, 0.0f }
#define BLUE_UNITRGBTRIPLE  (UNITRGBTRIPLE){ 0.0f, 0.0f, 1.0f }
#define YELLOW_UNITRGBTRIPLE (UNITRGBTRIPLE){ 1.0f, 1.0f, 0.0f }
#define CYAN_UNITRGBTRIPLE (UNITRGBTRIPLE){ 0.0f, 1.0f, 1.0f }
#define MAGENTA_UNITRGBTRIPLE (UNITRGBTRIPLE){ 1.0f, 0.0f, 1.0f }
#define WHITE_UNITRGBTRIPLE (UNITRGBTRIPLE){ 1.0f, 1.0f, 1.0f }


// For GradientFill
#pragma comment(lib, "Msimg32")

// Here, even though we refer to a matrix in row x column,
// we lay out a matrix in column-major order (i.e. last index is
// the components of a column) in memory (since those are the basis vectors)

/** @name Internal Structures
 *  @{
 */

/** The Callback structure used in the ColorHexagonGDISetColor mechanism
 * 
 *  @see ColorHexagonGDISetColor
 */
typedef struct _SetHexagonColorMessage
{
    UNITHSVTRIPLE new_color;
    BOOL          callback;
} SetHexagonColorMessage, *PSetHexagonColorMessage;

/** This is the part of the model that is generic and non-window-system specific
 * 
 *  This is used to hold the general state of the widget in a way that
 *  is independent of any windowing system specifics.
 */
typedef struct _ColorHexagonPart
{
    UNITHSVTRIPLE          color;
    NormalizedDeviceCoords indicator_location;
    BOOL                   we_are_tracking_mouse;
    FLOAT                  indicator_radius;
} ColorHexagonPart, *PColorHexagonPart;

/** This is the part of the model specific for a windowing system
 * 
 *  This holds data necessary for performing operations within a
 *  windowing system.
 */
typedef struct _GDIPart
{
    TRIVERTEX vertex[7];
    POINT     hex_outline[7];
    POINT     center;
    SIZE      window_size;
    SIZE      hexagon_size;
    LONG      tri_width;
    LONG      tri_height;
    HDC       hdcMem;
    HBITMAP   offscreen_bitmap;
    INT       indicator_radius_in_pixels;
    HPEN      indicator_outline_white_pen;
    HPEN      indicator_outline_black_pen;
    HBRUSH    indicator_fill_brush;
    HBRUSH    background_brush;
    HPEN      hexagon_outline_pen;
} GDIPart, *PGDIPart;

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
typedef struct _InternalColorHexagonState
{
    ColorHexagonPart generic_model;
    GDIPart          window_model;
} InternalColorHexagonState, *PInternalColorHexagonState;

/// @}

// Function Declarations
void ColorHexagonRenderToOffscreen(HWND , PInternalColorHexagonState);

/** @name Static Global Variables
 *
 * @{
 */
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
/// @}

static NormalizedDeviceCoords ConvertRGBToNormalizedDeviceCoords(UNITRGBTRIPLE rgb)
{
    POINTF result = Multiply2x3MatrixByColumnVector(UNITRGB_TO_WIDGET_UNIT_XY_MATRIX, (ColumnVector3F){ .x = rgb.red, .y = rgb.green, .z = rgb.blue });

    return (NormalizedDeviceCoords) { .x = result.x, .y = result.y };
}

static void ConstructColorHexagonPart(PColorHexagonPart object)
{
    assert(object);

    // White
    object->color = UnitRGBTripleToUnitHSVTriple( ConstructUnitRGBTripleFromFloats(1.0f, 1.0f, 1.0f) );

    {
        // White is at the center, so just set the indicator location to the center of the hexagon (0, 0)
        object->indicator_location.x = 0.0f;
        object->indicator_location.y = 0.0f;
    }
    object->we_are_tracking_mouse = FALSE;
    object->indicator_radius = 3.0f;
}

static Color16RGBTriple ScaleColor16(Color16RGBTriple color, FLOAT scale)
{
    Color16RGBTriple scaled_color = {
        .red   = (COLOR16)(color.red   * scale),
        .green = (COLOR16)(color.green * scale),
        .blue  = (COLOR16)(color.blue  * scale)
    };

    return scaled_color;
}

static void ConstructGDIPart(PGDIPart object, LPCREATESTRUCT create_struct, HWND hWnd, INT indicator_radius, UNITHSVTRIPLE default_color)
{
    assert(object);

    {
        // ASSUME: White is the default color

        {
            // Red
            Color16RGBTriple red_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(RED_UNITRGBTRIPLE), default_color.value );

            object->vertex[0].x = 0;
            object->vertex[0].y = 0;
            object->vertex[0].Red   = red_color.red;
            object->vertex[0].Green = red_color.green;
            object->vertex[0].Blue  = red_color.blue;
            object->vertex[0].Alpha = 0x0000;
        }

        {
            // Yellow
            Color16RGBTriple yellow_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(YELLOW_UNITRGBTRIPLE), default_color.value );

            object->vertex[1].x = 0;
            object->vertex[1].y = 0;
            object->vertex[1].Red   = yellow_color.red;
            object->vertex[1].Green = yellow_color.green;
            object->vertex[1].Blue  = yellow_color.blue;
            object->vertex[1].Alpha = 0x0000;
        }

        {
            // Green
            Color16RGBTriple green_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(GREEN_UNITRGBTRIPLE), default_color.value );

            object->vertex[2].x = 0;
            object->vertex[2].y = 0;
            object->vertex[2].Red   = green_color.red;
            object->vertex[2].Green = green_color.green;
            object->vertex[2].Blue  = green_color.blue;
            object->vertex[2].Alpha = 0x0000;
        }

        {
            // Cyan
            Color16RGBTriple cyan_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(CYAN_UNITRGBTRIPLE), default_color.value );

            object->vertex[3].x = 0;
            object->vertex[3].y = 0;
            object->vertex[3].Red   = cyan_color.red;
            object->vertex[3].Green = cyan_color.green;
            object->vertex[3].Blue  = cyan_color.blue;
            object->vertex[3].Alpha = 0x0000;
        }

        {
            // Blue
            Color16RGBTriple blue_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(BLUE_UNITRGBTRIPLE), default_color.value );

            object->vertex[4].x = 0;
            object->vertex[4].y = 0;
            object->vertex[4].Red   = blue_color.red;
            object->vertex[4].Green = blue_color.green;
            object->vertex[4].Blue  = blue_color.blue;
            object->vertex[4].Alpha = 0x0000;
        }

        {
            // Magenta
            Color16RGBTriple magenta_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(MAGENTA_UNITRGBTRIPLE), default_color.value );

            object->vertex[5].x = 0;
            object->vertex[5].y = 0;
            object->vertex[5].Red   = magenta_color.red;
            object->vertex[5].Green = magenta_color.green;
            object->vertex[5].Blue  = magenta_color.blue;
            object->vertex[5].Alpha = 0x0000;
        }

        {
            // Center (White)
            Color16RGBTriple white_color = ScaleColor16( UnitRGBTripleToColor16RGBTriple(WHITE_UNITRGBTRIPLE), default_color.value );

            object->vertex[6].x = 0;
            object->vertex[6].y = 0;
            object->vertex[6].Red   = white_color.red;
            object->vertex[6].Green = white_color.green;
            object->vertex[6].Blue  = white_color.blue;
            object->vertex[6].Alpha = 0x0000;
        }
    }
    {
        POINT origin = { .x = 0, .y = 0 };

        for ( int i = 0; i < 7; ++i )
            object->hex_outline[i] = origin;
    }

    {
        object->center.x = 0;
        object->center.y = 0;
    }

    object->tri_width = 0;
    object->tri_height = 0;

    {
        HDC hdc = GetDC(hWnd);
        HDC hdcMem = CreateCompatibleDC(hdc); // Use DeleteDC() on this for cleanup

        object->hdcMem = hdcMem;
        object->offscreen_bitmap = CreateCompatibleBitmap(hdc, create_struct->cx, create_struct->cy);

        // No need to erase the new bitmap.  That will be done when actually PAINTing.

        ReleaseDC(hWnd, hdc);
    }
    object->indicator_radius_in_pixels = (INT)(indicator_radius + 0.5f); // Round float UP

    // NOTE: We COULD use stock objects of WHITE_PEN & BLACK_PEN, but lets leave
    //       it so we can potentially change the pen width in the future.
    object->indicator_outline_white_pen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    object->indicator_outline_black_pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));

    object->indicator_fill_brush = GetStockObject(HOLLOW_BRUSH);
    object->hexagon_outline_pen = GetStockObject(WHITE_PEN);
    object->background_brush = GetSysColorBrush(COLOR_WINDOW);
}

static void DestructColorHexagonPart(PColorHexagonPart object)
{
    assert(object);

    // Set to "invalid" values

    object->color.hue = NAN;
    object->color.saturation = NAN;
    object->color.value = NAN;

    object->indicator_location.x = NAN;
    object->indicator_location.y = NAN;

    object->we_are_tracking_mouse = FALSE;

    object->indicator_radius = NAN;
}

static void DestructGDIPart(PGDIPart object)
{
    assert(object);

    object->center.x = -1;
    object->center.y = -1;

    object->window_size.cx = -1;
    object->window_size.cy = -1;

    object->hexagon_size.cx = -1;
    object->hexagon_size.cy = -1;

    object->tri_width = -1;
    object->tri_height = -1;

    object->indicator_radius_in_pixels = -1;

    {
        POINT origin = { .x = 0, .y = 0 };

        for ( int i = 0; i < 7; ++i )
            object->hex_outline[i] = origin;
    }

    BOOL deleted;

    deleted = DeleteObject(object->offscreen_bitmap);
    object->offscreen_bitmap = 0;

    // What do we do if the offscreen_bitmap isn't deleted?

    {
        DeletePen(object->indicator_outline_white_pen);
        object->indicator_outline_white_pen = 0;

        DeletePen(object->indicator_outline_black_pen);
        object->indicator_outline_black_pen = 0;

        // NOTE: We DO NOT DELETE this brush because it is a stock object in GDI
        object->indicator_fill_brush = 0;
        object->hexagon_outline_pen = 0;
        object->background_brush = 0;
    }

    deleted = DeleteDC(object->hdcMem);
    object->hdcMem = 0;

    // What do we do if the hdcMem isn't deleted?
}

static void ConstructInternalColorHexagonState(PInternalColorHexagonState object, HWND hWnd, LPCREATESTRUCT create_struct)
{
    assert(object);

    ConstructColorHexagonPart(&object->generic_model);
    ConstructGDIPart(&object->window_model, create_struct, hWnd, (INT)object->generic_model.indicator_radius, object->generic_model.color);
}

static void DestructInternalColorHexagonState(PInternalColorHexagonState object)
{
    assert(object);

    DestructColorHexagonPart(&object->generic_model);
    DestructGDIPart(&object->window_model);
}

static PInternalColorHexagonState NewInternalColorHexagonState(HWND hWnd, LPCREATESTRUCT create_struct)
{
    PInternalColorHexagonState internal_state = (InternalColorHexagonState *)malloc( sizeof(InternalColorHexagonState) );

    ConstructInternalColorHexagonState(internal_state, hWnd, create_struct);
    return internal_state;
}

static void DeleteInternalColorHexagonState(PInternalColorHexagonState object)
{
    DestructInternalColorHexagonState(object);
    free(object);
}

// Methods
void InternalColorHexagonState_SetSize(PInternalColorHexagonState object, SIZE new_window_size, HWND hWnd)
{
    assert(object);

    if ( new_window_size.cx % 2 == 0 )
        new_window_size.cx -= 1;
    if ( new_window_size.cy % 2 == 0 )
        new_window_size.cy -= 1;

    object->window_model.window_size = new_window_size;

    int  width = new_window_size.cx;
    int  height = new_window_size.cy;

    LONG height_2 = height / 2;
    LONG width_2  = width / 2;

    object->window_model.tri_width = width_2;

    LONG tri_width_2 = object->window_model.tri_width / 2;

    object->window_model.tri_height = (LONG)(SQRT_3_OVER_2 * object->window_model.tri_width);

    object->window_model.tri_height = min(object->window_model.tri_height, height_2);
    object->window_model.tri_width = (LONG)((object->window_model.tri_height / SQRT_3_OVER_2) + 0.5f);
    tri_width_2 = object->window_model.tri_width / 2;

    object->window_model.hexagon_size.cx = object->window_model.tri_width * 2;
    object->window_model.hexagon_size.cy = object->window_model.tri_height * 2;

    // The -1 is to center the hexagon in the window, since the window coordinates are 0-based
    object->window_model.center.x = width_2 - 1;
    object->window_model.center.y = height_2 - 1;

    // Center it!

    // Red
    object->window_model.vertex[0].x = object->window_model.center.x + object->window_model.tri_width;
    object->window_model.vertex[0].y = object->window_model.center.y;

    object->window_model.vertex[1].x = object->window_model.center.x + tri_width_2;
    object->window_model.vertex[1].y = object->window_model.center.y - object->window_model.tri_height;

    // Green
    object->window_model.vertex[2].x = object->window_model.center.x - tri_width_2;
    object->window_model.vertex[2].y = object->window_model.center.y - object->window_model.tri_height;

    object->window_model.vertex[3].x = object->window_model.center.x - object->window_model.tri_width;
    object->window_model.vertex[3].y = object->window_model.center.y;

    // Blue
    object->window_model.vertex[4].x = object->window_model.center.x - tri_width_2;
    object->window_model.vertex[4].y = object->window_model.center.y + object->window_model.tri_height;

    object->window_model.vertex[5].x = object->window_model.center.x + tri_width_2;
    object->window_model.vertex[5].y = object->window_model.center.y + object->window_model.tri_height;

    // Center (White)
    object->window_model.vertex[6].x = object->window_model.center.x;
    object->window_model.vertex[6].y = object->window_model.center.y;

    // Hex Outline
    {
        // Red
        object->window_model.hex_outline[0].x = object->window_model.vertex[0].x;
        object->window_model.hex_outline[0].y = object->window_model.vertex[0].y;

        // Yellow
        object->window_model.hex_outline[1].x = object->window_model.vertex[1].x;
        object->window_model.hex_outline[1].y = object->window_model.vertex[1].y;

        // Green
        object->window_model.hex_outline[2].x = object->window_model.vertex[2].x;
        object->window_model.hex_outline[2].y = object->window_model.vertex[2].y;

        // Cyan
        object->window_model.hex_outline[3].x = object->window_model.vertex[3].x;
        object->window_model.hex_outline[3].y = object->window_model.vertex[3].y;

        // Blue
        object->window_model.hex_outline[4].x = object->window_model.vertex[4].x;
        object->window_model.hex_outline[4].y = object->window_model.vertex[4].y;

        // Magenta
        object->window_model.hex_outline[5].x = object->window_model.vertex[5].x;
        object->window_model.hex_outline[5].y = object->window_model.vertex[5].y;

        // Red again
        object->window_model.hex_outline[6].x = object->window_model.vertex[0].x;
        object->window_model.hex_outline[6].y = object->window_model.vertex[0].y;
    }

    // Recreate the offscreen bitmap
    DeleteObject(object->window_model.offscreen_bitmap); // First, destroy the old bitmap and memory device context

    // Now recreate it...
    {
        HDC hdc = GetDC(hWnd);

        object->window_model.offscreen_bitmap = CreateCompatibleBitmap(hdc, width, height);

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
 *  @note We NEED THIS PARTICULAR FUNCTION because the hexagon does not necessarily fill the entire window.
 *        The hexagon is centered in the window, and the window may be larger than the hexagon.
 *        Therefore, we need to convert from unit coordinates to window coordinates, taking into account the center of the hexagon in the window.
 *        Also, the returned coordinates will always be INSIDE the hexagon.
 */
static POINT InternalColorHexagonState_NormalizedDeviceCoordsToWindowCoords(const PInternalColorHexagonState object, NormalizedDeviceCoords coords)
{
    assert(object);
    assert( NormalizedDeviceCoords_IsNormalized(coords) );

    // Convert the coords to window X/Y coordinates.  These can still be negative (since the original coords can be negative).
    POINT coords_as_window_coords = { .x = (LONG)((object->window_model.tri_width * coords.x) + 0.5f),
                                      .y = (LONG)((object->window_model.tri_height * coords.y) + 0.5f) };

    // Bring the coords into the window's coordinate system by adding the center of the hexagon in the window.
    POINT final_window_coords = { .x = object->window_model.center.x + coords_as_window_coords.x,
                                  .y = object->window_model.center.y + coords_as_window_coords.y };

    return final_window_coords;
}

static POINT InternalColorHexagonState_CurrentColorValueToWindowCoords(const PInternalColorHexagonState object)
{
    assert(object);

    UNITRGBTRIPLE    rgb_value  = UnitHSVTripleToUnitRGBTriple(object->generic_model.color);

    // Calculate the unit_point in the normalized coordinate system of the hexagon.
    // The Value part of the HSV color will end up scaling the hexagon, so we need to account for that.
    NormalizedDeviceCoords coords = ConvertRGBToNormalizedDeviceCoords(rgb_value);

    // The unit_point is scaled by the Value component of HSV,
    // so we need to bring it back to the original range of the hexagon by multiplying by 1/value.
    // Basically we are projecting the hexagon size back to the original size (value of 1.0),
    // since the hexagon is scaled by the Value component of HSV.
    if ( object->generic_model.color.value == 0.0f )
    {
        // SPECIAL CASE!
        // 
        // DON'T scale up the, now infinitessimally small, hexagon!
        // Just keep the values from Hue & Saturation.
        return NormalizedDeviceCoordsToWindowCoords(coords, object->window_model.window_size);
    }

    // Normal calculations now...
    {
        FLOAT            inv_value = 1.0f / object->generic_model.color.value;

        // Bring the unit_point back to the original, full, range of the hexagon by multiplying by 1/value.
        // This is because the hexagon is scaled by the Value component of HSV.
        NormalizedDeviceCoords unit_coords = { .x = coords.x * inv_value, .y = coords.y * inv_value };

        return InternalColorHexagonState_NormalizedDeviceCoordsToWindowCoords(object, unit_coords);
    }
}

/** Converts window coordinates to normalized device coordinates.
 *
 * @param object Pointer to the InternalColorHexagonState structure
 * @param coords The window coordinate to convert
 *
 * @return The corresponding Normalized Device Coordinate for the given window coordinate.
 */
static NormalizedDeviceCoords InternalColorHexagonState_WindowCoordsToNormalizedDeviceCoords(const PInternalColorHexagonState object, POINT coords)
{
    assert(object);

    // Calculate the x,y coordinates via tri_width (half the width of the hexagon)
    // and tri_height (half the height of the hexagon)
    FLOAT unit_x = (FLOAT)(coords.x - object->window_model.center.x) / (FLOAT)object->window_model.tri_width;
    FLOAT unit_y = (FLOAT)(coords.y - object->window_model.center.y) / (FLOAT)object->window_model.tri_height;
    
    // Clamp the unit coordinates to the range [-1.0, 1.0] to ensure they are within the hexagon's bounds
    NormalizedDeviceCoords final_coords = { .x = Clamp(unit_x, -1.0f, 1.0f), .y = Clamp(unit_y, -1.0f, 1.0f) };

    return final_coords;
}

static UNITRGBTRIPLE InternalColorHexagonState_NormalizedDeviceCoordsToRGBUnitVectorPercentagesAtMaxHSVValue(const PInternalColorHexagonState object, NormalizedDeviceCoords coords)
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

static UNITHSVTRIPLE InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(const PInternalColorHexagonState object)
{
    assert(object);

    UNITRGBTRIPLE    rgbValue = InternalColorHexagonState_NormalizedDeviceCoordsToRGBUnitVectorPercentagesAtMaxHSVValue(object,
                                                                                                                        object->generic_model.indicator_location);
    UNITHSVTRIPLE    hsvValue = UnitRGBTripleToUnitHSVTriple(rgbValue);

    hsvValue.value = object->generic_model.color.value; // Preserve the current Value component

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
    PInternalColorHexagonState pState = RETRIEVE_USER_DATA(hWnd);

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
        .idFrom = GetDlgCtrlID(hWnd), // Just in case this is part of some larger widget
        .code = CHM_VALUECHANGED
    };

    SendMessage( GetParent(hWnd), WM_NOTIFY, hdr.idFrom, (LPARAM)&hdr);
}

static void ColorHexagonDrawColorIndicator(PInternalColorHexagonState object)
{
    assert(object);

    const LONG radius = object->window_model.indicator_radius_in_pixels;
    const BOOL use_white_pen = object->generic_model.color.value < 0.5f;
    const HPEN pen_to_use    = (use_white_pen) ? object->window_model.indicator_outline_white_pen :
                                                 object->window_model.indicator_outline_black_pen;

    POINT   indicator_in_window_coords = InternalColorHexagonState_CurrentColorValueToWindowCoords(object);
    HPEN    oldPen    = SelectPen(object->window_model.hdcMem, pen_to_use);
    HGDIOBJ oldBrush  = SelectBrush(object->window_model.hdcMem, object->window_model.indicator_fill_brush);

    // Win32 EXCLUDES the bottom-right coords, so we need to increase
    // that by one in each direction to INCLUDE that in the final circle.
    Ellipse(object->window_model.hdcMem,
            indicator_in_window_coords.x - radius,
            indicator_in_window_coords.y - radius,
            indicator_in_window_coords.x + radius + 1,
            indicator_in_window_coords.y + radius + 1);
    SelectObject(object->window_model.hdcMem, oldBrush);
    SelectObject(object->window_model.hdcMem, oldPen);
}

static void ColorHexagonRenderToOffscreen(HWND hWnd, PInternalColorHexagonState object)
{
    assert(object);

    RECT    window_rect;
    HGDIOBJ oldBrush = SelectObject(object->window_model.hdcMem, object->window_model.offscreen_bitmap);

    GetClientRect(hWnd, &window_rect);

    // Erase the background of the window
    FillRect(object->window_model.hdcMem, &window_rect, object->window_model.background_brush);

    // Render the hexagon
    {
        SetBkMode(object->window_model.hdcMem, TRANSPARENT);

        // Use the state to draw the hexagon
        GradientFill(object->window_model.hdcMem,
                     (PTRIVERTEX)&(object->window_model.vertex), 7,
                     (PVOID)HexagonTriangles, 6,
                     GRADIENT_FILL_TRIANGLE);

        // Draw the hexagon outline
        SelectPen(object->window_model.hdcMem, object->window_model.hexagon_outline_pen);
        Polyline(object->window_model.hdcMem, object->window_model.hex_outline, 7);

        // Draw the color indicator based on the current HSV color
        ColorHexagonDrawColorIndicator(object);
    }
    SelectObject(object->window_model.hdcMem, oldBrush);
}

static void ColorHexagonPaint(HWND hWnd, LPPAINTSTRUCT lpPS, const PInternalColorHexagonState object)
{
    // PAINTing means that we just copy the offscreen image to the visible window.
    //
    // NOTE: The actual underlying image is generated elsewhere.

    assert(object);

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
}

static void ColorHexagonGDISetIndicatorLocationFromWindowCoords(HWND hWnd, PInternalColorHexagonState object, POINT window_coordinates)
{
    assert(object);

    object->generic_model.indicator_location = InternalColorHexagonState_WindowCoordsToNormalizedDeviceCoords(object, window_coordinates);
}

static void ColorHexagonHandleMouseLButtonDown(HWND hWnd, int xPos, int yPos, PInternalColorHexagonState object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = TRUE;
    SetCapture(hWnd); // We want to be sure to catch the LButtonUp event
    RECT    window_rect;

    GetClientRect(hWnd, &window_rect);

    POINT mouse_coords = { .x = xPos, .y = yPos };

    ColorHexagonGDISetIndicatorLocationFromWindowCoords(hWnd, object, mouse_coords);

    UNITHSVTRIPLE hsvValue = InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(object);

    ColorHexagonGDISetColor(hWnd, hsvValue, TRUE);
}

static void ColorHexagonHandleMouseLButtonUp(HWND hWnd, int xPos, int yPos, PInternalColorHexagonState object)
{
    assert(object);

    // Implementation for handling mouse down event
    object->generic_model.we_are_tracking_mouse = FALSE;
    if ( GetCapture() == hWnd ) // If WE have captured the mouse, then release it
        ReleaseCapture();
}

static void ColorHexagonHandleMouseMove(HWND hWnd, int xPos, int yPos, PInternalColorHexagonState object)
{
    assert(object);

    // Implementation for handling mouse down event
    if ( object->generic_model.we_are_tracking_mouse )
    {
        ColorHexagonGDISetIndicatorLocationFromWindowCoords(hWnd, object, (POINT){ .x = xPos, .y = yPos });

        UNITHSVTRIPLE hsvValue = InternalColorHexagonState_IndicatorLocationToUnitHSVTriple(object);

        ColorHexagonGDISetColor(hWnd, hsvValue, TRUE);
    }
}

static void ColorHexagonRecomputeVertexColors(PGDIPart object, UNITHSVTRIPLE new_color)
{
    assert(object);
    assert(IsValidUnitHSVTriple(new_color));

    // Red
    object->vertex[0].Red   = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[0].Green = (COLOR16)(0x0000 * new_color.value);
    object->vertex[0].Blue  = (COLOR16)(0x0000 * new_color.value);

    // Yellow
    object->vertex[1].Red   = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[1].Green = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[1].Blue  = (COLOR16)(0x0000 * new_color.value);

    // Green
    object->vertex[2].Red   = (COLOR16)(0x0000 * new_color.value);
    object->vertex[2].Green = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[2].Blue  = (COLOR16)(0x0000 * new_color.value);

    // Cyan
    object->vertex[3].Red   = (COLOR16)(0x0000 * new_color.value);
    object->vertex[3].Green = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[3].Blue  = (COLOR16)(USHRT_MAX * new_color.value);

    // Blue
    object->vertex[4].Red   = (COLOR16)(0x0000 * new_color.value);
    object->vertex[4].Green = (COLOR16)(0x0000 * new_color.value);
    object->vertex[4].Blue  = (COLOR16)(USHRT_MAX * new_color.value);

    // Magenta
    object->vertex[5].Red   = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[5].Green = (COLOR16)(0x0000 * new_color.value);
    object->vertex[5].Blue  = (COLOR16)(USHRT_MAX * new_color.value);

    // Center (White)
    object->vertex[6].Red   = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[6].Green = (COLOR16)(USHRT_MAX * new_color.value);
    object->vertex[6].Blue  = (COLOR16)(USHRT_MAX * new_color.value);
}

static void OnPaint(HWND hWnd, const PInternalColorHexagonState object)
{
    PAINTSTRUCT ps;

    BeginPaint(hWnd, &ps);

    ColorHexagonPaint(hWnd, &ps, object);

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
            InternalColorHexagonState *object = NewInternalColorHexagonState(hWnd, (LPCREATESTRUCT)lParam);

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
                             _TEXT("%s: WM_DPICHANGED\n"), ColorHexagonGDIClassName);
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
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);

            if ( object )
                OnPaint(hWnd, object);
        }
        break;
    case CHM_SETCOLOR:
        {
            PSetHexagonColorMessage pMsg = (PSetHexagonColorMessage)lParam;

#if OUTPUT_DEBUG_INFO
            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: CHM_SETCOLOR { Hue: %f, Saturation: %f, Value: %f }\n"),
                             ColorHexagonGDIClassName,
                             pMsg->new_color.hue,
                             pMsg->new_color.saturation,
                             pMsg->new_color.value);
                OutputDebugString(buffer);
            }
#endif
            {
                PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);

                if ( object )
                {
                    FLOAT old_value = object->generic_model.color.value;

                    object->generic_model.color = pMsg->new_color;

                    if ( old_value != pMsg->new_color.value )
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
                        ColorHexagonRecomputeVertexColors(&object->window_model, pMsg->new_color);
                    }

                    // Regenerate the buffered image.
                    //
                    // We MUST do this since the current color indicator might be different
                    // from what it was previously.
                    ColorHexagonRenderToOffscreen(hWnd, object);

                    InvalidateRect(hWnd, NULL, TRUE); // Force a repaint with the new color

                    if ( pMsg->callback )
                        ColorHexagonNotifyValueChanged(hWnd);
                }
            }
        }
        break;
    case CHM_GETCOLOR:
        {
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);

            if ( object )
            {
                *(PUNITHSVTRIPLE)lParam = object->generic_model.color;

#if OUTPUT_DEBUG_INFO
                {
                    _TCHAR buffer[64];

                    _sntprintf_s(buffer,
                                 _countof(buffer),
                                 _TRUNCATE,
                                 _TEXT("%s: CHM_GETCOLOR { Hue: %f, Saturation: %f, Value: %f }\n"),
                                 ColorHexagonGDIClassName,
                                 object->generic_model.color.hue,
                                 object->generic_model.color.saturation,
                                 object->generic_model.color.value);
                    OutputDebugString(buffer);
                }
#endif
            }
        }
        break;
    case WM_MOUSEMOVE:
        {
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);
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
                             object->generic_model.we_are_tracking_mouse);
                OutputDebugString(buffer);
            }
#endif
            ColorHexagonHandleMouseMove(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);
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
            ColorHexagonHandleMouseLButtonDown(hWnd, xPos, yPos, object);
        }
        break;
    case WM_LBUTTONUP:
        {
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);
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
            ColorHexagonHandleMouseLButtonUp(hWnd, xPos, yPos, object);
        }
        break;
    case WM_ACTIVATE:
        {
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);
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
            if ( (state == WA_INACTIVE) && object->generic_model.we_are_tracking_mouse )
                object->generic_model.we_are_tracking_mouse = FALSE;
        }
        break;
    case WM_WINDOWPOSCHANGING:
        {
            LPWINDOWPOS lpWPos = (LPWINDOWPOS)lParam;

            if ( (lpWPos->cx <= HEXAGON_MIN_WIDTH) || (lpWPos->cy <= HEXAGON_MIN_HEIGHT) )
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
                         _TEXT("%s: WM_DESTROY\n"), ColorHexagonGDIClassName);
            OutputDebugString(buffer);
        }
#endif
        {
            PInternalColorHexagonState object = RETRIEVE_USER_DATA(hWnd);

            // It's OK to delete NULL, so we don't need to check if pState is NULL before deleting it.
            DeleteInternalColorHexagonState(object);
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
    wcex.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wcex.lpszClassName = ColorHexagonGDIClassName;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);

    return RegisterClassEx(&wcex);
}

BOOL ColorHexagonGDIUnregisterClass(HINSTANCE hInstance)
{
    return UnregisterClass(ColorHexagonGDIClassName, hInstance);
}

void ColorHexagonGDISetColor(HWND hwnd, UNITHSVTRIPLE color, BOOL callback)
{
    SetHexagonColorMessage cb_data = {
        .new_color = color,
        .callback = callback
    };

    SendMessage(hwnd, CHM_SETCOLOR, 0, (LPARAM)&cb_data);
}

UNITHSVTRIPLE ColorHexagonGDIGetColor(HWND hwnd)
{
    UNITHSVTRIPLE color;

    SendMessage(hwnd, CHM_GETCOLOR, 0, (LPARAM)&color);
    return color;
}
