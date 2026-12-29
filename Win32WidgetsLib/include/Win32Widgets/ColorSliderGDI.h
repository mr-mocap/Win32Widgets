#pragma once

#include <Win32Widgets/Color.h>

/** @file
 *
 *  Defines the PUBLIC interface to the ColorSliderGDI widget
 *
 *  @hideincludegraph
 */


/** @name ColorSliderGDI messages
 *  @{
 */
#define CSM_SETPERCENTAGE  (WM_USER + 4)
#define CSM_GETPERCENTAGE  (WM_USER + 5)
#define CSM_VALUECHANGED   (WM_USER + 6)
/// @}

#ifdef __cplusplus
extern "C" {
#endif

/** @name ColorSliderGDI public interface structures
 *  @{
 */

/** Represents a single "sample" in the color slider
 *  
 *  Combines an RGB color with a percentage.
 * 
 *  @note The @p percentage is a normalized float (0, 1)
 *  @note The @p color is a RGB triple of normalized floats
 */
typedef struct _ColorSliderSample
{
    FLOAT         percentage; ///< The percentage (0, 1) of the sample
    UNITRGBTRIPLE color; ///< The RGB color of the sample
} ColorSliderSample, *PColorSliderSample;

/** Represents an array of ColorScaleSample structures
 * 
 *  @note We will use the FAM (flexible array member) technique introduced in C99.
 *        Basically, the undwerlying array will BEGIN at the @p sample member and
 *        will consist of @p count elements.
 */
typedef struct _ColorSliderSamples
{
    INT count; ///< The number of elements in the array
    ColorSliderSample sample[]; ///< The array of data
} ColorSliderSamples, *PColorSliderSamples;
/// @}

/** The class name of the ColorSliderGDI widget
 * 
 *  @note This is stored as an external const
 *        variable.
 */
extern const LPCWSTR ColorSliderGDIClassName;

/** @name Widget Class Register/Unregister functions
 *  @{
 */
ATOM ColorSliderGDIRegisterClass(HINSTANCE hInstance);
BOOL ColorSliderGDIUnregisterClass(HINSTANCE hInstance);
/// @}

/** @name ColorSliderSample creation and deletion functions
 *  @{
 */

/** Create a new set of samples for the widget
 * 
 *  @param sample_count  The number of samples to allocate
 *
 *  @return A pointer to a @p ColorSliderSamples structure
 *
 *  @note This is not typically used, but exists for cases that
 *        are out of the ordinary should they arise.
 */
PColorSliderSamples ColorSliderGDINewSamples(INT sample_count);

/** Create a new set of two samples for the widget
 * 
 *  @param left_color  The color at 0%
 *  @param right_color The color at 100%
 *
 *  @return A pointer to a @p ColorSliderSamples structure
 */
PColorSliderSamples ColorSliderGDINewSamples_2Color(UNITRGBTRIPLE left_color, UNITRGBTRIPLE right_color);

/** Create a new set of samples for displaying Hues in the widget
 * 
 *  This creates the appropriate number of samples (7)
 *  to show the set of Hues in the HSV color space.
 *  The colors will have their individual samples set
 *  appropriately, with the percentages spaced evenly
 *  from 0% to 100%.
 * 
 *  @return A pointer to a @p ColorSliderSamples structure
 */
PColorSliderSamples ColorSliderGDINewSamples_HueValues();

/** Release the memory of the given @p samples
 * 
 *  @param samples 
 */
void ColorSliderGDIDeleteSamples(PColorSliderSamples samples);
/// @}

/*** @name Widget state manipulation functions
 *   @{
 */

/** Gets the widget's current percentage value
 * 
 *  @param slider_window The widget's window
 *
 *  @return The current slider value (0, 1)
 *
 *  @note A normalized FLOAT will be returned (0.0 to 1.0 range).
 */
FLOAT ColorSliderGDIGetSliderValue(HWND slider_window);

/** Sets the widget's current percentage value
 * 
 *  @param slider_window The widget's window
 *  @param percentage    The new value of the slider
 *  @param callback      Whether we should invoke a callback if the value is changed
 *
 *  @note The @p callback parameter is for having control over whether you
 *        want to invoke the underlying @c CSM_VALUECHANGED event to the
 *        parent window if the widget's slider value is actually changed.
 *
 *  @note The @p callback parameter is typically set to @c FALSE if the user is calling
 *        this in response to another widget's change and you are already in
 *        the callback of that other widget.  This will prevent the creation of
 *        a recursive callback loop from occurring.
 */
void  ColorSliderGDISetSliderValue(HWND slider_window, FLOAT percentage, BOOL callback);

/** Let's the widget know that the underlying colors have changed
 * 
 *  This will set the widget's underlying samples and then force
 *  a repaint of the widget so that the new colors will be displayed.
 * 
 *  @param slider_window   The widget to apply the changes to
 *  @param updated_samples A pointer to the, now updated, samples
 * 
 *  @note If the @p updated_samples already belong to the widget, then no
 *        copying actually happens.
 */
void ColorSliderGDIUpdateSampleColors(HWND slider_window, PColorSliderSamples updated_samples);
/// @}

#ifdef __cplusplus
}
#endif