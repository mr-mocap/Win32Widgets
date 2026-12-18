#pragma once

#include <Win32Widgets/Color.h>

#define CSM_SETPERCENTAGE  (WM_USER + 4)
#define CSM_GETPERCENTAGE  (WM_USER + 5)
#define CSM_VALUECHANGED   (WM_USER + 6)

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _ColorScaleSample
{
    FLOAT         percentage;
    UNITRGBTRIPLE color;
} ColorScaleSample, *PColorScaleSample;

typedef struct _ColorScaleSamples
{
    INT count;
    ColorScaleSample sample[]; // Use the FAM (flexible array technique) introduced in C99
} ColorScaleSamples, *PColorScaleSamples;

extern const LPCWSTR ColorScaleGDIClassName;

ATOM ColorScaleGDIRegisterClass(HINSTANCE hInstance);
BOOL ColorScaleGDIUnregisterClass(HINSTANCE hInstance);

PColorScaleSamples ColorScaleGDINewSamples(INT sample_count);
PColorScaleSamples ColorScaleGDINewSamples_2Color(UNITRGBTRIPLE left_color, UNITRGBTRIPLE right_color);
PColorScaleSamples ColorScaleGDINewSamples_HueValues();

void ColorScaleGDIDeleteSamples(PColorScaleSamples samples);

FLOAT ColorScaleGDIGetScaleValue(HWND scale_window);
void  ColorScaleGDISetScaleValue(HWND scale_window, FLOAT percentage, BOOL callback);

void ColorScaleGDIUpdateSampleColors(HWND scale_window, PColorScaleSamples updated_samples);

#ifdef __cplusplus
}
#endif