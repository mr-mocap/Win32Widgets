#pragma once

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/** The class name of the ThumbWheelGDI widget
 * 
 *  @note This is stored as an external const variable.
 */
extern const LPCWSTR ThumbWheelGDIClassName;

/** @name Widget Class Register/Unregister functions
 *  @{
 */
ATOM ThumbWheelGDIRegisterClass(HINSTANCE hInstance);

BOOL ThumbWheelGDIUnregisterClass(HINSTANCE hInstance);
/// @}

#ifdef __cplusplus
}
#endif
