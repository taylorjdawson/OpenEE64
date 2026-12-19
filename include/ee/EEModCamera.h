// EEModCamera: the camera's shape the mods declare (new unit, not in the original game; Mods/EEModCamera.cpp).
//
// A mod declares the shape as it starts: a script's ee.camera_shape while the mod's scripts first run, a native
// module's EEModHost::mSetCameraShape from its EEModMain (ee/EEModNative.h):
//
//     ee.camera_shape{field_of_view = 50, view_distance = 100, fog_start = 0.5}
//
//     // a native module's, in its EEModMain(inHost, inMod) (0: a field left to the game):
//     inHost->mSetCameraShape(inMod, 50.0f, 100.0f, 0.5f);
//
// field_of_view: the camera's angle in degrees (the game's 30), widened for a wide window as the game's is (Hor+,
// EECameraControl.cpp); view_distance: how far the camera sees at the normal zoom (its rear clipping, the game's 35),
// grown by the settings' Max Zoom as the game's; fog_start: where the haze begins, a fraction of the rear clipping
// distance (the game's: a band of fixed depth before it, SetSceneFog). Any field may be left out; for each field the
// last mod in load order that gave it wins. A cosmetic mod declares it too: it is what is drawn, nothing the
// simulation reads. The free camera, the far rear clipping and the cinematics' camera mode keep their own distances,
// as with Max Zoom; fog_start is a fraction of those there too.
#ifndef EE_MODCAMERA_H
#define EE_MODCAMERA_H

#include <string>

// Live camera values before Max Zoom and aspect correction. Eye is a negative offset,
// rear and terrain reach are positive distances in tiles, field of view is in radians.
enum EECameraRangeKind {
    kCameraRangeEye, kCameraRangeRear, kCameraRangeLift, kCameraRangeFov
};
float EEGetCameraRange(long inKind);

// A camera's shape, each field 0 where it is the game's
struct EEModCameraShape {
    float mFieldOfView;                     // degrees, above 0 and below 180
    float mViewDistance;                    // at the normal zoom, above 0
    float mFogStart;                        // a fraction of the rear clipping distance, above 0 and below 1
};

// The shape the mod inModID declares (inIsScript: its script's ee.camera_shape, else its native module's), after the
// shapes of the mods before it in load order -> false and why not when a field is out of its range
bool EEModDeclareCameraShape(const std::string& inModID, const EEModCameraShape& inShape, bool inIsScript,
                             std::string& outWhy);
// The shape the running mods declared, field by field the last mod's in load order that gave it (0: the game's); read
// at every frame
const EEModCameraShape& EEModGetCameraShape();
// Every shape of the mod inModID dropped (its mod is left out: EEModDropRegistrations, ee/EEModManager.h)
void EEModDropCameraShapes(const std::string& inModID);
// Every shape a script declared dropped (the script states are about to close; the scripts that run again declare
// theirs)
void EEModDropScriptCameraShapes();

#endif
