#include "CppUnitTest.h"
#include "Win32Widgets/Win32Widgets.h"
#include <tchar.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#define TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(traitValue) TEST_METHOD_ATTRIBUTE(L"SelectMainHexagonColor", traitValue)

namespace Win32WidgetsTests
{
    TEST_CLASS(ColorTests)
    {
    public:
        TEST_METHOD(ConstructRGBTripleFromBytesMapsChannels)
        {
            RGBTRIPLE result = ConstructRGBTripleFromBytes(0x12, 0x34, 0x56);

            Assert::AreEqual(static_cast<BYTE>(0x12), result.rgbtRed);
            Assert::AreEqual(static_cast<BYTE>(0x34), result.rgbtGreen);
            Assert::AreEqual(static_cast<BYTE>(0x56), result.rgbtBlue);
        }

        TEST_METHOD(ConstructUnitRGBTripleClampsOutOfRangeValues)
        {
            UNITRGBTRIPLE result = ConstructUnitRGBTripleFromFloats(-0.25f, 0.5f, 1.25f);

            Assert::AreEqual(0.0f, result.red, 0.0001f);
            Assert::AreEqual(0.5f, result.green, 0.0001f);
            Assert::AreEqual(1.0f, result.blue, 0.0001f);
        }

        TEST_METHOD(RGBTripleToUnitRGBTripleMapsByteRange)
        {
            RGBTRIPLE rgb = ConstructRGBTripleFromBytes(255, 128, 0);

            UNITRGBTRIPLE result = RGBTripleToUnitRGBTriple(rgb);

            Assert::AreEqual(1.0f, result.red, 0.0001f);
            Assert::AreEqual(128.0f / 255.0f, result.green, 0.0001f);
            Assert::AreEqual(0.0f, result.blue, 0.0001f);
        }

        TEST_METHOD(UnitRGBTripleToRGBTripleMapsUnitRange)
        {
            UNITRGBTRIPLE rgb = { 1.0f, 128.0f / 255.0f, 0.0f };

            RGBTRIPLE result = UnitRGBTripleToRGBTriple(rgb);

            Assert::AreEqual(static_cast<BYTE>(255), result.rgbtRed);
            Assert::AreEqual(static_cast<BYTE>(128), result.rgbtGreen);
            Assert::AreEqual(static_cast<BYTE>(0), result.rgbtBlue);
        }

        TEST_METHOD(IsNormalizedAcceptsInclusiveRange)
        {
            Assert::IsTrue(IsNormalized(0.0f));
            Assert::IsTrue(IsNormalized(0.5f));
            Assert::IsTrue(IsNormalized(1.0f));
        }

        TEST_METHOD(IsNormalizedRejectsOutOfRangeAndNanAndInfinity)
        {
            Assert::IsFalse(IsNormalized(-0.0001f));
            Assert::IsFalse(IsNormalized(1.0001f));
            Assert::IsFalse(IsNormalized(NAN));
            Assert::IsFalse(IsNormalized(HUGE_VALF));
        }

        TEST_METHOD(IsValidUnitRGBTripleChecksEveryChannel)
        {
            Assert::IsTrue(IsValidUnitRGBTriple({ 0.0f, 0.5f, 1.0f }));
            Assert::IsFalse(IsValidUnitRGBTriple({ -0.1f, 0.5f, 1.0f }));
            Assert::IsFalse(IsValidUnitRGBTriple({ 0.0f, 1.1f, 1.0f }));
            Assert::IsFalse(IsValidUnitRGBTriple({ 0.0f, 0.5f, NAN }));
            Assert::IsFalse(IsValidUnitRGBTriple({ 0.0f, 0.5f, HUGE_VALF }));
        }

        TEST_METHOD(IsValidUnitHSVTripleChecksEveryChannel)
        {
            Assert::IsTrue(IsValidUnitHSVTriple({ 0.0f, 0.5f, 1.0f }));
            Assert::IsFalse(IsValidUnitHSVTriple({ -0.1f, 0.5f, 1.0f }));
            Assert::IsFalse(IsValidUnitHSVTriple({ 0.0f, 1.1f, 1.0f }));
            Assert::IsFalse(IsValidUnitHSVTriple({ 0.0f, 0.5f, NAN }));
            Assert::IsFalse(IsValidUnitHSVTriple({ 0.0f, 0.5f, HUGE_VALF }));
        }

        TEST_METHOD(UnitRGBTripleREDToUnitHSVTripleConvertsCorrectly)
        {
            UNITRGBTRIPLE rgb = { 1.0f, 0.0f, 0.0f }; // Red
            UNITHSVTRIPLE hsv = UnitRGBTripleToUnitHSVTriple(rgb);

            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(1.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);
        }

        TEST_METHOD(UnitRGBTripleGREENToUnitHSVTripleConvertsCorrectly)
        {
            UNITRGBTRIPLE rgb = { 0.0f, 1.0f, 0.0f }; // Green
            UNITHSVTRIPLE hsv = UnitRGBTripleToUnitHSVTriple(rgb);

            Assert::AreEqual(1.0f/3.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(1.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);
        }

        TEST_METHOD(UnitRGBTripleBLUEToUnitHSVTripleConvertsCorrectly)
        {
            UNITRGBTRIPLE rgb = { 0.0f, 0.0f, 1.0f }; // Blue
            UNITHSVTRIPLE hsv = UnitRGBTripleToUnitHSVTriple(rgb);

            Assert::AreEqual(2.0f/3.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(1.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);
        }

        TEST_METHOD(UnitRGBTripleWHITEToUnitHSVTripleConvertsCorrectly)
        {
            UNITRGBTRIPLE rgb = { 1.0f, 1.0f, 1.0f }; // White
            UNITHSVTRIPLE hsv = UnitRGBTripleToUnitHSVTriple(rgb);

            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);
        }

        TEST_METHOD(UnitRGBTripleBLACKToUnitHSVTripleConvertsCorrectly)
        {
            UNITRGBTRIPLE rgb = { 0.0f, 0.0f, 0.0f }; // Black
            UNITHSVTRIPLE hsv = UnitRGBTripleToUnitHSVTriple(rgb);

            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(0.0f, hsv.value, 0.0001f);
        }

        // TODO: Add more tests for other colors and edge cases
    };

    TEST_CLASS(ColorHexagonGDIBehavior)
    {
        HINSTANCE hInstance;
        ATOM      registeredClassAtom;
        HWND      hWndMainWindow = NULL;
        HWND      hColorHexagonWnd = NULL;
    public:
        ColorHexagonGDIBehavior()
            :
            hInstance( (HINSTANCE)GetModuleHandle(NULL) ),
            registeredClassAtom( ColorHexagonGDIRegisterClass( hInstance ) )
        {
        }

       ~ColorHexagonGDIBehavior()
        {
            BOOL unregistered = ColorHexagonGDIUnregisterClass( GetModuleHandle(NULL) );

            Assert::IsTrue(unregistered, L"Failed to unregister ColorHexagonGDI class");
            hInstance = NULL;
        }

        TEST_METHOD_INITIALIZE(SetupMethodTest)
        {
           hColorHexagonWnd = CreateWindow(
                                       ColorHexagonGDIClassName,
                                       _TEXT("Color Hexagon"),
                                       WS_POPUP,
                                       0,
                                       0,
                                       100,
                                       100,
                                       nullptr,
                                       nullptr,
                                       hInstance,
                                       nullptr);

           Assert::IsNotNull(hColorHexagonWnd, L"Failed to create ColorHexagonGDI window");
        }

        TEST_METHOD_CLEANUP(TeardownMethodTest)
        {
            BOOL destroyed = DestroyWindow(hColorHexagonWnd);

            Assert::IsTrue(destroyed, L"Failed to destroy ColorHexagonGDI window");

            hColorHexagonWnd = NULL;
        }

        TEST_METHOD(DefaultColorIsWhite)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);
        }

        TEST_METHOD(GetColorReturnsWhatTheColorWasSetTo)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);

            ColorHexagonGDISetColor(hColorHexagonWnd, UnitRGBTripleToUnitHSVTriple({ 1.0f, 0.0f, 0.0f }) );
            hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // Test the color was set to red
            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(1.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnHexagonRightSideSetsColorToRed)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"Red")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnHexagonRightSideSetsColorToRed)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(100, 50));

            UNITHSVTRIPLE new_hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);
            UNITRGBTRIPLE rgb_value = UnitHSVTripleToUnitRGBTriple(new_hsv);

            // White (default initial color)
            Assert::AreEqual(1.0f, rgb_value.red, 0.0001f);
            Assert::AreEqual(0.0f, rgb_value.green, 0.0001f);
            Assert::AreEqual(0.0f, rgb_value.blue, 0.0001f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnHexagonUpperRightSetsColorToYellow)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"Yellow")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnHexagonUpperRightSetsColorToYellow)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.0001f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.0001f);
            Assert::AreEqual(1.0f, hsv.value, 0.0001f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(75, 0));

            UNITHSVTRIPLE new_hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);
            UNITRGBTRIPLE rgb_value = UnitHSVTripleToUnitRGBTriple(new_hsv);

            // White (default initial color)
            Assert::AreEqual(1.0f, rgb_value.red, 0.03f);
            Assert::AreEqual(1.0f, rgb_value.green, 0.03f);
            Assert::AreEqual(0.0f, rgb_value.blue, 0.03f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnHexagonUpperLeftSetsColorToGreen)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"Green")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnHexagonUpperLeftSetsColorToGreen)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.03f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.03f);
            Assert::AreEqual(1.0f, hsv.value, 0.03f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(25, 0));

            UNITHSVTRIPLE new_hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);
            UNITRGBTRIPLE rgb_value = UnitHSVTripleToUnitRGBTriple(new_hsv);

            // White (default initial color)
            Assert::AreEqual(0.0f, rgb_value.red, 0.03f);
            Assert::AreEqual(1.0f, rgb_value.green, 0.03f);
            Assert::AreEqual(0.0f, rgb_value.blue, 0.03f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnHexagonLeftSetsColorToCyan)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"Cyan")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnHexagonLeftSetsColorToCyan)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.03f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.03f);
            Assert::AreEqual(1.0f, hsv.value, 0.03f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(0, 50));

            UNITHSVTRIPLE new_hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);
            UNITRGBTRIPLE rgb_value = UnitHSVTripleToUnitRGBTriple(new_hsv);

            // White (default initial color)
            Assert::AreEqual(0.0f, rgb_value.red, 0.03f);
            Assert::AreEqual(1.0f, rgb_value.green, 0.03f);
            Assert::AreEqual(1.0f, rgb_value.blue, 0.03f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnHexagonLowwerLeftSetsColorToBlue)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"Blue")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnHexagonLowwerLeftSetsColorToBlue)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.03f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.03f);
            Assert::AreEqual(1.0f, hsv.value, 0.03f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(25, 100));

            UNITHSVTRIPLE new_hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);
            UNITRGBTRIPLE rgb_value = UnitHSVTripleToUnitRGBTriple(new_hsv);

            // White (default initial color)
            Assert::AreEqual(0.0f, rgb_value.red, 0.03f);
            Assert::AreEqual(0.0f, rgb_value.green, 0.03f);
            Assert::AreEqual(1.0f, rgb_value.blue, 0.03f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnHexagonLowwerRightSetsColorToMagenta)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"Magenta")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnHexagonLowwerRightSetsColorToMagenta)
        {
            UNITHSVTRIPLE hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);

            // White (default initial color)
            Assert::AreEqual(0.0f, hsv.hue, 0.03f);
            Assert::AreEqual(0.0f, hsv.saturation, 0.03f);
            Assert::AreEqual(1.0f, hsv.value, 0.03f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(75, 100));

            UNITHSVTRIPLE new_hsv = ColorHexagonGDIGetColor(hColorHexagonWnd);
            UNITRGBTRIPLE rgb_value = UnitHSVTripleToUnitRGBTriple(new_hsv);

            // White (default initial color)
            Assert::AreEqual(1.0f, rgb_value.red, 0.03f);
            Assert::AreEqual(0.0f, rgb_value.green, 0.03f);
            Assert::AreEqual(1.0f, rgb_value.blue, 0.03f);
        }

        BEGIN_TEST_METHOD_ATTRIBUTE(ClickingOnCenterSetsColorToWhite)
            TEST_OWNER(L"ColorHexagonGDIBehavior")
            TEST_PRIORITY(1)
            TEST_SELECT_MAIN_HEXAGON_COLOR_TRAIT(L"White")
        END_TEST_METHOD_ATTRIBUTE()

        TEST_METHOD(ClickingOnCenterSetsColorToWhite)
        {
            ColorHexagonGDISetColor( hColorHexagonWnd, UnitRGBTripleToUnitHSVTriple({ 1.0f, 0.0f, 0.0f }) );

            // Set color to red first, then click on the center of the hexagon to set it back to white
            UNITRGBTRIPLE rgb = UnitHSVTripleToUnitRGBTriple( ColorHexagonGDIGetColor(hColorHexagonWnd) );

            // Make sure color is red before clicking on the center
            Assert::AreEqual(1.0f, rgb.red, 0.03f);
            Assert::AreEqual(0.0f, rgb.green, 0.03f);
            Assert::AreEqual(0.0f, rgb.blue, 0.03f);

            SendMessage(hColorHexagonWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(50, 50));

            UNITRGBTRIPLE new_rgb = UnitHSVTripleToUnitRGBTriple( ColorHexagonGDIGetColor(hColorHexagonWnd) );

            // Make sure color is white after clicking on the center
            Assert::AreEqual(1.0f, new_rgb.red, 0.03f);
            Assert::AreEqual(1.0f, new_rgb.green, 0.03f);
            Assert::AreEqual(1.0f, new_rgb.blue, 0.03f);
        }
    };
}
