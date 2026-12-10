#pragma once

#include <Win32Widgets/Color.h>

#define CSM_VALUECHANGED (WM_USER + 3)

#ifdef __cplusplus
extern "C" {
#endif

extern const LPCWSTR ColorScaleGDIClassName;

ATOM ColorScaleGDIRegisterClass(HINSTANCE hInstance);

BOOL ColorScaleGDIUnregisterClass(HINSTANCE hInstance);

#ifdef __cplusplus
}
#endif