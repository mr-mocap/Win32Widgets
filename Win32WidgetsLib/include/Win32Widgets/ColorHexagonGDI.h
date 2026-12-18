#pragma once

#include <Win32Widgets/Color.h>

/** @file
 *
 *  Defines the PUBLIC interface to the ColorHexagonGDI widget
 *
 *  @hideincludegraph
 */


/** @name ColorHexagonGDI messages
 *  @{
 */
#define CHM_SETCOLOR     (WM_USER + 1)
#define CHM_GETCOLOR     (WM_USER + 2)
#define CHM_VALUECHANGED (WM_USER + 3)
/// @}

#ifdef __cplusplus
extern "C" {
#endif

/** The class name of the ColorHexagonGDI widget
 * 
 *  @note This is stored as an external const
 *        variable.
 */
extern const LPCWSTR ColorHexagonGDIClassName;

/** @name Widget Class Register/Unregister functions
 *  @{
 */
ATOM ColorHexagonGDIRegisterClass(HINSTANCE hInstance);

BOOL ColorHexagonGDIUnregisterClass(HINSTANCE hInstance);
/// @}

/*** @name Widget state manipulation functions
 *   @{
 */

/** Sets the widget's current color
 * 
 *  @param hwnd     The widget's window
 *  @param color    The new color for the widget to be set to
 *  @param callback Whether we should invoke a callback if the value is changed
 *
 *  @note The @p callback parameter is for having control over whether you
 *        want to invoke the underlying @c CSM_VALUECHANGED event to the
 *        parent window if the widget's scale value is actually changed.
 *
 *  @note The @p callback parameter is typically set to @c FALSE if the user is calling
 *        this in response to another widget's change and you are already in
 *        the callback of that other widget.  This will prevent the creation of
 *        a recursive callback loop from occurring.
 */
void          ColorHexagonGDISetColor(HWND hwnd, UNITHSVTRIPLE color, BOOL callback);

/** Gets the widget's current color
 * 
 *  @param hwnd The widget's window
 *
 *  @return The current color stored in the widget
 */
UNITHSVTRIPLE ColorHexagonGDIGetColor(HWND hwnd);
/// @}

#ifdef __cplusplus
}
#endif
