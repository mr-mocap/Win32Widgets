#pragma once

#include <Win32Widgets/Color.h>

#define CSM_VALUECHANGED (WM_USER + 3)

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
PColorScaleSamples ColorScaleGDINewSamples_6Color(UNITRGBTRIPLE color_one,
                                                  UNITRGBTRIPLE color_two,
                                                  UNITRGBTRIPLE color_three,
                                                  UNITRGBTRIPLE color_four,
                                                  UNITRGBTRIPLE color_five,
                                                  UNITRGBTRIPLE color_six);

void ColorScaleGDIDeleteSamples(PColorScaleSamples samples);

#ifdef __cplusplus
}
#endif