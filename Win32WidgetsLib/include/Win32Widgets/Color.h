#pragma once

#include <Win32Widgets/framework.h>
#include <windows.h>

/** @file
 *
 *  Defines various color types and operations for working with them
 *
 *  @hideincludegraph
 */


#ifdef __cplusplus
extern "C" {
#endif

/** @name Types
 *  @{
 */

/** A structure representing an RGB color in the range 0.0 - 1.0
 */
typedef struct _UNITRGBTRIPLE
{
    FLOAT red;
    FLOAT green;
    FLOAT blue;
} UNITRGBTRIPLE, *PUNITRGBTRIPLE, NEAR *NPUNITRGBTRIPLE, FAR *FPUNITRGBTRIPLE;

typedef struct _Color16RGBTriple
{
    COLOR16 red;
    COLOR16 green;
    COLOR16 blue;
} Color16RGBTriple, *PColor16RGBTriple, NEAR *NPColor16RGBTriple, FAR *LPColor16RGBTriple;

/** A structure representing an HSV color in the range 0.0 - 1.0
 */
typedef struct _UNITHSVTRIPLE
{
    FLOAT hue;
    FLOAT saturation;
    FLOAT value;
} UNITHSVTRIPLE, *PUNITHSVTRIPLE, NEAR *NPUNITHSVTRIPLE, FAR *LPUNITHSVTRIPLE;
/// @}  [Types]


/* * @name Constants
 *  @{
 */
#define COLOR16_MAX 0xFFFF

#ifdef __cplusplus
#define UNITRGB_WHITE { .red = 1.0f, .green = 1.0f, .blue = 1.0f }
#define UNITRGB_BLACK { .red = 0.0f, .green = 0.0f, .blue = 0.0f }

#define UNITRGB_RED   { .red = 1.0f, .green = 0.0f, .blue = 0.0f }
#define UNITRGB_GREEN { .red = 0.0f, .green = 1.0f, .blue = 0.0f }
#define UNITRGB_BLUE  { .red = 0.0f, .green = 0.0f, .blue = 1.0f }

#define UNITRGB_CYAN    { .red = 0.0f, .green = 1.0f, .blue = 1.0f }
#define UNITRGB_MAGENTA { .red = 1.0f, .green = 0.0f, .blue = 1.0f }
#define UNITRGB_YELLOW  { .red = 1.0f, .green = 1.0f, .blue = 0.0f }
#else
#define UNITRGB_WHITE (UNITRGBTRIPLE){ .red = 1.0f, .green = 1.0f, .blue = 1.0f }

#define UNITRGB_RED   (UNITRGBTRIPLE){ .red = 1.0f, .green = 0.0f, .blue = 0.0f }
#define UNITRGB_GREEN (UNITRGBTRIPLE){ .red = 0.0f, .green = 1.0f, .blue = 0.0f }
#define UNITRGB_BLUE  (UNITRGBTRIPLE){ .red = 0.0f, .green = 0.0f, .blue = 1.0f }

#define UNITRGB_CYAN    (UNITRGBTRIPLE){ .red = 0.0f, .green = 1.0f, .blue = 1.0f }
#define UNITRGB_MAGENTA (UNITRGBTRIPLE){ .red = 1.0f, .green = 0.0f, .blue = 1.0f }
#define UNITRGB_YELLOW  (UNITRGBTRIPLE){ .red = 1.0f, .green = 1.0f, .blue = 0.0f }
#endif
/// @}

/** @name Constructors
 *  @{
 */
RGBTRIPLE     ConstructRGBTripleFromBytes(BYTE red, BYTE green, BYTE blue);

/** Constructs a unit RGB triple from floating-point values.
 * 
 *  @param red   The red component (0.0 - 1.0)
 *  @param green The green component (0.0 - 1.0)
 *  @param blue  The blue component (0.0 - 1.0)
 *
 *  @return The constructed unit RGB triple
 * 
 *  @note Values outside the range 0.0 - 1.0 will be clamped to that range
 */
UNITRGBTRIPLE ConstructUnitRGBTripleFromFloats(FLOAT red, FLOAT green, FLOAT blue);
/// @}  [Constructors]

/** @name Conversions
 *  @{
 */
UNITRGBTRIPLE RGBTripleToUnitRGBTriple(RGBTRIPLE rgb_color);

RGBTRIPLE     UnitRGBTripleToRGBTriple(UNITRGBTRIPLE rgb_color);

UNITRGBTRIPLE UnitHSVTripleToUnitRGBTriple(UNITHSVTRIPLE hsv_color);

UNITHSVTRIPLE UnitRGBTripleToUnitHSVTriple(UNITRGBTRIPLE rgb_color);

Color16RGBTriple UnitRGBTripleToColor16RGBTriple(UNITRGBTRIPLE rgb_color);
/// @}  [Conversions]

/** @name Validity Checking
 *  @{
 */

/** Determines whether a floating-point value is normalized.
 * 
 *  @param value The floating-point value to check.
 * 
 *  @return @c true if the value is normalized; otherwise, @c false.
 * 
 *  @note A normalized value is one that falls within the inclusive range of 0.0 to 1.0.
 */
BOOL IsNormalized(FLOAT value);

/** Checks whether a UNITRGBTRIPLE contains valid unit values.
 * 
 *  @param rgb The UNITRGBTRIPLE value to validate.
 * 
 *  @return @c true if the RGB triple is valid; otherwise, @c false.
 * 
 *  @note A normalized value is one that falls within the inclusive range of 0.0 to 1.0.
 */
BOOL IsValidUnitRGBTriple(UNITRGBTRIPLE rgb);

/** Checks whether a UNITHSVTRIPLE contains valid unit values.
 * 
 *  @param hsv The UNITHSVTRIPLE value to validate.
 * 
 *  @return @c true if the HSV triple is valid; otherwise, @c false.
 * 
 *  @note A normalized value is one that falls within the inclusive range of 0.0 to 1.0.
 */
BOOL IsValidUnitHSVTriple(UNITHSVTRIPLE hsv);
/// @}

/** @name Color Utilities
 *  @{
 */
FLOAT Clamp(FLOAT input, FLOAT lower_bound, FLOAT upper_bound);

FLOAT UnitRGBTripleMaxComponent(UNITRGBTRIPLE rgb_color);
FLOAT UnitRGBTripleMinComponent(UNITRGBTRIPLE rgb_color);
FLOAT UnitRGBTripleRange(UNITRGBTRIPLE rgb_color);
/// @}

#ifdef __cplusplus
}
#endif
