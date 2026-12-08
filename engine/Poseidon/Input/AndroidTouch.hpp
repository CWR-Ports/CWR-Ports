#pragma once

#ifdef __ANDROID__
#include <cmath>
#include <cstdint>

enum VirtualButtonType
{
    VB_WASD = 1,
    VB_LOOK = 2,
    VB_FIRE_LOOK = 3,
    VB_ADS_LOOK = 4,
    VB_ACTION = 5,
    VB_KEY = 6,
    VB_ZOOM_LOOK = 7,
    VB_TAPHOLD = 8,
    VB_TOGGLE = 9,
    VB_RADIAL = 10,
    VB_SQUAD_RADIAL = 11
};

struct VirtualButtonDef
{
    const char* name = nullptr;
    float x = 0.0f;
    float y = 0.0f;
    float r = 0.0f;
    int type = 0;
    int data = 0;
    int data2 = 0;
};

struct VirtualTouchRenderState
{
    bool active = false;
    bool toggled = false;
    float currX = 0.0f;
    float currY = 0.0f;
};

struct RadialSliceDef
{
    const char* label = nullptr;
    int scancode = 0;
};

enum class RadialKind : uint8_t
{
    Utility = 0,
    Action,
    SquadRoot,
    SquadSub
};

static constexpr int kMaxRadialSlices = 12;

struct RadialMenuState
{
    bool open = false;
    bool openedByTouch = false;
    RadialKind kind = RadialKind::Utility;
    bool waitingForSubmenu = false;
    int submenuWaitFrames = 0;
    uintptr_t prevMenuId = 0;
    float aimX = 0.0f;
    float aimY = 0.0f;
    int selectedSlice = -1;
    int numSlices = 0;
    int sliceKeys[kMaxRadialSlices] = {};
    char actionLabels[kMaxRadialSlices][48] = {};
};

enum class MobileTouchLayout : uint8_t
{
    Foot = 0,
    Driver,
    Gunner,
    Heli,
    Plane,
    Passenger,
    CommandView,
};

extern VirtualButtonDef g_mobileButtons[];
extern const int g_numMobileButtons;
extern VirtualTouchRenderState g_mobileRenderState[32];
extern bool g_mobileTouchControlsVisible;

/// Returns true when active gameplay (and not a modal dialog such as Retry/End) should receive touch HUD input.
bool SDLInput_IsGameplayTouchActive();

/// Returns the active touch layout for the player's current seat/camera context.
MobileTouchLayout SDLInput_GetMobileTouchLayout();

/// Returns the active virtual button array and count for the current touch layout.
const VirtualButtonDef* SDLInput_GetActiveMobileButtons(int& outCount);

extern const RadialSliceDef g_radialSlices[];
extern const int g_numRadialSlices;
extern const RadialSliceDef g_squadRadialSlices[];
extern const int g_numSquadRadialSlices;
extern RadialMenuState g_radialMenuState;

/// Opens the top-level Squad Radial menu.
void SDLInput_OpenSquadRadial(bool byTouch);

/// Updates aim/selectedSlice from normalized screen coordinates (used for SquadSub touch wheel).
void SDLInput_UpdateRadialAimFromScreen(float normX, float normY, float aspect);

/// Closes the radial menu and, when commit is true and a slice is selected, triggers its keybind or enters its submenu.
void SDLInput_CloseRadialMenu(bool commit);

/// Computes the active radial slice index [-1 for center cancel, 0..N-1] from normalized aim.
inline int ComputeRadialSlice(float aimX, float aimY, int numSlices)
{
    if (numSlices <= 0)
        return -1;
    const float lenSq = aimX * aimX + aimY * aimY;
    if (lenSq < 0.25f * 0.25f)
        return -1;

    constexpr float kTwoPi = 6.28318530718f;
    constexpr float kHalfPi = 1.57079632679f;
    const float sliceAngle = kTwoPi / static_cast<float>(numSlices);
    // Angle clockwise from 12 o'clock (-pi/2), shifted by half a slice so slice 0 is centered at top.
    float angle = std::atan2(aimY, aimX) + kHalfPi + sliceAngle * 0.5f;
    while (angle < 0.0f)
        angle += kTwoPi;
    while (angle >= kTwoPi)
        angle -= kTwoPi;

    int idx = static_cast<int>(angle / sliceAngle);
    if (idx < 0)
        idx = 0;
    if (idx >= numSlices)
        idx = numSlices - 1;
    return idx;
}

#endif // __ANDROID__
