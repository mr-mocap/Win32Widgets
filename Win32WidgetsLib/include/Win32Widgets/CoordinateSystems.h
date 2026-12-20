#pragma once

#include "framework.h"
#include <windows.h>

/** @file
 *
 *  Defines various coordinate types and operations for working with them
 *
 *  @note Window Coordinates are in pixels, with (0,0) being the top-left corner of the window.
 *
 *  @note Widget Normalized Coordinates are in the range 0.0 to 1.0, with (0,0) being the top-left corner of the widget
 *        and (1,1) being the bottom-right corner of the widget.
 *
 *  @note Normalized Device Coordinates are in the range -1.0 to 1.0, with (0,0) being the center of the widget.
 *
 *  @hideincludegraph
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @name Types
 *  @{
 */

 /** Represents a point in normalized coordinates, with x and y values in the range 0.0 to 1.0.
  */
typedef struct _UNITPOINT
{
    FLOAT  x;
    FLOAT  y;
}       UNITPOINT,
       *PUNITPOINT,
  NEAR *NPUNITPOINT,
  FAR  *LPUNITPOINT,
        POINTF,
       *PPOINTF,
  NEAR *NPPOINTF,
  FAR  *LPPOINTF,
        WIDGETNORMALIZEDCOORDS,
       *PWIDGETNORMALIZEDCOORDS,
  NEAR *NPWIDGETNORMALIZEDCOORDS,
  FAR  *LPWIDGETNORMALIZEDCOORDS;

/** Represents normalized device coordinates in the range -1.0 to 1.0 for both x and y.
 */
typedef struct _NormalizedDeviceCoords
{
    FLOAT x;
    FLOAT y;
} NormalizedDeviceCoords;

/** Represents a 2x3 matrix of floating-point values.
 *
 *  @note The matrix is stored in column-major order, meaning that the last index corresponds to the components of a column.
 */
typedef struct _Matrix2x3F
{
    FLOAT m[3][2];
} Matrix2x3F;

typedef struct _ColumnVector3F
{
    FLOAT x;
    FLOAT y;
    FLOAT z;
} ColumnVector3F;
/// @}

/** @name Checks for Normalized Values
 *  @{
 */

/** Checks if a floating-point value is normalized (i.e., in the range 0.0 to 1.0)
 *  
 *  @param value The floating-point value to check
 * 
 *  @return TRUE if the value is normalized, FALSE otherwise
 */
BOOL FloatIsNormalized(FLOAT value);

/** Checks if a floating-point value is normalized (i.e., in the range 0.0 to 1.0)
 *  
 *  @param value The floating-point value to check
 * 
 *  @return TRUE if the value is normalized, FALSE otherwise
 */
BOOL FloatIsNormalizedDeviceCoordinate(FLOAT value);

BOOL NormalizedDeviceCoords_IsNormalized(NormalizedDeviceCoords object);
BOOL WidgetNormalizedCoords_IsNormalized(WIDGETNORMALIZEDCOORDS object);
/// @}

BOOL SizeIsPositive(SIZE window_size);

/** @name Coordinate Conversion Functions
 *  @{
 */
WIDGETNORMALIZEDCOORDS WindowCoordsToWidgetNormalizedCoords(POINT point, SIZE window_size);
POINT WidgetNormalizedCoordsToWindowCoords(WIDGETNORMALIZEDCOORDS coords, SIZE window_size);

NormalizedDeviceCoords WidgetNormalizedCoordsToNormalizedDeviceCoords(WIDGETNORMALIZEDCOORDS coords);
WIDGETNORMALIZEDCOORDS NormalizedDeviceCoordsToWidgetNormalizedCoords(NormalizedDeviceCoords coords);

NormalizedDeviceCoords WindowCoordsToNormalizedDeviceCoords(POINT point, SIZE window_size);
POINT NormalizedDeviceCoordsToWindowCoords(NormalizedDeviceCoords object, SIZE window_size);

POINTF Multiply2x3MatrixByColumnVector(Matrix2x3F left_matrix, ColumnVector3F vector);

SIZE ClientRectToSize(RECT window_rect);
/// @}

#ifdef __cplusplus
}
#endif
