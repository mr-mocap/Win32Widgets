#include "Win32Widgets/CoordinateSystems.h"
#include <assert.h>
#include <math.h>


BOOL FloatIsNormalized(FLOAT value)
{
    return (value >= 0.0f && value <= 1.0f);
}

BOOL FloatIsNormalizedDeviceCoordinate(FLOAT value)
{
    return (value >= -1.0f && value <= 1.0f);
}

BOOL NormalizedDeviceCoords_IsNormalized(NormalizedDeviceCoords object)
{
    return FloatIsNormalizedDeviceCoordinate(object.x) &&
           FloatIsNormalizedDeviceCoordinate(object.y);
}

BOOL WidgetNormalizedCoords_IsNormalized(WIDGETNORMALIZEDCOORDS object)
{
    return FloatIsNormalized(object.x) && FloatIsNormalized(object.y);
}

BOOL SizeIsPositive(SIZE window_size)
{
    return (window_size.cx > 0 && window_size.cy > 0);
}

WIDGETNORMALIZEDCOORDS WindowCoordsToWidgetNormalizedCoords(POINT point, SIZE window_size)
{
    assert( SizeIsPositive(window_size) );

    return (WIDGETNORMALIZEDCOORDS){ .x = (FLOAT)point.x / (FLOAT)window_size.cx,
                                     .y = (FLOAT)point.y / (FLOAT)window_size.cy };
}

POINT WidgetNormalizedCoordsToWindowCoords(WIDGETNORMALIZEDCOORDS coords, SIZE window_size)
{
    assert( WidgetNormalizedCoords_IsNormalized(coords) );

    return (POINT) {
        .x = (LONG)((coords.x * window_size.cx) + 0.5f),
        .y = (LONG)((coords.y * window_size.cy) + 0.5f)
    };
}

NormalizedDeviceCoords WidgetNormalizedCoordsToNormalizedDeviceCoords(WIDGETNORMALIZEDCOORDS coords)
{
    return (NormalizedDeviceCoords) {
        .x = coords.x * 2.0f - 1.0f,
        .y = coords.y * 2.0f - 1.0f
    };
}

WIDGETNORMALIZEDCOORDS NormalizedDeviceCoordsToWidgetNormalizedCoords(NormalizedDeviceCoords coords)
{
    return (WIDGETNORMALIZEDCOORDS) {
        .x = (coords.x + 1.0f) * 0.5f,
        .y = (coords.y + 1.0f) * 0.5f
    };
}

NormalizedDeviceCoords WindowCoordsToNormalizedDeviceCoords(POINT point, SIZE window_size)
{
    assert( SizeIsPositive(window_size) );

    WIDGETNORMALIZEDCOORDS normalized_coords = WindowCoordsToWidgetNormalizedCoords(point, window_size);

    return WidgetNormalizedCoordsToNormalizedDeviceCoords(normalized_coords);
}

POINT NormalizedDeviceCoordsToWindowCoords(NormalizedDeviceCoords input_coords, SIZE window_size)
{
    assert( NormalizedDeviceCoords_IsNormalized(input_coords) );
    assert( SizeIsPositive(window_size) );

    WIDGETNORMALIZEDCOORDS normalized_coords = NormalizedDeviceCoordsToWidgetNormalizedCoords(input_coords);

    return WidgetNormalizedCoordsToWindowCoords(normalized_coords, window_size);
}

POINTF Multiply2x3MatrixByColumnVector(Matrix2x3F left_matrix, ColumnVector3F vector)
{
    POINTF scaled_first_column  = { .x = left_matrix.m[0][0] * vector.x, .y = left_matrix.m[0][1] * vector.x };
    POINTF scaled_second_column = { .x = left_matrix.m[1][0] * vector.y, .y = left_matrix.m[1][1] * vector.y };
    POINTF scaled_third_column  = { .x = left_matrix.m[2][0] * vector.z, .y = left_matrix.m[2][1] * vector.z };

    POINTF retval               = { .x = scaled_first_column.x + scaled_second_column.x + scaled_third_column.x,
                                    .y = scaled_first_column.y + scaled_second_column.y + scaled_third_column.y };

    return retval;
}

SIZE ClientRectToSize(RECT window_rect)
{
    return (SIZE) {
        .cx = window_rect.right - window_rect.left + 1,
        .cy = window_rect.bottom - window_rect.top + 1
    };
}
