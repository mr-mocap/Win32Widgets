# Win32Widgets
A collection of hand-coded GUI widgets implemented using the Win32 C API.

## Widgets

### ColorHexagon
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
