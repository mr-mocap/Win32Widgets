#include "ColorHexagon.h"
#include <wingdi.h>
#include <windowsx.h>
#include <tchar.h>
#include <stdio.h>
#include <cmath>
#include <cassert>
#include <numbers>
#include <algorithm>


#define RETRIEVE_USER_DATA(hwnd) ((InternalColorHexagonState *)GetWindowLongPtr(hwnd, GWLP_USERDATA))


// For GradientFill
#pragma comment(lib, "Msimg32")

// Here, even though we refewr to a matrix in row x column,
// we lay out a matrix in column-major order (i.e. last index is
// the components of a column) in memory (since those are the basis vectors)

typedef struct tagUNITPOINT
{
    FLOAT  x;
    FLOAT  y;
} UNITPOINT, *PUNITPOINT, NEAR *NPUNITPOINT, FAR *LPUNITPOINT, POINTF, *PPOINTF, NEAR *NPPOINTF, FAR *LPPOINTF;

struct Matrix2x3F
{
    FLOAT m[3][2];
};

struct Matrix3x3F
{
    FLOAT m[3][3];
};

struct Vector3F
{
    FLOAT v[3];
};

// -1 to 1 range for x and y, with (0,0) being the center of the widget
struct WidgetUnitCoords
{
    FLOAT x;
    FLOAT y;
};

static const float SQRT_2_INV = 1.0f / std::numbers::sqrt2_v<float>;
static const float SQRT_3_INV = 1.0f / std::numbers::sqrt3_v<float>;
static const float SQRT3_OVER_2 = 1.7320508075688772f / 2.0f;
static const float TWO_PI       = 2.0f * std::numbers::pi_v<float>;

// We note that given the defined matrix, then:
// x = r - 1/2 * g - 1/2 * b
// y = b - g
static const Matrix2x3F UNITRGB_TO_WIDGET_UNIT_XY_MATRIX = {
     1.0f,  0.0f,
    -0.5f, -1.0f,
    -0.5f,  1.0f
};

static POINTF Multiply2x3MatrixByUnitRGBTriple(Matrix2x3F left_matrix, UNITRGBTRIPLE vector_3x1)
{
    POINTF scaled_red_column   = { .x = left_matrix.m[0][0] * vector_3x1.red,   .y = left_matrix.m[0][1] * vector_3x1.red };
    POINTF scaled_green_column = { .x = left_matrix.m[1][0] * vector_3x1.green, .y = left_matrix.m[1][1] * vector_3x1.green };
    POINTF scaled_blue_column  = { .x = left_matrix.m[2][0] * vector_3x1.blue,  .y = left_matrix.m[2][1] * vector_3x1.blue };

    return { .x = scaled_red_column.x + scaled_green_column.x + scaled_blue_column.x,
             .y = scaled_red_column.y + scaled_green_column.y + scaled_blue_column.y
           };
}

static Vector3F MultiplyMatrixVector(const Matrix3x3F &matrix, const Vector3F &vector)
{
    Vector3F result = { 0.0f, 0.0f, 0.0f };

    for ( int row = 0; row < 3; ++row )
    {
        for ( int col = 0; col < 3; ++col )
        {
            result.v[row] += matrix.m[col][row] * vector.v[col];
        }
    }
    return result;
}

static float DotProduct(POINT our_vector, POINT reference_vector)
{
    return (float)(our_vector.x * reference_vector.x + our_vector.y * reference_vector.y);
}

struct InternalColorHexagonState
{
    static const GRADIENT_TRIANGLE glTriangle[6];

    UNITHSVTRIPLE color = { .hue = 0.0f, .saturation = 0.0f, .value = 1.0f }; // Default to white
    TRIVERTEX     vertex[7] = { };
    POINT         center = { 0, 0 };
    LONG          tri_width = 0;
    LONG          tri_height = 0;
    bool          we_are_tracking_mouse = false;

    void setSize(int width, int height)
    {
        LONG height_2 = height / 2;
        LONG width_2 = width / 2;

        tri_width = width_2;

        LONG tri_width_2 = tri_width / 2;

        tri_height = (LONG)(SQRT3_OVER_2 * tri_width);

        tri_height = min(tri_height, height_2);
        tri_width = (LONG)(tri_height / SQRT3_OVER_2);
        tri_width_2 = tri_width / 2;

        center.x = width_2;
        center.y = height_2;

        // Center it!

        // Red
        vertex[0] = { .x = center.x + tri_width,   .y = center.y,              .Red = 0xFFFF, .Green = 0x0000, .Blue = 0x0000, .Alpha = 0x0000 };

        vertex[1] = { .x = center.x + tri_width_2, .y = center.y - tri_height, .Red = 0xFFFF, .Green = 0xFFFF, .Blue = 0x0000, .Alpha = 0x0000 };

        // Green
        vertex[2] = { .x = center.x - tri_width_2, .y = center.y - tri_height, .Red = 0x0000, .Green = 0xFFFF, .Blue = 0x0000, .Alpha = 0x0000 };

        vertex[3] = { .x = center.x - tri_width,   .y = center.y,              .Red = 0x0000, .Green = 0xFFFF, .Blue = 0xFFFF, .Alpha = 0x0000 };

        // Blue
        vertex[4] = { .x = center.x - tri_width_2, .y = center.y + tri_height, .Red = 0x0000, .Green = 0x0000, .Blue = 0xFFFF, .Alpha = 0x0000 };

        vertex[5] = { .x = center.x + tri_width_2, .y = center.y + tri_height, .Red = 0xFFFF, .Green = 0x0000, .Blue = 0xFFFF, .Alpha = 0x0000 };

        // Center (White)
        vertex[6] = { .x = center.x,               .y = center.y,              .Red = 0xFFFF, .Green = 0xFFFF, .Blue = 0xFFFF, .Alpha = 0x0000 };
    }

    POINT colorValueToWidgetXYCoords() const
    {
        UNITRGBTRIPLE    rgb_value          = UnitHSVTripleToUnitRGBTriple(color);
        UNITPOINT        widget_unit_coords = Multiply2x3MatrixByUnitRGBTriple(UNITRGB_TO_WIDGET_UNIT_XY_MATRIX,
                                                                               rgb_value);

        return widgetUnitCoordsToWidgetXYCoords( { .x = widget_unit_coords.x, .y = widget_unit_coords.y } );
    }

    POINT widgetUnitCoordsToWidgetXYCoords(WidgetUnitCoords coords) const
    {
        POINT indicator_location = { .x = (LONG)std::roundf(tri_width  * coords.x),
                                     .y = (LONG)std::roundf(tri_height * coords.y) };
        POINT indicator_from_center = { .x = center.x + indicator_location.x,
                                        .y = center.y + indicator_location.y };

        return indicator_from_center;
    }

    // Convert widget pixel coordinates to unit widget coordinates in the range of -1.0 to 1.0, with (0,0) being the center of the widget
    WidgetUnitCoords widgetXYCoordsToUnitWidgetCoords(POINT coords) const
    {
        FLOAT unit_x = (FLOAT)(coords.x - center.x) / (FLOAT)tri_width;
        FLOAT unit_y = (FLOAT)(coords.y - center.y) / (FLOAT)tri_height;

        return { std::clamp(unit_x, -1.0f, 1.0f), std::clamp(unit_y, -1.0f, 1.0f) };
    }

    UNITRGBTRIPLE widgetUnitCoordsToRGBUnitVectorPercentagesAtMaxHSVValue(WidgetUnitCoords coords) const
    {
        assert(coords.x >= -1.0f);
        assert(coords.x <=  1.0f);
        assert(coords.y >= -1.0f);
        assert(coords.y <=  1.0f);

        // Given that:
        // x = r - 1/2 * g - 1/2 * b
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
        //  x = r - 1/2 * g - 1/2 * b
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

        FLOAT w = 1.0f - UnitRGBTripleMaxComponent( { .red = qr, .green = qg, .blue = qb } );

        FLOAT r = qr + w;
        FLOAT g = qg + w;
        FLOAT b = qb + w;

        return { .red = r, .green = g, .blue = b };
    }

    UNITHSVTRIPLE widgetXYCoordsToUnitHSVTriple(POINT point)
    {
        WidgetUnitCoords widget_coords = widgetXYCoordsToUnitWidgetCoords(point);
        UNITRGBTRIPLE    rgbValue      = widgetUnitCoordsToRGBUnitVectorPercentagesAtMaxHSVValue(widget_coords);
        UNITHSVTRIPLE    hsvValue      = UnitRGBTripleToUnitHSVTriple(rgbValue);

        hsvValue.value = color.value; // Preserve the current value (brightness) component

        return hsvValue;
    }

    PTRIVERTEX vertexData() const
    {
        return (PTRIVERTEX)&vertex;
    }

    static PVOID triangleData()
    {
        return (PVOID)glTriangle;
    }
};

const GRADIENT_TRIANGLE InternalColorHexagonState::glTriangle[6] = {
    { 0, 1, 6 },
    { 1, 2, 6 },
    { 2, 3, 6 },
    { 3, 4, 6 },
    { 4, 5, 6 },
    { 5, 0, 6 }
};

const LPCWSTR ColorHexagonClassName = _TEXT("ColorHexagon");

static void OnSize(HWND hwnd, UINT state, int width, int height)
{
    // Debug printing the size change
    {
        _TCHAR buffer[64];

        _sntprintf_s(buffer,
                     _countof(buffer),
                     _TRUNCATE,
                     _TEXT("%s: OnSize - Width: %d, Height: %d\n"), ColorHexagonClassName, width, height);
        OutputDebugString(buffer);
    }

    InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hwnd);

    if ( pState )
    {
        pState->setSize(width, height);
        InvalidateRect(hwnd, nullptr, TRUE); // We don't draw here.  We just change the size and then invalidate the window to force a repaint.
    }
}

static void DrawColorIndicator(HDC hdc, InternalColorHexagonState *pState)
{
    const LONG radius = 5; // Radius of the indicator circle

    POINT indicator_from_center = pState->colorValueToWidgetXYCoords();
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(WHITE_BRUSH));

    Ellipse(hdc,
            indicator_from_center.x - radius,
            indicator_from_center.y - radius,
            indicator_from_center.x + radius,
            indicator_from_center.y + radius);
    SelectObject(hdc, oldBrush);
}

static void ColorHexagonHandleMouseLButtonDown(HWND hWnd, int xPos, int yPos, InternalColorHexagonState *pState)
{
    // Implementation for handling mouse down event
    pState->we_are_tracking_mouse = true;

    UNITHSVTRIPLE hsvValue = pState->widgetXYCoordsToUnitHSVTriple( { .x = xPos, .y = yPos } );

    ColorHexagonSetColor(hWnd, hsvValue);
}

static void ColorHexagonHandleMouseLButtonUp(HWND hWnd, int xPos, int yPos, InternalColorHexagonState *pState)
{
    // Implementation for handling mouse down event
    pState->we_are_tracking_mouse = false;
}

static void ColorHexagonHandleMouseMove(HWND hWnd, int xPos, int yPos, InternalColorHexagonState *pState)
{
    // Implementation for handling mouse down event
    if ( pState->we_are_tracking_mouse )
    {
        UNITHSVTRIPLE hsvValue = pState->widgetXYCoordsToUnitHSVTriple( { .x = xPos, .y = yPos } );

        ColorHexagonSetColor(hWnd, hsvValue);
    }
}

static LRESULT CALLBACK ColorHexagonWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch ( message )
    {
    case WM_CREATE:
        // Debug Print
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_CREATE\n"), ColorHexagonClassName);
            OutputDebugString(buffer);
        }
        // Store any widget state needed here (i.e. SetWindowLongPtr for user data) if necessary
        {
            InternalColorHexagonState *pState = new InternalColorHexagonState();

            SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)pState);
        }
        break;
    case WM_COMMAND:
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_COMMAND\n"), ColorHexagonClassName);
            OutputDebugString(buffer);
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
    case WM_PAINT:
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_PAINT\n"), ColorHexagonClassName);
            OutputDebugString(buffer);
        }
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            if ( pState )
            {
                // Use the state to draw the hexagon
                GradientFill(hdc, pState->vertexData(), 7, pState->triangleData(), 6, GRADIENT_FILL_TRIANGLE);

                // Draw the color indicator based on the current HSV color
                DrawColorIndicator(hdc, pState);
            }
            EndPaint(hWnd, &ps);
        }
        break;
    case CHM_SETCOLOR:
        {
            PUNITHSVTRIPLE pColor = (PUNITHSVTRIPLE)lParam;

            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: CHM_SETCOLOR { Hue: %f, Saturation: %f, Value: %f }\n"),
                             ColorHexagonClassName,
                             pColor->hue,
                             pColor->saturation,
                             pColor->value);
                OutputDebugString(buffer);
            }
            {
                InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);

                if ( pState )
                {
                    pState->color = *pColor;
                    InvalidateRect(hWnd, nullptr, TRUE); // Force a repaint with the new color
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

                {
                    _TCHAR buffer[64];

                    _sntprintf_s(buffer,
                                 _countof(buffer),
                                 _TRUNCATE,
                                 _TEXT("%s: CHM_GETCOLOR { Hue: %f, Saturation: %f, Value: %f }\n"),
                                 ColorHexagonClassName,
                                 pState->color.hue,
                                 pState->color.saturation,
                                 pState->color.value);
                    OutputDebugString(buffer);
                }
            }
        }
        break;
    case WM_MOUSEMOVE:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

            {
                _TCHAR buffer[128];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_MOUSEMOVE { X: %d, Y: %d, TrackingMouse: %d }\n"),
                             ColorHexagonClassName,
                             xPos,
                             yPos,
                             pState->we_are_tracking_mouse);
                OutputDebugString(buffer);
            }
            ColorHexagonHandleMouseMove(hWnd, xPos, yPos, pState);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONDOWN { X: %d, Y: %d }\n"),
                             ColorHexagonClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
            ColorHexagonHandleMouseLButtonDown(hWnd, xPos, yPos, pState);
        }
        break;
    case WM_LBUTTONUP:
        {
            InternalColorHexagonState *pState = RETRIEVE_USER_DATA(hWnd);
            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

            {
                _TCHAR buffer[64];

                _sntprintf_s(buffer,
                             _countof(buffer),
                             _TRUNCATE,
                             _TEXT("%s: WM_LBUTTONUP { X: %d, Y: %d }\n"),
                             ColorHexagonClassName,
                             xPos,
                             yPos);
                OutputDebugString(buffer);
            }
            ColorHexagonHandleMouseLButtonUp(hWnd, xPos, yPos, pState);
        }
        break;
    case WM_DESTROY:
        {
            _TCHAR buffer[64];

            _sntprintf_s(buffer,
                         _countof(buffer),
                         _TRUNCATE,
                         _TEXT("%s: WM_DESTROY\n"), ColorHexagonClassName);
            OutputDebugString(buffer);
        }
        {
            InternalColorHexagonState *pState = (InternalColorHexagonState *)GetWindowLongPtr(hWnd, GWLP_USERDATA);

            // It's OK to delete nullptr, so we don't need to check if pState is nullptr before deleting it.
            delete pState;
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

extern "C" {

ATOM ColorHexagonRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = {};

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = ColorHexagonWndProc;
    wcex.hInstance = hInstance;
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszClassName = ColorHexagonClassName;

    return RegisterClassEx(&wcex);
}

BOOL ColorHexagonUnregisterClass(HINSTANCE hInstance)
{
    return UnregisterClass(ColorHexagonClassName, hInstance);
}

void ColorHexagonSetColor(HWND hwnd, UNITHSVTRIPLE color)
{
    SendMessage(hwnd, CHM_SETCOLOR, 0, (LPARAM)&color);
}

UNITHSVTRIPLE ColorHexagonGetColor(HWND hwnd)
{
    UNITHSVTRIPLE color;

    SendMessage(hwnd, CHM_GETCOLOR, 0, (LPARAM)&color);
    return color;
}

}
