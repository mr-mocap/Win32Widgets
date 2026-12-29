# Win32Widgets

A collection of hand-coded GUI widgets implemented using the Win32 C API.

## Widgets

### ColorHexagonGDI

A color picker widget that displays an RGB color as a hexagonal color space.
                 
![ColorHexagon](ColorHexagon.png)

#### Behavior

The widget holds a current color in HSV color format.

The hexagon is drawn with the hue and saturation of the current color, with the entire surface of the hexagon representing
the same value (brightness) of the current color.

There is no way to change the value (brightness) of the current color using this widget.

The current color is indicated by a small circle (the indicator) that is drawn on top of the hexagon.

Using the mouse to select a color will clip the color to the hexagon, so that the current color is always a valid color in the hexagon.

It is impossible to set the current color to a color that is not in the hexagon.

##### User Setting the current color with the mouse

- Clicking on the hexagon with the left mouse button
    - Sets the current color to the color at the mouse location
    - Moves the indicator to the new color location, which should be where the user clicked
    - Sends a `CHM_VALUECHANGED` message to the parent window if the color is actually changed
    - Sets the mouse to a CAPTURED state

- Releasing the left mouse button
    - Releases the mouse capture
    - Stops moving the indicator

- While in a CAPTURED state
    - Dragging the mouse with the left mouse button held down will set the current color to the color at the mouse location and send a `CHM_VALUECHANGED` message

###### Win32 API

- `ColorHexagonGDIClassName`: The name of the ColorHexagonGDI window class
- `ATOM ColorHexagonGDIRegisterClass(HINSTANCE hInstance)`: Registers the ColorHexagonGDI window class
- `BOOL ColorHexagonGDIUnregisterClass(HINSTANCE hInstance)`: Unregisters the ColorHexagonGDI window class
- `void ColorHexagonGDISetColor(HWND hwnd, UnitHSVTriple color)`: Sets the current color of the ColorHexagon widget
- `UNITHSVTRIPLE ColorHexagonGDIGetColor(HWND hwnd)`: Gets the current color of the ColorHexagon widget

###### Messages

- `CHM_SETCOLOR`
- `CHM_GETCOLOR`
- `CHM_VALUECHANGED`

### ColorSliderGDI

A slider widget that represents a value from 0.0 - 1.0.  Samples are associated with the widget and allow
for a particular color to be set at a particular percentage.

Below are two examples of possible configurations of the slider:

![ColorSliderHue](ColorSliderHue.png) This shows "Hues"

![ColorSliderTwoColor](ColorSliderTwoColor.png) This shows two colors, one at each end

#### Behavior

The widget holds a percentage value from 0.0 to 1.0.

The user can define an HSV color at various percentages of choice during widget creation, with 2 example
functions for the most common cases (for showing Hues of a color and for showing a color at each end).

The widget will linearly interpolate the colors at the defined percentages when drawn.

The current value of the widget will be shown with an indicator.

The colored part of the widget will be a sub-rectangle of the window and represent the 0.0 to 1.0 range.

###### Win32 API

- `ColorSliderGDIClassName`: The name of the ColorScaleGDI window class
- `ATOM ColorSliderGDIRegisterClass(HINSTANCE hInstance)`: Registers the ColorSliderGDI window class
- `BOOL ColorSliderGDIUnregisterClass(HINSTANCE hInstance)`: Unregisters the ColorSliderGDI window class
- `PColorSliderSamples ColorSliderGDINewSamples(INT sample_count)`: Creates a set of samples for the widget
- `PColorSliderSamples ColorSliderGDINewSamples_2Color(UNITRGBTRIPLE left_color, UNITRGBTRIPLE right_color)`: Creates 2 samples for the widget
- `PColorSliderSamples ColorSliderGDINewSamples_HueValues()`: Creates samples for displaying Hues in the HSV color space (7 samples. 6 colors, but the last sample is the same as the first.)
- `void ColorSliderGDIDeleteSamples(PColorSliderSamples samples)`: Frees the samples
- `FLOAT ColorSliderGDIGetScaleValue(HWND slider_window)`: Gets the current value of the slider (0.0 - 1.0)
- `void  ColorSliderGDISetScaleValue(HWND slider_window, FLOAT percentage, BOOL callback)`: Sets the current value of the slider (0.0 - 1.0)
- `void ColorSliderGDIUpdateSampleColors(HWND slider_window, PColorSliderSamples updated_samples)`: Provides a method for overwriting the widget's samples and updating the widget's appearance

###### Messages

- `CSM_SETPERCENTAGE`
- `CSM_GETPERCENTAGE`
- `CSM_VALUECHANGED`
