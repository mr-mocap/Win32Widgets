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

typedef struct tagUNITPOINT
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

// -1 to 1 range for x and y, with (0,0) being the center of the widget
typedef struct tagWidgetUnitCoords
{
    FLOAT x;
    FLOAT y;
} NormalizedDeviceCoords;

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

WIDGETNORMALIZEDCOORDS WindowCoordsToWidgetNormalizedCoords(POINT point, SIZE window_size);
POINT WidgetNormalizedCoordsToWindowCoords(WIDGETNORMALIZEDCOORDS coords, SIZE window_size);

NormalizedDeviceCoords WidgetNormalizedCoordsToWidgetUnitCoords(WIDGETNORMALIZEDCOORDS coords);
WIDGETNORMALIZEDCOORDS WidgetUnitCoordsToWidgetNormalizedCoords(NormalizedDeviceCoords coords);

NormalizedDeviceCoords WindowCoordsToWidgetUnitCoords(POINT point, SIZE window_size);
POINT WidgetUnitCoordsToWindowCoords(NormalizedDeviceCoords object, SIZE window_size);

#ifdef __cplusplus
}
#endif
