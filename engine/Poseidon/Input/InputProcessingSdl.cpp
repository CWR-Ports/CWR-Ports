#include <Poseidon/Input/KeyInput.hpp>
#include <Poseidon/Input/ControllerUiLayout.hpp>
#include <Poseidon/Input/ControllerUiScene.hpp>
#include <Poseidon/Input/InputSubsystem.hpp>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_keycode.h>
#include <Poseidon/World/World.hpp>
#include <Poseidon/World/WorldInputContext.hpp>
#include <Poseidon/Graphics/Core/Engine.hpp>

#include <SDL3/SDL.h>

#include <Poseidon/UI/UITestEngine.hpp>
#include <Poseidon/UI/InGame/InGameUI.hpp>
#include <Poseidon/Foundation/Strings/Mbcs.hpp>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_joystick.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <Poseidon/Foundation/Framework/AppFrame.hpp>
#include <Poseidon/Foundation/Time/Time.hpp>
#include <Poseidon/Foundation/Types/Memtype.h>

namespace Poseidon
{
extern Input GInput;
} // namespace Poseidon

using namespace Poseidon;

extern World* ::Poseidon::GWorld;
extern Engine* ::Poseidon::GEngine;

#include <Poseidon/Input/AndroidTouch.hpp>

#ifdef __ANDROID__
VirtualButtonDef g_mobileButtons[] = {
    // Left side: movement stick, sprint toggle, left-hand fire, freelook
    {"Move",     0.13f, 0.72f, 0.125f, VB_WASD,      0, 0},
    {"Sprint",   0.26f, 0.80f, 0.048f, VB_TOGGLE,    SDL_SCANCODE_LSHIFT, 0},
    {"Fire",     0.10f, 0.42f, 0.075f, VB_FIRE_LOOK, 0, 0},
    {"Freelook", 0.22f, 0.46f, 0.050f, VB_LOOK,      SDL_SCANCODE_LALT, 0},

    // Right side: primary combat, optics, action menu, stance
    {"Fire",     0.81f, 0.72f, 0.085f, VB_FIRE_LOOK, 0, 0},
    {"ADS",      0.93f, 0.56f, 0.056f, VB_KEY,       SDL_SCANCODE_V, 0},
    {"Zoom",     0.81f, 0.53f, 0.052f, VB_ZOOM_LOOK, 0, 0},
    {"Action",   0.70f, 0.64f, 0.054f, VB_ACTION,    0, 0},
    {"Reload",   0.93f, 0.40f, 0.048f, VB_KEY,       SDL_SCANCODE_R, 0},
    {"Weapon",   0.93f, 0.25f, 0.048f, VB_KEY,       SDL_SCANCODE_SPACE, 0},
    {"Crouch",   0.94f, 0.73f, 0.048f, VB_KEY,       SDL_SCANCODE_Q, 0},
    {"Prone",    0.93f, 0.87f, 0.052f, VB_KEY,       SDL_SCANCODE_Z, 0},

    // Top-right utility cluster (other utilities live in the radial menu)
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};
extern const int g_numMobileButtons = sizeof(g_mobileButtons) / sizeof(g_mobileButtons[0]);

static const VirtualButtonDef g_driverButtons[] = {
    {"Steer",    0.13f,  0.72f, 0.125f, VB_WASD,         0, 0},
    {"Turbo",    0.26f,  0.80f, 0.048f, VB_KEY,          SDL_SCANCODE_LSHIFT, 0},
    {"Freelook", 0.10f,  0.44f, 0.052f, VB_LOOK,         SDL_SCANCODE_LALT, 0},
    {"Gas",      0.93f,  0.69f, 0.056f, VB_KEY,          SDL_SCANCODE_W, 0},
    {"Brake",    0.81f,  0.86f, 0.054f, VB_KEY,          SDL_SCANCODE_S, 0},
    {"Fire",     0.81f,  0.66f, 0.068f, VB_FIRE_LOOK,    0, 0},
    {"Zoom",     0.81f,  0.47f, 0.048f, VB_ZOOM_LOOK,    0, 0},
    {"Weapon",   0.93f,  0.36f, 0.046f, VB_KEY,          SDL_SCANCODE_SPACE, 0},
    {"Lights",   0.93f,  0.52f, 0.046f, VB_KEY,          SDL_SCANCODE_L, 0},
    {"Action",   0.69f,  0.72f, 0.052f, VB_ACTION,       0, 0},
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};

static const VirtualButtonDef g_gunnerButtons[] = {
    {"Fire",     0.10f,  0.44f, 0.075f, VB_FIRE_LOOK,    0, 0},
    {"Lock",     0.13f,  0.72f, 0.060f, VB_KEY,          SDL_SCANCODE_TAB, 0},
    {"Freelook", 0.24f,  0.72f, 0.050f, VB_LOOK,         SDL_SCANCODE_LALT, 0},
    {"Fire",     0.81f,  0.72f, 0.085f, VB_FIRE_LOOK,    0, 0},
    {"Optics",   0.93f,  0.56f, 0.056f, VB_KEY,          SDL_SCANCODE_V, 0},
    {"Zoom",     0.81f,  0.53f, 0.052f, VB_ZOOM_LOOK,    0, 0},
    {"Action",   0.70f,  0.64f, 0.054f, VB_ACTION,       0, 0},
    {"Reload",   0.93f,  0.40f, 0.048f, VB_KEY,          SDL_SCANCODE_R, 0},
    {"Weapon",   0.93f,  0.25f, 0.048f, VB_KEY,          SDL_SCANCODE_SPACE, 0},
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};

static const VirtualButtonDef g_heliButtons[] = {
    {"Cyclic",   0.13f,  0.72f, 0.125f, VB_WASD,         0, 0},
    {"Yaw L",    0.07f,  0.46f, 0.048f, VB_KEY,          SDL_SCANCODE_X, 0},
    {"Yaw R",    0.18f,  0.46f, 0.048f, VB_KEY,          SDL_SCANCODE_C, 0},
    {"Freelook", 0.26f,  0.80f, 0.048f, VB_LOOK,         SDL_SCANCODE_LALT, 0},
    {"Up",       0.93f,  0.56f, 0.058f, VB_KEY,          SDL_SCANCODE_Q, 0},
    {"Down",     0.93f,  0.76f, 0.058f, VB_KEY,          SDL_SCANCODE_Z, 0},
    {"Fire",     0.81f,  0.72f, 0.080f, VB_FIRE_LOOK,    0, 0},
    {"Zoom",     0.81f,  0.53f, 0.052f, VB_ZOOM_LOOK,    0, 0},
    {"Lock",     0.70f,  0.78f, 0.050f, VB_KEY,          SDL_SCANCODE_TAB, 0},
    {"Weapon",   0.93f,  0.38f, 0.048f, VB_KEY,          SDL_SCANCODE_SPACE, 0},
    {"Action",   0.70f,  0.60f, 0.052f, VB_ACTION,       0, 0},
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};

static const VirtualButtonDef g_planeButtons[] = {
    {"Thr/Roll", 0.13f,  0.72f, 0.125f, VB_WASD,         0, 0},
    {"Rud L",    0.07f,  0.46f, 0.048f, VB_KEY,          SDL_SCANCODE_X, 0},
    {"Rud R",    0.18f,  0.46f, 0.048f, VB_KEY,          SDL_SCANCODE_C, 0},
    {"Freelook", 0.26f,  0.80f, 0.048f, VB_LOOK,         SDL_SCANCODE_LALT, 0},
    {"Pitch+",   0.93f,  0.56f, 0.058f, VB_KEY,          SDL_SCANCODE_Q, 0},
    {"Pitch-",   0.93f,  0.76f, 0.058f, VB_KEY,          SDL_SCANCODE_Z, 0},
    {"Fire",     0.81f,  0.72f, 0.080f, VB_FIRE_LOOK,    0, 0},
    {"Zoom",     0.81f,  0.53f, 0.052f, VB_ZOOM_LOOK,    0, 0},
    {"Lock",     0.70f,  0.78f, 0.050f, VB_KEY,          SDL_SCANCODE_TAB, 0},
    {"Weapon",   0.93f,  0.38f, 0.048f, VB_KEY,          SDL_SCANCODE_SPACE, 0},
    {"Action",   0.70f,  0.60f, 0.052f, VB_ACTION,       0, 0},
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};

static const VirtualButtonDef g_passengerButtons[] = {
    {"Freelook", 0.13f,  0.72f, 0.058f, VB_LOOK,         SDL_SCANCODE_LALT, 0},
    {"Zoom",     0.88f,  0.58f, 0.054f, VB_ZOOM_LOOK,    0, 0},
    {"Action",   0.88f,  0.76f, 0.060f, VB_ACTION,       0, 0},
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};

static const VirtualButtonDef g_commandViewButtons[] = {
    {"Pan",      0.13f,  0.72f, 0.125f, VB_WASD,         0, 0},
    {"All",      0.10f,  0.44f, 0.052f, VB_KEY,          SDL_SCANCODE_GRAVE, 0},
    {"Zoom+",    0.92f,  0.54f, 0.054f, VB_KEY,          SDL_SCANCODE_KP_PLUS, 0},
    {"Zoom-",    0.92f,  0.72f, 0.054f, VB_KEY,          SDL_SCANCODE_KP_MINUS, 0},
    {"Exit",     0.80f,  0.72f, 0.056f, VB_KEY,          SDL_SCANCODE_KP_PERIOD, 0},
    {"Squad",    0.775f, 0.07f, 0.044f, VB_SQUAD_RADIAL, 0, 0},
    {"Radial",   0.880f, 0.07f, 0.044f, VB_RADIAL,       0, 0},
    {"ESC",      0.955f, 0.07f, 0.040f, VB_KEY,          SDL_SCANCODE_ESCAPE, 0},
};

bool SDLInput_IsGameplayTouchActive()
{
    return GApp && GApp->IsInGameplay() && (GInput.gameFocusLost <= 0);
}

MobileTouchLayout SDLInput_GetMobileTouchLayout()
{
    if (!GWorld)
        return MobileTouchLayout::Foot;

    if (GWorld->GetCameraType() == CamGroup && !GWorld->HasMap())
        return MobileTouchLayout::CommandView;

    const InputContextResolution res = ResolveGameplayInputContext(GWorld->PlayerOn());
    if (res.seat == InputSeatContext::Cargo)
        return MobileTouchLayout::Passenger;

    switch (res.context)
    {
        case InputContext::CarDriver:
        case InputContext::TankDriver:
        case InputContext::ShipDriver:
            return MobileTouchLayout::Driver;
        case InputContext::TankGunner:
        case InputContext::Gunner:
            return MobileTouchLayout::Gunner;
        case InputContext::HeliPilot:
            return MobileTouchLayout::Heli;
        case InputContext::PlanePilot:
            return MobileTouchLayout::Plane;
        default:
            return MobileTouchLayout::Foot;
    }
}

const VirtualButtonDef* SDLInput_GetActiveMobileButtons(int& outCount)
{
    switch (SDLInput_GetMobileTouchLayout())
    {
        case MobileTouchLayout::Driver:
            outCount = static_cast<int>(sizeof(g_driverButtons) / sizeof(g_driverButtons[0]));
            return g_driverButtons;
        case MobileTouchLayout::Gunner:
            outCount = static_cast<int>(sizeof(g_gunnerButtons) / sizeof(g_gunnerButtons[0]));
            return g_gunnerButtons;
        case MobileTouchLayout::Heli:
            outCount = static_cast<int>(sizeof(g_heliButtons) / sizeof(g_heliButtons[0]));
            return g_heliButtons;
        case MobileTouchLayout::Plane:
            outCount = static_cast<int>(sizeof(g_planeButtons) / sizeof(g_planeButtons[0]));
            return g_planeButtons;
        case MobileTouchLayout::Passenger:
            outCount = static_cast<int>(sizeof(g_passengerButtons) / sizeof(g_passengerButtons[0]));
            return g_passengerButtons;
        case MobileTouchLayout::CommandView:
            outCount = static_cast<int>(sizeof(g_commandViewButtons) / sizeof(g_commandViewButtons[0]));
            return g_commandViewButtons;
        case MobileTouchLayout::Foot:
        default:
            outCount = g_numMobileButtons;
            return g_mobileButtons;
    }
}

const RadialSliceDef g_radialSlices[] = {
    {"Map",      SDL_SCANCODE_M},
    {"Compass",  SDL_SCANCODE_G},
    {"Watch",    SDL_SCANCODE_T},
    {"NVG",      SDL_SCANCODE_N},
    {"3rd View", SDL_SCANCODE_KP_ENTER},
    {"Bino",     SDL_SCANCODE_B},
    {"Weapon",   SDL_SCANCODE_SPACE},
    {"Chat",     SDL_SCANCODE_SLASH},
};
const int g_numRadialSlices = sizeof(g_radialSlices) / sizeof(g_radialSlices[0]);

// 12-slice clock-face layout so index 6 sits at exact 6 o'clock (bottom) for Command View.
const RadialSliceDef g_squadRadialSlices[] = {
    {"All",      SDL_SCANCODE_GRAVE},     // 12:00 - Select/Toggle All
    {"Move",     SDL_SCANCODE_1},         // 1:00
    {"Target",   SDL_SCANCODE_2},         // 2:00
    {"Engage",   SDL_SCANCODE_3},         // 3:00
    {"Mount",    SDL_SCANCODE_4},         // 4:00
    {"Status",   SDL_SCANCODE_5},         // 5:00
    {"Cmd View", SDL_SCANCODE_KP_PERIOD}, // 6:00 (bottom) - Command / Tactical View
    {"Action",   SDL_SCANCODE_6},         // 7:00
    {"Combat",   SDL_SCANCODE_7},         // 8:00
    {"Form",     SDL_SCANCODE_8},         // 9:00
    {"Team",     SDL_SCANCODE_9},         // 10:00
    {"Clear",    SDL_SCANCODE_BACKSPACE}, // 11:00 - Deselect All
};
const int g_numSquadRadialSlices = sizeof(g_squadRadialSlices) / sizeof(g_squadRadialSlices[0]);

VirtualTouchRenderState g_mobileRenderState[32];
bool g_mobileTouchControlsVisible = true;
RadialMenuState g_radialMenuState;

void SDLInput_BufferKeyEvent(SDL_Scancode sc, bool down, DWORD timestamp);

namespace
{
constexpr int kMaxPendingTapReleases = 8;
SDL_Scancode sPendingTapReleases[kMaxPendingTapReleases] = {};
int sPendingTapReleaseCount = 0;
SDL_Scancode sFollowupTapKey = SDL_SCANCODE_UNKNOWN;
int sFollowupTapDelay = 0;

/// Buffers a key press now and releases it on the next ProcessJoystick_SDL frame so
/// GInput.keyboard.Update() always sees a full-frame press instead of a 0-ms same-tick tap.
void TapKey(SDL_Scancode sc)
{
    const DWORD ts = GlobalTickCount();
    SDLInput_BufferKeyEvent(sc, true, ts);
    if (sPendingTapReleaseCount < kMaxPendingTapReleases)
        sPendingTapReleases[sPendingTapReleaseCount++] = sc;
    else
        SDLInput_BufferKeyEvent(sc, false, ts + 1);
}

void QueueFollowupTap(SDL_Scancode sc, int delayFrames = 2)
{
    sFollowupTapKey = sc;
    sFollowupTapDelay = delayFrames;
}

void FlushPendingTapReleases()
{
    if (sPendingTapReleaseCount > 0)
    {
        const DWORD ts = GlobalTickCount();
        for (int i = 0; i < sPendingTapReleaseCount; ++i)
            SDLInput_BufferKeyEvent(sPendingTapReleases[i], false, ts);
        sPendingTapReleaseCount = 0;
    }
    if (sFollowupTapKey != SDL_SCANCODE_UNKNOWN)
    {
        if (--sFollowupTapDelay <= 0)
        {
            SDL_Scancode sc = sFollowupTapKey;
            sFollowupTapKey = SDL_SCANCODE_UNKNOWN;
            TapKey(sc);
        }
    }
}
} // namespace

static bool sRadialCompassHeld = false;
static bool sRadialWatchHeld = false;

static void ReleaseHeldRadialTools()
{
    const DWORD ts = GlobalTickCount();
    if (sRadialCompassHeld)
    {
        sRadialCompassHeld = false;
        SDLInput_BufferKeyEvent(SDL_SCANCODE_G, false, ts);
    }
    if (sRadialWatchHeld)
    {
        sRadialWatchHeld = false;
        SDLInput_BufferKeyEvent(SDL_SCANCODE_T, false, ts);
    }
}

void SDLInput_OpenSquadRadial(bool byTouch)
{
    g_radialMenuState.open = true;
    g_radialMenuState.openedByTouch = byTouch;
    g_radialMenuState.kind = RadialKind::SquadRoot;
    g_radialMenuState.waitingForSubmenu = false;
    g_radialMenuState.submenuWaitFrames = 0;
    g_radialMenuState.numSlices = g_numSquadRadialSlices;
    g_radialMenuState.aimX = 0.0f;
    g_radialMenuState.aimY = 0.0f;
    g_radialMenuState.selectedSlice = -1;
}

void SDLInput_UpdateRadialAimFromScreen(float normX, float normY, float aspect)
{
    if (!g_radialMenuState.open || g_radialMenuState.numSlices <= 0)
        return;
    // Wheel radius is 0.42 of screen height centered at (0.5, 0.5).
    const float dx = (normX - 0.5f) * aspect / 0.42f;
    const float dy = (normY - 0.5f) / 0.42f;
    g_radialMenuState.aimX = dx;
    g_radialMenuState.aimY = dy;
    g_radialMenuState.selectedSlice = ComputeRadialSlice(dx, dy, g_radialMenuState.numSlices);
}

void SDLInput_CloseRadialMenu(bool commit)
{
    if (commit)
    {
        if (g_radialMenuState.kind == RadialKind::SquadRoot)
        {
            const int sel = g_radialMenuState.selectedSlice;
            if (sel >= 0 && sel < g_numSquadRadialSlices)
            {
                const auto sc = static_cast<SDL_Scancode>(g_squadRadialSlices[sel].scancode);
                if (sel == 0 && GWorld && GWorld->UI())
                {
                    GWorld->UI()->SelectAllSquadUnits(false);
                }
                else if (sel == 6)
                {
                    TapKey(sc); // Cmd View (KP_PERIOD)
                }
                else if (sel == 11 && GWorld && GWorld->UI())
                {
                    GWorld->UI()->SelectAllSquadUnits(true);
                }
                else if (GWorld && GWorld->UI() && GWorld->UI()->OpenSquadCategoryByKey(sc))
                {
                    g_radialMenuState.prevMenuId = GWorld->UI()->GetCurrentCommandMenuId();
                    TapKey(sc);
                    g_radialMenuState.open = true;
                    g_radialMenuState.kind = RadialKind::SquadSub;
                    g_radialMenuState.waitingForSubmenu = true;
                    g_radialMenuState.submenuWaitFrames = 0;
                    g_radialMenuState.numSlices = 0;
                    g_radialMenuState.selectedSlice = -1;
                    g_radialMenuState.aimX = 0.0f;
                    g_radialMenuState.aimY = 0.0f;
                    return;
                }
            }
        }
        else if (g_radialMenuState.kind == RadialKind::SquadSub)
        {
            const int sel = g_radialMenuState.selectedSlice;
            if (sel < 0)
            {
                TapKey(SDL_SCANCODE_BACKSPACE);
                SDLInput_OpenSquadRadial(g_radialMenuState.openedByTouch);
                return;
            }
            if (sel < g_radialMenuState.numSlices)
            {
                const auto sc = static_cast<SDL_Scancode>(g_radialMenuState.sliceKeys[sel]);
                if (sc != SDL_SCANCODE_UNKNOWN)
                {
                    g_radialMenuState.prevMenuId = (GWorld && GWorld->UI()) ? GWorld->UI()->GetCurrentCommandMenuId() : 0;
                    TapKey(sc);
                    // Poll briefly in case this command leads to a nested submenu (e.g. Mount -> Vehicle -> Seat).
                    g_radialMenuState.open = true;
                    g_radialMenuState.waitingForSubmenu = true;
                    g_radialMenuState.submenuWaitFrames = 0;
                    g_radialMenuState.selectedSlice = -1;
                    g_radialMenuState.aimX = 0.0f;
                    g_radialMenuState.aimY = 0.0f;
                    return;
                }
            }
        }
        else if (g_radialMenuState.selectedSlice >= 0)
        {
            if (g_radialMenuState.kind == RadialKind::Action)
            {
                if (g_radialMenuState.selectedSlice < g_radialMenuState.numSlices && GWorld && GWorld->UI())
                    GWorld->UI()->ExecuteActionMenuItem(g_radialMenuState.selectedSlice);
            }
            else if (g_radialMenuState.selectedSlice < g_numRadialSlices)
            {
                const auto sc = static_cast<SDL_Scancode>(g_radialSlices[g_radialMenuState.selectedSlice].scancode);
                const DWORD ts = GlobalTickCount();
                // Compass (G) and Watch (T) are hold-to-view in CWR, so toggle held state from the radial.
                if (sc == SDL_SCANCODE_G)
                {
                    sRadialCompassHeld = !sRadialCompassHeld;
                    SDLInput_BufferKeyEvent(SDL_SCANCODE_G, sRadialCompassHeld, ts);
                }
                else if (sc == SDL_SCANCODE_T)
                {
                    sRadialWatchHeld = !sRadialWatchHeld;
                    SDLInput_BufferKeyEvent(SDL_SCANCODE_T, sRadialWatchHeld, ts);
                }
                else
                {
                    TapKey(sc);
                }
            }
        }
    }
    g_radialMenuState.open = false;
    g_radialMenuState.kind = RadialKind::Utility;
    g_radialMenuState.waitingForSubmenu = false;
    g_radialMenuState.submenuWaitFrames = 0;
    g_radialMenuState.selectedSlice = -1;
}

static bool PopulateActionRadialLabels()
{
    if (!GWorld || !GWorld->UI())
        return false;
    RString texts = GWorld->UI()->GetActionMenuTexts();
    const char* p = texts.Data();
    if (!p || !*p)
        return false;

    int count = 0;
    while (*p && count < kMaxRadialSlices)
    {
        const char* nl = strchr(p, '\n');
        size_t len = nl ? static_cast<size_t>(nl - p) : strlen(p);
        if (len > 0)
        {
            if (len >= sizeof(g_radialMenuState.actionLabels[count]))
                len = sizeof(g_radialMenuState.actionLabels[count]) - 1;
            memcpy(g_radialMenuState.actionLabels[count], p, len);
            g_radialMenuState.actionLabels[count][len] = '\0';
            ++count;
        }
        if (!nl)
            break;
        p = nl + 1;
    }
    g_radialMenuState.numSlices = count;
    return count > 0;
}
#endif

// UI key event dispatch — routes SDL key events to World::DoKeyDown/DoKeyUp

struct UIKeyEvent
{
    SDL_Keycode key;
    bool down;
};
static UIKeyEvent sUIKeyBuffer[64];
static int sUIKeyCount = 0;

struct UICharEvent
{
    unsigned ch;
};
static UICharEvent sUICharBuffer[64];
static int sUICharCount = 0;

struct UIControllerIntentEvent
{
    ControllerUiAction action;
    bool menuFallback;
};

static UIControllerIntentEvent sUIIntentBuffer[64];
static int sUIIntentCount = 0;
static bool sControllerPrimaryReleasePending = false;

void SDLInput_BufferMouseButton(int btn, bool down);

void SDLInput_BufferUIKeyEvent(SDL_Keycode key, bool down)
{
    if (key == SDLK_UNKNOWN)
        return;
    if (sUIKeyCount >= 64)
        return;
    sUIKeyBuffer[sUIKeyCount++] = {key, down};
    if (GUIRecorder)
        GUIRecorder->RecordKey((int)key, down);
}

void SDLInput_BufferControllerUiAction(ControllerUiAction action, bool menuFallback)
{
    if (sUIIntentCount >= 64)
        return;
    sUIIntentBuffer[sUIIntentCount++] = {action, menuFallback};
}

static void DispatchControllerUiDispatch(const ControllerUiDispatch& dispatch)
{
    switch (dispatch.kind)
    {
        case ControllerUiDispatchKind::KeyTap:
            if (sUIKeyCount + 2 <= 64)
            {
                sUIKeyBuffer[sUIKeyCount++] = {dispatch.key, true};
                sUIKeyBuffer[sUIKeyCount++] = {dispatch.key, false};
            }
            break;
        case ControllerUiDispatchKind::PointerPrimaryDown:
            SDLInput_BufferMouseButton(0, true);
            sControllerPrimaryReleasePending = false;
            break;
        case ControllerUiDispatchKind::PointerPrimaryUp:
            SDLInput_BufferMouseButton(0, false);
            sControllerPrimaryReleasePending = false;
            break;
        case ControllerUiDispatchKind::PointerPrimaryClick:
            SDLInput_BufferMouseButton(0, true);
            sControllerPrimaryReleasePending = true;
            break;
        default:
            break;
    }
}

static bool IsControllerPointerAction(ControllerUiAction action)
{
    return action == ControllerUiAction::PrimaryDown || action == ControllerUiAction::PrimaryUp ||
           action == ControllerUiAction::PrimaryClick;
}

void SDLInput_BufferUICharEvent(const char* text)
{
    for (const char* p = text; p && *p && sUICharCount < 64;)
    {
        unsigned codepoint = 0xFFFD;
        int consumed = DecodeUtf8Codepoint(p, &codepoint);
        if (consumed <= 0)
            break;
        sUICharBuffer[sUICharCount++] = {codepoint};
        p += consumed;
    }
}

void SDLInput_DispatchUIKeys()
{
    if (sControllerPrimaryReleasePending)
    {
        SDLInput_BufferMouseButton(0, false);
        sControllerPrimaryReleasePending = false;
    }

    if (!GWorld)
    {
        sUIIntentCount = 0;
        sUIKeyCount = 0;
        sUICharCount = 0;
        return;
    }

    ControllerMenuUiLayout menuLayout;
    ControllerEditorUiLayout editorLayout;
    for (int i = 0; i < sUIIntentCount; i++)
    {
        const UIControllerIntentEvent& event = sUIIntentBuffer[i];
        const ControllerUiScene scene = GWorld->GetControllerUiScene();
        if (!ControllerUiSceneAccepts(scene, event.action))
            continue;
        if (IsControllerPointerAction(event.action))
        {
            DispatchControllerUiDispatch(editorLayout.Map(event.action));
            continue;
        }
        if (GWorld->DoControllerUiAction(event.action) || !event.menuFallback)
            continue;

        if (scene.menuFallbackAllowed)
            DispatchControllerUiDispatch(menuLayout.Map(event.action));
    }
    sUIIntentCount = 0;

    for (int i = 0; i < sUIKeyCount; i++)
    {
        if (sUIKeyBuffer[i].down)
        {
            GWorld->DoKeyDown(sUIKeyBuffer[i].key, 1, 0);
        }
        else
        {
            GWorld->DoKeyUp(sUIKeyBuffer[i].key, 1, 0);
        }
    }
    sUIKeyCount = 0;

    for (int i = 0; i < sUICharCount; i++)
    {
        GWorld->DoChar(sUICharBuffer[i].ch, 1, 0);
    }
    sUICharCount = 0;
}

void SDLInput_BufferKeyEvent(SDL_Scancode sc, bool down, DWORD timestamp)
{
    GInput.keyboard.BufferKeyEvent((int)sc, down, timestamp);
}

void ProcessKeyboard_SDL(DWORD /*sysTime*/, DWORD timeDelta)
{
    // Use GlobalTickCount() so all timestamps share the same epoch.
    // (Event timestamps are in GlobalTickCount() space, not ::GetTickCount())
    DWORD sysTime = GlobalTickCount();
    GInput.keyboard.Update(sysTime, timeDelta, GWorld->IsUserInputEnabled());
    if (GWorld)
    {
        GWorld->HandleVoiceChatShortcuts();
    }
}

void SDLInput_BufferMouseButton(int btn, bool down)
{
    GInput.mouse.BufferButton(btn, down);
    if (GUIRecorder)
        GUIRecorder->RecordMouseButton(btn, down, GInput.cursor.cursorX, GInput.cursor.cursorY);
}

void SDLInput_BufferMouseMotion(float dx, float dy)
{
    GInput.mouse.BufferMotion(dx, dy);
}

void SDLInput_BufferMouseWheel(float dy)
{
    GInput.mouse.BufferWheel(dy);
}

void SDLInput_SetSyntheticLeftStick(float x, float y)
{
    InputSubsystem::Instance().SetSyntheticLeftStick(x, y);
}

void SDLInput_SetAbsoluteCursor(float x, float y)
{
    float cx = (x * 2.0f) - 1.0f;
    float cy = (y * 2.0f) - 1.0f;
    
    if (::Poseidon::GEngine)
    {
        AspectSettings as;
        ::Poseidon::GEngine->GetAspectSettings(as);
        float screenTopX = as.uiTopLeftX / (as.uiTopLeftX - as.uiBottomRightX);
        float screenTopY = as.uiTopLeftY / (as.uiTopLeftY - as.uiBottomRightY);
        float screenBotX = (1 - as.uiTopLeftX) / (as.uiBottomRightX - as.uiTopLeftX);
        float screenBotY = (1 - as.uiTopLeftY) / (as.uiBottomRightY - as.uiTopLeftY);
        float minX = screenTopX * 2 - 1;
        float maxX = screenBotX * 2 - 1;
        float minY = screenTopY * 2 - 1;
        float maxY = screenBotY * 2 - 1;
        cx = minX + x * (maxX - minX);
        cy = minY + y * (maxY - minY);
    }
    
    GInput.cursor.cursorX = cx;
    GInput.cursor.cursorY = cy;
    GInput.mouse.cursorLastActive = Glob.uiTime;
}

void ProcessMouse_SDL(DWORD timeDelta)
{
    if (!GWorld->IsUserInputEnabled())
    {
        GInput.mouse.DiscardBuffered();
        return;
    }

    // Compute cursor clamp from aspect settings
    MouseState::CursorClamp clamp;
    const MouseState::CursorClamp* clampPtr = nullptr;
    if (::Poseidon::GEngine)
    {
        AspectSettings as;
        ::Poseidon::GEngine->GetAspectSettings(as);
        float screenTopX = as.uiTopLeftX / (as.uiTopLeftX - as.uiBottomRightX);
        float screenTopY = as.uiTopLeftY / (as.uiTopLeftY - as.uiBottomRightY);
        float screenBotX = (1 - as.uiTopLeftX) / (as.uiBottomRightX - as.uiTopLeftX);
        float screenBotY = (1 - as.uiTopLeftY) / (as.uiBottomRightY - as.uiTopLeftY);
        clamp.minX = screenTopX * 2 - 1;
        clamp.maxX = screenBotX * 2 - 1;
        clamp.minY = screenTopY * 2 - 1;
        clamp.maxY = screenBotY * 2 - 1;
        clampPtr = &clamp;
    }

    // Aiming spans the full window, so it uses the window aspect ratio
    // (Width/Height).  The cursor's coordinates are relative to the HUD region,
    // so it uses that region's aspect ratio (Width2D/Height2D) — this keeps its
    // speed consistent and unaffected by the HUD width limit.  Both fall back to
    // the 4:3 reference when the engine size is unavailable.
    float aimAspectRatio = MouseState::kBaseAspectRatio;
    float cursorAspectRatio = MouseState::kBaseAspectRatio;
    if (::Poseidon::GEngine)
    {
        const int winH = ::Poseidon::GEngine->Height();
        if (winH > 0)
            aimAspectRatio = static_cast<float>(::Poseidon::GEngine->Width()) / static_cast<float>(winH);

        const int uiH = ::Poseidon::GEngine->Height2D();
        if (uiH > 0)
            cursorAspectRatio = static_cast<float>(::Poseidon::GEngine->Width2D()) / static_cast<float>(uiH);
    }

    bool markKeyboardTurn = GInput.mouse.Update(GInput.cursor, GInput.gameFocusLost, GInput.lookAroundEnabled,
                                                Glob.uiTime, clampPtr, cursorAspectRatio, aimAspectRatio);

    if (markKeyboardTurn)
        GInput.keyboard.turnLastActive = Glob.uiTime;
}

static SDL_Gamepad* sGamepad = nullptr;

void SDLInput_GamepadAdded(SDL_JoystickID which)
{
    if (!sGamepad)
    {
        sGamepad = SDL_OpenGamepad(which);
#ifdef __ANDROID__
        if (sGamepad)
            g_mobileTouchControlsVisible = false;
#endif
    }
}

void SDLInput_GamepadRemoved(SDL_JoystickID which)
{
    if (!sGamepad || SDL_GetGamepadID(sGamepad) != which)
        return;
    SDL_CloseGamepad(sGamepad);
    sGamepad = nullptr;
#ifdef __ANDROID__
    g_mobileTouchControlsVisible = true;
#endif
    for (int i = 0; i < N_JOYSTICK_BUTTONS; i++)
    {
        GInput.gamepad.stickButtons[i] = 0;
        GInput.gamepad.stickButtonsToDo[i] = false;
    }
    for (int i = 0; i < N_JOYSTICK_AXES; i++)
    {
        GInput.gamepad.stickAxis[i] = 0;
        GInput.gamepad.stickAxisOld[i] = 0;
    }
    for (int i = 0; i < N_JOYSTICK_POV; i++)
    {
        GInput.gamepad.stickPov[i] = false;
        GInput.gamepad.stickPovToDo[i] = false;
        GInput.gamepad.stickPovOld[i] = false;
    }
}

// SDLRumble — 3-source model (engine continuous + weapon ramp)

struct SDLRumble
{
    float engineMag = 0;
    float weaponBegMag = 0, weaponEndMag = 0;
    uint32_t weaponStart = 0, weaponEnd = 0;

    void SetEngine(float mag) { engineMag = fabsf(mag); }

    void PlayRamp(float beg, float end, float duration)
    {
        weaponBegMag = fabsf(beg);
        weaponEndMag = fabsf(end);
        weaponStart = SDL_GetTicks();
        weaponEnd = weaponStart + (uint32_t)(duration * 1000.f);
    }

    void Update(SDL_Gamepad* g)
    {
        if (!g)
            return;
        float weaponMag = 0;
        uint32_t now = SDL_GetTicks();
        if (now < weaponEnd)
        {
            float t = (float)(now - weaponStart) / (float)(weaponEnd - weaponStart);
            weaponMag = weaponBegMag + (weaponEndMag - weaponBegMag) * t;
        }
        // Left motor = low freq (engine feel), right = high freq (weapon snap)
        float left = fmaxf(engineMag * 0.7f, weaponMag * 0.5f);
        float right = fmaxf(engineMag * 0.3f, weaponMag * 1.0f);
        // Min thresholds from Xbox version: ignore < 10%/5%, clamp up to 20%/10%
        if (left < 0.10f)
            left = 0;
        else if (left < 0.20f)
            left = 0.20f;
        if (right < 0.05f)
            right = 0;
        else if (right < 0.10f)
            right = 0.10f;
        left = fminf(left, 1.0f);
        right = fminf(right, 1.0f);
        SDL_RumbleGamepad(g, (uint16_t)(left * 65535.f), (uint16_t)(right * 65535.f), 50);
    }
};
static SDLRumble sRumble;

void SDLGamepad_SetEngine(float mag)
{
    sRumble.SetEngine(mag);
}
void SDLGamepad_PlayRamp(float beg, float end, float dur)
{
    sRumble.PlayRamp(beg, end, dur);
}

static float ApplyDeadzone(float val, float dz)
{
    if (fabsf(val) < dz)
        return 0.0f;
    return (val - (val > 0 ? dz : -dz)) / (1.0f - dz);
}

// Expands circular stick range to full square (prevents diagonal under-reach)
static void CircleToSquare(float& x, float& y)
{
    float x2 = x * x, y2 = y * y;
    float d = 1.0f;
    if (x2 < y2 && y2 > 0.0f)
        d = sqrtf(1.0f + x2 / y2);
    else if (x2 > 0.0f)
        d = sqrtf(1.0f + y2 / x2);
    x = fmaxf(-1.0f, fminf(1.0f, x * d));
    y = fmaxf(-1.0f, fminf(1.0f, y * d));
}

static inline float saturatef(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static ControllerEditorUiLayout sControllerEditorUiLayout;

static void BufferControllerEditorDirection(bool up, bool down, bool left, bool right)
{
    const int count = (up ? 1 : 0) + (down ? 1 : 0) + (left ? 1 : 0) + (right ? 1 : 0);
    if (count != 1)
    {
        sControllerEditorUiLayout.ResetDirections();
        return;
    }

    const Foundation::UITime now = Glob.uiTime;
    struct Direction
    {
        bool pressed;
        ControllerUiAction action;
    };
    const Direction directions[] = {{up, ControllerUiAction::NavigateUp},
                                    {down, ControllerUiAction::NavigateDown},
                                    {left, ControllerUiAction::NavigateLeft},
                                    {right, ControllerUiAction::NavigateRight}};

    for (const Direction& direction : directions)
    {
        if (sControllerEditorUiLayout.ShouldEmitDirection(direction.action, direction.pressed, now))
            SDLInput_BufferControllerUiAction(direction.action, false);
    }
}

static void BufferControllerFaceAndShoulderIntents(bool suppressConfirm)
{
    if (!suppressConfirm && GInput.gamepad.stickButtonsToDo[0])
        SDLInput_BufferControllerUiAction(ControllerUiAction::Confirm, true);
    if (GInput.gamepad.stickButtonsToDo[1])
    {
        if (GWorld && GWorld->GetCameraEffect())
        {
            DWORD now = GlobalTickCount();
            SDLInput_BufferKeyEvent(SDL_SCANCODE_ESCAPE, true, now);
            SDLInput_BufferKeyEvent(SDL_SCANCODE_ESCAPE, false, now + 1);
        }
        SDLInput_BufferControllerUiAction(ControllerUiAction::Cancel, true);
    }
    if (GInput.gamepad.stickButtonsToDo[2])
        SDLInput_BufferControllerUiAction(ControllerUiAction::Preview, false);
    if (GInput.gamepad.stickButtonsToDo[3])
        SDLInput_BufferControllerUiAction(ControllerUiAction::Delete, false);
    if (GInput.gamepad.stickButtonsToDo[4])
        SDLInput_BufferControllerUiAction(ControllerUiAction::PreviousTab, false);
    if (GInput.gamepad.stickButtonsToDo[5])
        SDLInput_BufferControllerUiAction(ControllerUiAction::NextTab, false);
    if (GInput.gamepad.stickButtonsToDo[6])
        SDLInput_BufferControllerUiAction(ControllerUiAction::PagePrevious, true);
    if (GInput.gamepad.stickButtonsToDo[7])
        SDLInput_BufferControllerUiAction(ControllerUiAction::PageNext, true);
    if (GInput.gamepad.stickButtonsToDo[9])
        SDLInput_BufferControllerUiAction(ControllerUiAction::Pause, false);
}

// ProcessJoystick — called from GameLoop after ProcessKeyboard

void ProcessJoystick_SDL()
{
    FlushPendingTapReleases();

    for (int i = 0; i < N_JOYSTICK_BUTTONS; i++)
    {
        GInput.gamepad.stickButtons[i] = 0;
        GInput.gamepad.stickButtonsToDo[i] = false;
    }
    for (int i = 0; i < N_JOYSTICK_POV; i++)
    {
        GInput.gamepad.stickPov[i] = false;
        GInput.gamepad.stickPovToDo[i] = false;
    }
    for (int i = 0; i < N_JOYSTICK_AXES; i++)
    {
        GInput.gamepad.stickAxisOld[i] = GInput.gamepad.stickAxis[i];
        GInput.gamepad.stickAxis[i] = 0;
    }

    if (!sGamepad)
    {
        // Graphics backends call SDL_Init(SDL_INIT_VIDEO) only, so the
        // gamepad subsystem isn't running by default — without this
        // SDL_HasGamepad always returns false and the pad is invisible
        // even when physically connected.  Init once, lazily.
        if (!SDL_WasInit(SDL_INIT_GAMEPAD))
            SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        // Auto-open first available gamepad if not yet opened
        if (SDL_HasGamepad())
        {
            int count = 0;
            SDL_JoystickID* ids = SDL_GetGamepads(&count);
            if (ids && count > 0)
            {
                sGamepad = SDL_OpenGamepad(ids[0]);
#ifdef __ANDROID__
                if (sGamepad)
                    g_mobileTouchControlsVisible = false;
#endif
            }
            SDL_free(ids);
        }
    }

    float syntheticLx = 0.0f;
    float syntheticLy = 0.0f;
    const bool hasSyntheticLeftStick = InputSubsystem::Instance().GetSyntheticLeftStick(syntheticLx, syntheticLy);

    if ((!sGamepad && !hasSyntheticLeftStick) || !GWorld->IsUserInputEnabled())
    {
        sControllerEditorUiLayout.ResetDirections();
        sRumble.Update(sGamepad);
        return;
    }

    const float dzStick = GInput.gamepad.deadzoneStick;
    const float dzTrigger = GInput.gamepad.deadzoneTrigger;

    // ---- Left stick → vehicle analog axes + infantry WASD injection ----
    float lx =
        sGamepad ? ApplyDeadzone(SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f, dzStick) : 0.0f;
    float ly =
        sGamepad ? ApplyDeadzone(SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f, dzStick) : 0.0f;
    if (hasSyntheticLeftStick)
    {
        lx = syntheticLx;
        ly = syntheticLy;
    }
    CircleToSquare(lx, ly);

    GInput.gamepad.stickAxis[0] = lx; // UAAxisTurn (vehicle yaw)
    GInput.gamepad.stickAxis[1] = ly; // UAAxisDive (vehicle pitch)

    if (fabsf(lx) > 0.1f || fabsf(ly) > 0.1f)
        GInput.gamepad.moveLastActive = Glob.uiTime;

    // ---- Right stick → camera look (direct cursorMoved injection) ----
    float rx =
        sGamepad ? ApplyDeadzone(SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f, dzStick) : 0.0f;
    float ry =
        sGamepad ? ApplyDeadzone(SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f, dzStick) : 0.0f;
    CircleToSquare(rx, ry);

    GInput.gamepad.stickAxis[3] = rx;
    GInput.gamepad.stickAxis[4] = ry;

#ifdef __ANDROID__
    // Arma Reforger-style radials:
    // - Hold RB for Utility/Equipment radial
    // - Hold D-Pad Down for Action radial
    // - Hold D-Pad Up for Squad Command radial (with sticky SquadSub sub-radials)
    const bool inGameplayRadial = GApp && GApp->IsInGameplay();
    if (g_radialMenuState.open && g_radialMenuState.kind == RadialKind::SquadSub && g_radialMenuState.waitingForSubmenu)
    {
        const uintptr_t curMenuId = (GWorld && GWorld->UI()) ? GWorld->UI()->GetCurrentCommandMenuId() : 0;
        if (curMenuId != g_radialMenuState.prevMenuId)
        {
            int count = 0;
            if (curMenuId != 0 && GWorld && GWorld->UI())
            {
                count = GWorld->UI()->GetSquadSubmenuItems(
                    g_radialMenuState.actionLabels, g_radialMenuState.sliceKeys, kMaxRadialSlices);
            }
            if (count > 0)
            {
                g_radialMenuState.numSlices = count;
                g_radialMenuState.waitingForSubmenu = false;
                g_radialMenuState.submenuWaitFrames = 0;
            }
            else
            {
                SDLInput_CloseRadialMenu(false);
            }
        }
        else if (++g_radialMenuState.submenuWaitFrames > 6)
        {
            SDLInput_CloseRadialMenu(false);
        }
    }

    const bool aForHold = sGamepad && inGameplayRadial && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_SOUTH) != 0;
    const bool lbForHold = sGamepad && inGameplayRadial && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) != 0;
    const bool rbForHold = sGamepad && inGameplayRadial && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) != 0;
    const bool dpadUpDown = sGamepad && inGameplayRadial && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) != 0;
    const bool rtDrillDown = sGamepad && inGameplayRadial &&
                             (SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f) > 0.5f;
    static bool sRtDrillPrev = false;
    const bool rtDrillEdge = rtDrillDown && !sRtDrillPrev;
    sRtDrillPrev = rtDrillDown;

    const bool squadRootOpen = g_radialMenuState.open && g_radialMenuState.kind == RadialKind::SquadRoot;
    const bool squadSubOpen = g_radialMenuState.open && g_radialMenuState.kind == RadialKind::SquadSub;
    const bool squadAnyOpen = squadRootOpen || squadSubOpen;
    const bool utilRadialHeld = sGamepad && inGameplayRadial && !squadAnyOpen && rbForHold && !lbForHold;
    const bool actionRadialHeld = sGamepad && inGameplayRadial && !squadAnyOpen && !aForHold && !lbForHold && !rbForHold &&
                                  SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) != 0;
    const bool squadDpadValid = sGamepad && inGameplayRadial && !aForHold && !lbForHold && !rbForHold && dpadUpDown;

    static bool sActionRadialPrev = false;
    if (actionRadialHeld && !sActionRadialPrev)
    {
        if (PopulateActionRadialLabels())
        {
            g_radialMenuState.open = true;
            g_radialMenuState.openedByTouch = false;
            g_radialMenuState.kind = RadialKind::Action;
            g_radialMenuState.selectedSlice = -1;
        }
    }
    sActionRadialPrev = actionRadialHeld;

    static bool sSquadRadialPrev = false;
    static Uint64 sSquadOpenMs = 0;
    static bool sSquadHoldMode = false;
    const bool squadDpadEdge = squadDpadValid && !sSquadRadialPrev;
    sSquadRadialPrev = squadDpadValid;

    if (squadDpadEdge)
    {
        if (squadAnyOpen)
        {
            SDLInput_CloseRadialMenu(false);
        }
        else
        {
            SDLInput_OpenSquadRadial(false);
            sSquadOpenMs = SDL_GetTicks();
            sSquadHoldMode = false;
        }
    }

    const bool squadRootOpenNow = g_radialMenuState.open && g_radialMenuState.kind == RadialKind::SquadRoot;
    const bool squadSubOpenNow = g_radialMenuState.open && g_radialMenuState.kind == RadialKind::SquadSub;

    static bool sSquadDpadPrev = false;
    const bool squadDpadReleased = !dpadUpDown && sSquadDpadPrev;
    sSquadDpadPrev = dpadUpDown;

    const bool radialADown = sGamepad && inGameplayRadial && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_SOUTH) != 0;
    const bool radialBDown = sGamepad && inGameplayRadial && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_EAST) != 0;
    static bool sRadialAPrev = false;
    static bool sRadialBPrev = false;
    const bool radialAEdge = radialADown && !sRadialAPrev;
    const bool radialBEdge = radialBDown && !sRadialBPrev;
    sRadialAPrev = radialADown;
    sRadialBPrev = radialBDown;

    if (squadSubOpenNow)
    {
        if (!inGameplayRadial)
        {
            SDLInput_CloseRadialMenu(false);
        }
        else if (!g_radialMenuState.openedByTouch && sGamepad && !g_radialMenuState.waitingForSubmenu)
        {
            g_radialMenuState.aimX = rx;
            g_radialMenuState.aimY = ry;
            g_radialMenuState.selectedSlice = ComputeRadialSlice(rx, ry, g_radialMenuState.numSlices);

            // Commit via RT pull, A tap, or releasing D-Pad Up after holding; B goes back.
            if (rtDrillEdge || radialAEdge || (squadDpadReleased && sSquadHoldMode && g_radialMenuState.selectedSlice >= 0))
            {
                SDLInput_CloseRadialMenu(g_radialMenuState.selectedSlice >= 0);
            }
            else if (radialBEdge)
            {
                TapKey(SDL_SCANCODE_BACKSPACE);
                SDLInput_OpenSquadRadial(false);
            }
        }
    }
    else if (squadRootOpenNow && !g_radialMenuState.openedByTouch)
    {
        if (!inGameplayRadial || !sGamepad)
        {
            SDLInput_CloseRadialMenu(false);
        }
        else
        {
            if (dpadUpDown && (SDL_GetTicks() - sSquadOpenMs >= 250))
                sSquadHoldMode = true;
            g_radialMenuState.aimX = rx;
            g_radialMenuState.aimY = ry;
            g_radialMenuState.selectedSlice = ComputeRadialSlice(rx, ry, g_numSquadRadialSlices);

            if (rtDrillEdge || radialAEdge)
            {
                SDLInput_CloseRadialMenu(g_radialMenuState.selectedSlice >= 0);
            }
            else if (radialBEdge)
            {
                SDLInput_CloseRadialMenu(false);
            }
            else if (squadDpadReleased && sSquadHoldMode)
            {
                SDLInput_CloseRadialMenu(g_radialMenuState.selectedSlice >= 0);
            }
        }
    }
    else if (utilRadialHeld)
    {
        g_radialMenuState.open = true;
        g_radialMenuState.openedByTouch = false;
        g_radialMenuState.kind = RadialKind::Utility;
        g_radialMenuState.numSlices = g_numRadialSlices;
        g_radialMenuState.aimX = rx;
        g_radialMenuState.aimY = ry;
        g_radialMenuState.selectedSlice = ComputeRadialSlice(rx, ry, g_numRadialSlices);
    }
    else if (actionRadialHeld && g_radialMenuState.open && g_radialMenuState.kind == RadialKind::Action)
    {
        g_radialMenuState.aimX = rx;
        g_radialMenuState.aimY = ry;
        g_radialMenuState.selectedSlice = ComputeRadialSlice(rx, ry, g_radialMenuState.numSlices);
    }
    else if (g_radialMenuState.open && !g_radialMenuState.openedByTouch)
    {
        SDLInput_CloseRadialMenu(true);
    }
#endif

    const bool radialBlockingLook =
#ifdef __ANDROID__
        g_radialMenuState.open && !g_radialMenuState.openedByTouch;
#else
        false;
#endif
    if (!radialBlockingLook && (fabsf(rx) > 0.01f || fabsf(ry) > 0.01f))
    {
        const float lookScale = 0.2f * GInput.gamepad.lookSensitivity;
        float moveX = saturatef(rx * lookScale, -0.6f, 0.6f);
        float moveY = saturatef(ry * lookScale, -0.4f, 0.4f);
        if (GInput.gameFocusLost <= 0)
        {
            GInput.cursor.aimDeltaX += moveX;
            GInput.cursor.aimDeltaY += GInput.gamepad.reverseYStick ? -moveY : moveY;
        }
        GInput.cursor.cursorX += moveX;
        GInput.cursor.cursorY += moveY;
        GInput.mouse.cursorLastActive = Glob.uiTime;
        GInput.mouse.turnLastActive = Glob.uiTime;
    }

    // ---- Triggers → stickAxis (analog, 0..+1 unipolar) ----
    float rt = sGamepad ? SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f : 0.0f;
    float lt = sGamepad ? SDL_GetGamepadAxis(sGamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f : 0.0f;
    GInput.gamepad.stickAxis[2] = rt; // UAAxisThrust
    GInput.gamepad.stickAxis[5] = lt; // UAAxisRudder

    // ---- Buttons [0..11] with edge detection ----
    // [0]=A  [1]=B  [2]=X  [3]=Y  [4]=LB  [5]=RB
    // [6]=LT threshold  [7]=RT threshold
    // [8]=Back  [9]=Start  [10]=LThumb  [11]=RThumb
    static bool sPrev[N_JOYSTICK_BUTTONS] = {};
    const SDL_GamepadButton kButtons[12] = {
        SDL_GAMEPAD_BUTTON_SOUTH,          // [0] A
        SDL_GAMEPAD_BUTTON_EAST,           // [1] B
        SDL_GAMEPAD_BUTTON_WEST,           // [2] X
        SDL_GAMEPAD_BUTTON_NORTH,          // [3] Y
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,  // [4] LB
        SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, // [5] RB
        SDL_GAMEPAD_BUTTON_INVALID,        // [6] LT — threshold-based, see below
        SDL_GAMEPAD_BUTTON_INVALID,        // [7] RT — threshold-based
        SDL_GAMEPAD_BUTTON_BACK,           // [8] Back
        SDL_GAMEPAD_BUTTON_START,          // [9] Start
        SDL_GAMEPAD_BUTTON_LEFT_STICK,     // [10] LThumb
        SDL_GAMEPAD_BUTTON_RIGHT_STICK,    // [11] RThumb
    };
    for (int i = 0; i < N_JOYSTICK_BUTTONS; i++)
    {
        bool pressed;
        if (i == 6)
            pressed = lt > dzTrigger;
        else if (i == 7)
            pressed = rt > dzTrigger;
        else if (sGamepad)
            pressed = SDL_GetGamepadButton(sGamepad, kButtons[i]) != 0;
        else
            pressed = false;

        GInput.gamepad.stickButtons[i] = pressed ? 1.0f : 0.0f;
        GInput.gamepad.stickButtonsToDo[i] = pressed && !sPrev[i];
        sPrev[i] = pressed;
    }

    // ---- D-pad → 8-way stickPov ----
    // 0=N 1=NE 2=E 3=SE 4=S 5=SW 6=W 7=NW
    bool dpUp = sGamepad && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) != 0;
    bool dpDown = sGamepad && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) != 0;
    bool dpLeft = sGamepad && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) != 0;
    bool dpRight = sGamepad && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) != 0;
    int pov8 = -1;
    if (dpUp && dpRight)
        pov8 = 1;
    else if (dpRight && dpDown)
        pov8 = 3;
    else if (dpDown && dpLeft)
        pov8 = 5;
    else if (dpLeft && dpUp)
        pov8 = 7;
    else if (dpUp)
        pov8 = 0;
    else if (dpRight)
        pov8 = 2;
    else if (dpDown)
        pov8 = 4;
    else if (dpLeft)
        pov8 = 6;

    for (int i = 0; i < N_JOYSTICK_POV; i++)
    {
        GInput.gamepad.stickPov[i] = (pov8 == i);
        GInput.gamepad.stickPovToDo[i] = GInput.gamepad.stickPov[i] && !GInput.gamepad.stickPovOld[i];
        GInput.gamepad.stickPovOld[i] = GInput.gamepad.stickPov[i];
    }

    // ---- Arma-style tap/hold triggers & stances + focused LB/RB combat/radio chords ----
    {
        struct ModifierChord
        {
            bool requireLB;
            SDL_GamepadButton button;
            SDL_Scancode scancode;
        };
        static const ModifierChord kChords[] = {
            // LB chords (freelook + quick combat actions)
            {true,  SDL_GAMEPAD_BUTTON_EAST,        SDL_SCANCODE_TAB},         // LB + B: Lock Target
            {true,  SDL_GAMEPAD_BUTTON_RIGHT_STICK, SDL_SCANCODE_KP_MULTIPLY}, // LB + R3: Free Camera Toggle
            {true,  SDL_GAMEPAD_BUTTON_DPAD_UP,     SDL_SCANCODE_KP_PLUS},     // LB + Up: Zoom In
            {true,  SDL_GAMEPAD_BUTTON_DPAD_DOWN,  SDL_SCANCODE_KP_MINUS}, // LB + Down: Zoom Out
            {true,  SDL_GAMEPAD_BUTTON_DPAD_LEFT,  SDL_SCANCODE_X},        // LB + Left: Lean Left
            {true,  SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_SCANCODE_C},        // LB + Right: Lean Right
            // Direct D-Pad Left/Right (radio channels; Squad radial is D-Pad Up hold, Action is D-Pad Down hold)
            {false, SDL_GAMEPAD_BUTTON_DPAD_LEFT,  SDL_SCANCODE_COMMA},    // Left: Prev Channel
            {false, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_SCANCODE_PERIOD},   // Right: Next Channel
        };
        constexpr int kNumChords = sizeof(kChords) / sizeof(kChords[0]);
        static bool sChordActive[kNumChords] = {};

        const bool inGameplay = GApp && GApp->IsInGameplay();
        if (!inGameplay)
            ReleaseHeldRadialTools();
        const bool lbHeld = inGameplay && sGamepad && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) != 0;
        const bool rbHeld = inGameplay && sGamepad && SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) != 0;
        const DWORD ts = GlobalTickCount();
        const Uint64 nowMs = SDL_GetTicks();

        for (int i = 0; i < kNumChords; ++i)
        {
            const bool modHeld = kChords[i].requireLB ? (lbHeld && !rbHeld) : (inGameplay && sGamepad && !lbHeld && !rbHeld);
            const bool active = modHeld && SDL_GetGamepadButton(sGamepad, kChords[i].button) != 0;
            if (active != sChordActive[i])
            {
                sChordActive[i] = active;
                SDLInput_BufferKeyEvent(kChords[i].scancode, active, ts);
            }
        }

        // LT (Infantry only): Tap (<220ms) = ADS/Optics (V); Hold (>=220ms) = Zoom In (KP_PLUS).
        // R3 (Right Stick click): In Infantry, Hold = Secondary Zoom; in Vehicles/Spectator,
        // Tap (<220ms) = Optics/Viewport (V) and Hold (>=220ms) = Zoom In (KP_PLUS), keeping LT free for brake/reverse.
        const InputContext inputCtx = InputSubsystem::Instance().GetContext();
        const bool ltZoomAllowed = inGameplay && (inputCtx == InputContext::Infantry);
        static bool sLtPrev = false;
        static bool sLtZoomActive = false;
        static bool sZoomKeyHeld = false;
        static Uint64 sLtDownMs = 0;
        const bool ltDown = ltZoomAllowed && sGamepad && lt > dzTrigger;
        if (ltDown && !sLtPrev)
        {
            sLtDownMs = nowMs;
            sLtZoomActive = false;
        }
        if (ltDown && !sLtZoomActive && (nowMs - sLtDownMs >= 220))
        {
            sLtZoomActive = true;
        }
        if (!ltDown && sLtPrev)
        {
            if (sLtZoomActive)
            {
                sLtZoomActive = false;
            }
            else if (ltZoomAllowed)
            {
                TapKey(SDL_SCANCODE_V);
            }
        }
        sLtPrev = ltDown;

        static bool sR3Prev = false;
        static bool sR3ZoomActive = false;
        static Uint64 sR3DownMs = 0;
        const bool r3Down = inGameplay && sGamepad && !lbHeld && !rbHeld &&
                            SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK) != 0;
        if (inputCtx == InputContext::Infantry)
        {
            sR3ZoomActive = r3Down;
        }
        else
        {
            if (r3Down && !sR3Prev)
            {
                sR3DownMs = nowMs;
                sR3ZoomActive = false;
            }
            if (r3Down && !sR3ZoomActive && (nowMs - sR3DownMs >= 220))
            {
                sR3ZoomActive = true;
            }
            if (!r3Down && sR3Prev)
            {
                if (sR3ZoomActive)
                    sR3ZoomActive = false;
                else if (inGameplay)
                    TapKey(SDL_SCANCODE_V);
            }
        }
        sR3Prev = r3Down;

        const bool wantZoom = sLtZoomActive || sR3ZoomActive;
        if (wantZoom != sZoomKeyHeld)
        {
            sZoomKeyHeld = wantZoom;
            SDLInput_BufferKeyEvent(SDL_SCANCODE_KP_PLUS, sZoomKeyHeld, ts);
        }

        // A: Hold A + D-Pad Up/Down scrolls the game's base action menu ([ / ]); pull LT/RT to cancel; release A executes (RETURN).
        static bool sAPrev = false;
        static bool sACancelled = false;
        static bool sADpadUpPrev = false;
        static bool sADpadDownPrev = false;
        const bool radialOpenForA =
#ifdef __ANDROID__
            g_radialMenuState.open;
#else
            false;
#endif
        const bool aActionDown = inGameplay && !radialOpenForA && sGamepad && !lbHeld && !rbHeld &&
                                 SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_SOUTH) != 0;
        if (radialOpenForA)
        {
            sAPrev = false;
            sACancelled = false;
            sADpadUpPrev = false;
            sADpadDownPrev = false;
        }
        else
        {
            if (aActionDown)
            {
                if (!sAPrev)
                {
                    sACancelled = false;
                    if (GWorld && GWorld->UI())
                        GWorld->UI()->ShowActionMenu();
                }
                if (lt > dzTrigger || rt > dzTrigger)
                    sACancelled = true;
                if (dpUp && !sADpadUpPrev)
                    TapKey(SDL_SCANCODE_LEFTBRACKET);
                if (dpDown && !sADpadDownPrev)
                    TapKey(SDL_SCANCODE_RIGHTBRACKET);
            }
            else if (sAPrev)
            {
                if (inGameplay && !sACancelled)
                    TapKey(SDL_SCANCODE_RETURN);
                sACancelled = false;
            }
            sAPrev = aActionDown;
            sADpadUpPrev = aActionDown && dpUp;
            sADpadDownPrev = aActionDown && dpDown;
        }

        // Tank / Vehicle Commander: X acts as Left Click (Move-to-cursor / Direct Order) and LT acts as Right Click (Target unit under cursor)
        const InputContextResolution ctxRes =
            (inGameplay && GWorld) ? ResolveGameplayInputContext(GWorld->PlayerOn()) : InputContextResolution{};
        const bool isCommanderSeat = inGameplay && !radialOpenForA && (ctxRes.seat == InputSeatContext::Commander);
        const bool xCmdClick = isCommanderSeat && sGamepad && !lbHeld && !rbHeld &&
                               SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_WEST) != 0;
        static bool sCmdClickPrev = false;
        if (xCmdClick != sCmdClickPrev)
        {
            sCmdClickPrev = xCmdClick;
            SDLInput_BufferMouseButton(0, xCmdClick);
        }
        const bool ltCmdTarget = isCommanderSeat && sGamepad && !lbHeld && !rbHeld && (lt > dzTrigger);
        static bool sCmdTargetPrev = false;
        if (ltCmdTarget != sCmdTargetPrev)
        {
            sCmdTargetPrev = ltCmdTarget;
            SDLInput_BufferMouseButton(1, ltCmdTarget);
        }
        if (isCommanderSeat)
        {
            GInput.gamepad.stickButtons[2] = 0.0f;
            GInput.gamepad.stickButtonsToDo[2] = false;
        }
        if (radialOpenForA)
        {
            GInput.gamepad.stickAxis[2] = 0.0f;
            GInput.gamepad.stickButtons[7] = 0.0f;
            GInput.gamepad.stickButtonsToDo[7] = false;
        }

        // B: On foot: Tap (<250ms) = Crouch/Stand (Q); Hold (>=250ms) = Prone (Z).
        //    In vehicles/aircraft: Tap (<150ms) = Lock Next Target (TAB); Hold (>=150ms) = Target under cursor (RMB).
        static bool sBPrev = false;
        static bool sBHoldFired = false;
        static bool sBRmbHeld = false;
        static Uint64 sBDownMs = 0;
        const bool bDown = inGameplay && !radialOpenForA && sGamepad && !lbHeld && !rbHeld &&
                           SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_EAST) != 0;
        if (bDown && !sBPrev)
        {
            sBDownMs = nowMs;
            sBHoldFired = false;
        }
        if (inputCtx == InputContext::Infantry)
        {
            if (sBRmbHeld)
            {
                sBRmbHeld = false;
                SDLInput_BufferMouseButton(1, false);
            }
            if (bDown && !sBHoldFired && (nowMs - sBDownMs >= 250))
            {
                sBHoldFired = true;
                TapKey(SDL_SCANCODE_Z);
            }
            if (!bDown && sBPrev && !sBHoldFired && inGameplay)
            {
                TapKey(SDL_SCANCODE_Q);
            }
        }
        else
        {
            if (bDown && !sBHoldFired && (nowMs - sBDownMs >= 150))
            {
                sBHoldFired = true;
                sBRmbHeld = true;
                SDLInput_BufferMouseButton(1, true);
            }
            if (!bDown && sBPrev)
            {
                if (sBRmbHeld)
                {
                    sBRmbHeld = false;
                    SDLInput_BufferMouseButton(1, false);
                }
                else if (!sBHoldFired && inGameplay)
                {
                    TapKey(SDL_SCANCODE_TAB);
                }
            }
        }
        sBPrev = bDown;

        // BACK/Select: Tap (<260ms) = Map (M); Hold (>=260ms) = 1st/3rd Person View (KP_ENTER)
        static bool sBackPrev = false;
        static bool sBackHoldFired = false;
        static Uint64 sBackDownMs = 0;
        const bool backDown = inGameplay && sGamepad && !lbHeld && !rbHeld &&
                              SDL_GetGamepadButton(sGamepad, SDL_GAMEPAD_BUTTON_BACK) != 0;
        if (backDown && !sBackPrev)
        {
            sBackDownMs = nowMs;
            sBackHoldFired = false;
        }
        if (backDown && !sBackHoldFired && (nowMs - sBackDownMs >= 260))
        {
            sBackHoldFired = true;
            TapKey(SDL_SCANCODE_KP_ENTER);
        }
        if (!backDown && sBackPrev && !sBackHoldFired && inGameplay)
        {
            TapKey(SDL_SCANCODE_M);
        }
        sBackPrev = backDown;

        // Suppress base face/dpad actions while a shoulder modifier is held so chords don't double-fire.
        if (lbHeld || rbHeld)
        {
            for (int i = 0; i < 4; ++i)
            {
                GInput.gamepad.stickButtons[i] = 0.0f;
                GInput.gamepad.stickButtonsToDo[i] = false;
            }
            for (int i = 0; i < N_JOYSTICK_POV; ++i)
            {
                GInput.gamepad.stickPov[i] = false;
                GInput.gamepad.stickPovToDo[i] = false;
            }
        }
    }

#ifdef __ANDROID__
    // Re-hide touch controls when real controller input resumes after a touchscreen tap.
    if (sGamepad && g_mobileTouchControlsVisible && !hasSyntheticLeftStick)
    {
        bool anyButton = (pov8 >= 0);
        for (int i = 0; !anyButton && i < N_JOYSTICK_BUTTONS; i++)
            anyButton = GInput.gamepad.stickButtons[i] > 0.0f;
        const bool anyAxis =
            fabsf(lx) > 0.01f || fabsf(ly) > 0.01f || fabsf(rx) > 0.01f || fabsf(ry) > 0.01f;
        if (anyButton || anyAxis)
            g_mobileTouchControlsVisible = false;
    }
#endif

    // ---- jAxisLast hysteresis (same thresholds as DI version: 20/80 in -100..100) ----
    const int jTHold = 20;
    const int jBigTHold = 80;
    for (int i = 0; i < N_JOYSTICK_AXES; i++)
    {
        int intAxis = (int)(GInput.gamepad.stickAxis[i] * 100.f);
        if (abs(intAxis - GInput.gamepad.jAxisLast[i]) > jTHold)
        {
            GInput.gamepad.jAxisLast[i] = intAxis;
            GInput.gamepad.jAxisLastActive[i] = Glob.uiTime;
        }
        if (abs(intAxis - GInput.gamepad.jAxisBigLast[i]) > jBigTHold)
        {
            GInput.gamepad.jAxisBigLast[i] = intAxis;
            GInput.gamepad.jAxisBigLastActive[i] = Glob.uiTime;
        }
    }

    if (GInput.gamepad.stickPovToDo[0])
        SDLInput_BufferControllerUiAction(ControllerUiAction::NavigateUp, true);
    if (GInput.gamepad.stickPovToDo[4])
        SDLInput_BufferControllerUiAction(ControllerUiAction::NavigateDown, true);
    if (GInput.gamepad.stickPovToDo[6])
        SDLInput_BufferControllerUiAction(ControllerUiAction::NavigateLeft, true);
    if (GInput.gamepad.stickPovToDo[2])
        SDLInput_BufferControllerUiAction(ControllerUiAction::NavigateRight, true);

    // Left stick is editor-only UI navigation. Main menus keep their old D-pad/button path.
    constexpr float kLeftStickEditorThreshold = 0.50f;
    const bool stickUp = ly < -kLeftStickEditorThreshold;
    const bool stickDown = ly > kLeftStickEditorThreshold;
    const bool stickLeft = lx < -kLeftStickEditorThreshold;
    const bool stickRight = lx > kLeftStickEditorThreshold;
    const bool editorUiActive = GWorld->IsEditorControllerUiActive();
    static bool sEditorControllerMouseLeft = false;
    const bool controllerMouseLeft = GInput.gamepad.stickButtons[0] > 0.0f;
    if (editorUiActive && controllerMouseLeft != sEditorControllerMouseLeft)
    {
        sEditorControllerMouseLeft = controllerMouseLeft;
        SDLInput_BufferControllerUiAction(
            sEditorControllerMouseLeft ? ControllerUiAction::PrimaryDown : ControllerUiAction::PrimaryUp, false);
    }
    else if (!editorUiActive && sEditorControllerMouseLeft)
    {
        sEditorControllerMouseLeft = false;
        SDLInput_BufferControllerUiAction(ControllerUiAction::PrimaryUp, false);
    }

    if (editorUiActive)
        BufferControllerEditorDirection(stickUp, stickDown, stickLeft, stickRight);
    else
        sControllerEditorUiLayout.ResetDirections();
    BufferControllerFaceAndShoulderIntents(editorUiActive);

    sRumble.Update(sGamepad);
}

static bool SkipKeys = false;

void SetSkipKeys_SDL(bool skip)
{
    SkipKeys = skip;
}
