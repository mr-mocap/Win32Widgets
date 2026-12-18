#pragma once

#include <Win32Widgets/Color.h>

#define CHM_SETCOLOR     (WM_USER + 1)
#define CHM_GETCOLOR     (WM_USER + 2)
#define CHM_VALUECHANGED (WM_USER + 3)

#ifdef __cplusplus
extern "C" {
#endif

extern const LPCWSTR ColorHexagonGDIClassName;

ATOM ColorHexagonGDIRegisterClass(HINSTANCE hInstance);

BOOL ColorHexagonGDIUnregisterClass(HINSTANCE hInstance);

void          ColorHexagonGDISetColor(HWND hwnd, UNITHSVTRIPLE color, BOOL callback);
UNITHSVTRIPLE ColorHexagonGDIGetColor(HWND hwnd);

#ifdef __cplusplus
}
#endif
