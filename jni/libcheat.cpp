#include <algorithm>
#include <cmath>
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unordered_map>
#include <unistd.h>
#include <android/log.h>
#include "dobby.h"

#define LOG_TAG "bp_cheat"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

struct Il2CppDomain;
struct Il2CppAssembly;
struct Il2CppImage;
struct Il2CppClass;
struct Il2CppField;

struct Il2CppMethodInfo {
    void* methodPointer;
};

struct Vector3 {
    float x;
    float y;
    float z;
};

struct Quaternion {
    float x;
    float y;
    float z;
    float w;
};

struct Vector2 {
    float x;
    float y;
};

struct InputEventData {
    int32_t type;
    Vector3 position;
};

static_assert(sizeof(InputEventData) == 0x10,
              "Unexpected Unity InputEvent layout");

struct TouchData {
    int32_t fingerId;
    Vector2 position;
    Vector2 rawPosition;
    Vector2 deltaPosition;
    float timeDelta;
    int32_t tapCount;
    int32_t phase;
    int32_t type;
    float pressure;
    float maximumPossiblePressure;
    float radius;
    float radiusVariance;
    float altitudeAngle;
    float azimuthAngle;
};

static_assert(sizeof(TouchData) == 0x44, "Unexpected Unity Touch layout");

struct RuntimeApi {
    void* handle;
    Il2CppDomain* (*domainGet)();
    const Il2CppAssembly** (*domainGetAssemblies)(const Il2CppDomain*, size_t*);
    const Il2CppImage* (*assemblyGetImage)(const Il2CppAssembly*);
    const char* (*imageGetName)(const Il2CppImage*);
    Il2CppClass* (*classFromName)(const Il2CppImage*, const char*, const char*);
    Il2CppClass* (*classGetNestedTypes)(Il2CppClass*, void**);
    const char* (*classGetName)(Il2CppClass*);
    const Il2CppMethodInfo* (*classGetMethodFromName)(Il2CppClass*, const char*, int);
    Il2CppField* (*classGetFieldFromName)(Il2CppClass*, const char*);
    size_t (*fieldGetOffset)(Il2CppField*);
    Il2CppClass* (*objectGetClass)(void*);
    void* (*threadAttach)(Il2CppDomain*);
    void* (*stringNew)(const char*);
    void* (*classGetType)(Il2CppClass*);
    void* (*typeGetObject)(void*);
};

struct MethodRef {
    const Il2CppMethodInfo* info = nullptr;
    void* address = nullptr;
};

struct Bindings {
    RuntimeApi api{};
    const Il2CppImage* gameImage = nullptr;
    const Il2CppImage** images = nullptr;
    size_t imageCount = 0;

    Il2CppClass* constructionUIClass = nullptr;
    Il2CppClass* levelManagerClass = nullptr;
    Il2CppClass* contraptionClass = nullptr;
    Il2CppClass* basePartClass = nullptr;
    Il2CppClass* ingameCameraClass = nullptr;
    Il2CppClass* gameProgressClass = nullptr;
    Il2CppClass* gameModeClass = nullptr;
    Il2CppClass* cakeRaceModeClass = nullptr;
    Il2CppClass* customizationManagerClass = nullptr;
    Il2CppClass* gameDataClass = nullptr;
    Il2CppClass* sandboxLevelsClass = nullptr;
    Il2CppClass* partDescClass = nullptr;
    Il2CppClass* inSettingsClass = nullptr;
    Il2CppClass* powerupButtonClass = nullptr;
    Il2CppClass* guiManagerClass = nullptr;
    Il2CppClass* guiPointerClass = nullptr;
    Il2CppClass* inGameFlightMenuClass = nullptr;
    Il2CppClass* buttonClass = nullptr;
    Il2CppClass* widgetClass = nullptr;
    Il2CppClass* partCounterClass = nullptr;

    MethodRef constructionUpdate;
    MethodRef constructionAwake;
    MethodRef canPlacePart;
    MethodRef canMoveOnGrid;
    MethodRef moveOnGrid;
    MethodRef setPartPos;
    MethodRef contraptionValidate;
    MethodRef getIngameCamera;
    MethodRef getLevelManager;
    MethodRef levelManagerGetConstructionUI;
    MethodRef constructionUIIsDragging;
    MethodRef guiManagerGetPointer;
    MethodRef levelManagerSetGameState;
    MethodRef levelManagerGetPartTypeCount;
    MethodRef gameModeOnPigOutOfBounds;
    MethodRef cakeRaceModeOnPigOutOfBounds;
    MethodRef cameraUpdate;
    MethodRef cameraUpdateFollow;
    MethodRef cameraUpdateGame;
    MethodRef cameraUpdateBuilding;
    MethodRef enforceCameraLimits;
    MethodRef getPanDelta;
    MethodRef cameraGetZoomDelta;
    MethodRef cameraDoPanning;
    MethodRef gameProgressSetBool;
    MethodRef gameProgressUpdate;
    MethodRef gameProgressBluePrintCount;
    MethodRef gameProgressNightVisionCount;
    MethodRef gameProgressSuperGlueCount;
    MethodRef gameProgressSuperMagnetCount;
    MethodRef gameProgressTurboChargeCount;
    MethodRef gameProgressSetSandboxUnlocked;
    MethodRef gameProgressUnlockButton;
    MethodRef gameProgressGetSandboxUnlocked;
    MethodRef customizationGetAllTierParts;
    MethodRef customizationIsPartUnlocked;
    MethodRef customizationIsPartNew;
    MethodRef customizationUnlockPart;
    MethodRef partDescGetCurrentCount;
    MethodRef powerupButtonSetText;
    MethodRef levelManagerGetSuperBluePrintsAllowed;
    MethodRef wpfGetGameData;
    MethodRef gameDataGetPart;
    MethodRef gameDataGetCustomPart;
    MethodRef customPartInfoGetPartList;
    MethodRef unityObjectInstantiate;
    MethodRef unityObjectSetName;
    MethodRef sandboxLevelsGetLevels;
    MethodRef inSettingsGetBool;
    MethodRef partCounterGetAtlasMaterial;

    MethodRef cameraGetOrthographicSize;
    MethodRef inputGetTouchCount;
    MethodRef inputGetTouchInjected;
    MethodRef timeGetDeltaTime;
    MethodRef screenGetHeight;
    MethodRef inGameFlightMenuOnEnable;
    MethodRef buttonOnActivate;
    MethodRef widgetSendInput;
    MethodRef gameObjectSetActive;
    MethodRef gameObjectGetTransform;
    MethodRef gameObjectGetComponent;
    MethodRef componentGetGameObject;
    MethodRef componentGetTransform;
    MethodRef transformSetParent;
    MethodRef transformSetLocalPosition;
    MethodRef screenGetWidth;

    size_t uiSelectedElementOffset = 0;
    size_t uiClearButtonOffset = 0;
    size_t uiPlayButtonOffset = 0;
    size_t uiAllowDragPlacementOffset = 0;
    size_t uiPointerTimeOffset = 0;
    size_t uiPartDescsOffset = 0;
    size_t partDescUseCountOffset = 0;
    size_t partDescMaxCountOffset = 0;
    size_t basePartConstructionIconOffset = 0;
    size_t basePartCustomPartIndexOffset = 0;
    void* basePartTypeObject = nullptr;
    size_t levelManagerSandboxOffset = 0;
    size_t guiPointerOnWidgetOffset = 0;
    size_t guiPointerSecondaryDownOffset = 0;
    size_t contraptionPartsOffset = 0;
    size_t contraptionPartMapOffset = 0;
    size_t partCoordXOffset = 0;
    size_t partCoordYOffset = 0;
    size_t cameraObjectOffset = 0;
    size_t cameraStateOffset = 0;
    size_t cameraPanPositionOffset = 0;
    size_t cameraPanningVelocityOffset = 0;
    size_t cameraIsPanningOffset = 0;
    size_t cameraPanStartPositionOffset = 0;
    size_t cameraPanTouchFingerIdOffset = 0;
    size_t cameraIsStartingPanOffset = 0;
    size_t cameraPanningSpeedOffset = 0;
    size_t cameraFreeModeOffset = 0;
    size_t cameraAutoZoomEnabledOffset = 0;
    size_t cameraAutoZoomAmountOffset = 0;
    size_t cameraReturningToDefaultPositionOffset = 0;
    size_t cameraReturnToCenterTimerOffset = 0;
    size_t cameraMaxZoomOffset = 0;
    size_t cameraMinZoomOffset = 0;
    size_t levelManagerGameStateOffset = 0;
    size_t gameDataSandboxLevelsOffset = 0;
    size_t gameDataPartsOffset = 0;
    size_t levelManagerSuperGlueAllowedOffset = 0;
    size_t levelManagerSuperMagnetAllowedOffset = 0;
    size_t levelManagerTurboChargeAllowedOffset = 0;
    size_t flightMenuSnapshotButtonOffset = 0;

};

static Bindings g_bindings;

using ConstructionUpdateFn = void (*)(void*, const Il2CppMethodInfo*);
using CanPlacePartFn = bool (*)(void*, int32_t, int32_t, const Il2CppMethodInfo*);
using CanMoveOnGridFn = bool (*)(void*, int32_t, int32_t, const Il2CppMethodInfo*);
using MoveOnGridFn = void (*)(void*, int32_t, int32_t, const Il2CppMethodInfo*);
using SetPartPosFn = void (*)(void*, int32_t, int32_t, void*, const Il2CppMethodInfo*);
using GetIngameCameraFn = void* (*)(const Il2CppMethodInfo*);
using GetLevelManagerFn = void* (*)(const Il2CppMethodInfo*);
using LevelManagerGetConstructionUIFn = void* (*)(void*, const Il2CppMethodInfo*);
using ConstructionUIIsDraggingFn = bool (*)(void*, const Il2CppMethodInfo*);
using GuiManagerGetPointerFn = void* (*)(const Il2CppMethodInfo*);
using LevelManagerSetGameStateFn = void (*)(void*, int32_t, const Il2CppMethodInfo*);
using PigOutOfBoundsFn = void (*)(void*, void*, const Il2CppMethodInfo*);
using CameraUpdateFn = void (*)(void*, const Il2CppMethodInfo*);
using CameraUpdateFollowFn = void (*)(void*, Vector3*, float*, const Il2CppMethodInfo*);
using CameraUpdateGameFn = void (*)(void*, Vector3*, float*, const Il2CppMethodInfo*);
using CameraUpdateBuildingFn = void (*)(void*, Vector3*, float*, const Il2CppMethodInfo*);
using EnforceCameraLimitsFn = void (*)(void*, Vector3*, float*, const Il2CppMethodInfo*);
using GetPanDeltaFn = Vector3 (*)(void*, const Il2CppMethodInfo*);
using CameraGetZoomDeltaFn = float (*)(void*, const Il2CppMethodInfo*);
using CameraDoPanningFn = void (*)(void*, const Il2CppMethodInfo*);
using PowerupButtonSetTextFn = void (*)(void*, void*, const Il2CppMethodInfo*);
using StaticIntCountFn = int32_t (*)(const Il2CppMethodInfo*);
using ListGetCountFn = int32_t (*)(void*, const Il2CppMethodInfo*);
using ListGetItemFn = void* (*)(void*, int32_t, const Il2CppMethodInfo*);
using CollectionClearFn = void (*)(void*, const Il2CppMethodInfo*);
using CameraGetFloatFn = float (*)(void*, const Il2CppMethodInfo*);
using InputGetTouchCountFn = int32_t (*)(const Il2CppMethodInfo*);
using InputGetTouchInjectedFn = void (*)(int32_t, TouchData*, const Il2CppMethodInfo*);
using ScreenGetHeightFn = int32_t (*)(const Il2CppMethodInfo*);
using ScreenGetWidthFn = int32_t (*)(const Il2CppMethodInfo*);
using TimeGetDeltaTimeFn = float (*)(const Il2CppMethodInfo*);
using InSettingsGetBoolFn = bool (*)(int32_t, const Il2CppMethodInfo*);
using InGameFlightMenuOnEnableFn = void (*)(void*, const Il2CppMethodInfo*);
using ButtonOnActivateFn = void (*)(void*, const Il2CppMethodInfo*);
using WidgetSendInputFn = void (*)(void*, InputEventData, const Il2CppMethodInfo*);
using GameObjectSetActiveFn = void (*)(void*, bool, const Il2CppMethodInfo*);
using GameObjectGetTransformFn = void* (*)(void*, const Il2CppMethodInfo*);
using ComponentGetGameObjectFn = void* (*)(void*, const Il2CppMethodInfo*);
using ComponentGetTransformFn = void* (*)(void*, const Il2CppMethodInfo*);
using TransformSetParentFn = void (*)(void*, void*, bool, const Il2CppMethodInfo*);
using TransformSetLocalPositionFn = void (*)(void*, Vector3, const Il2CppMethodInfo*);

static ConstructionUpdateFn orig_ConstructionUI_Update = nullptr;
static void (*orig_ConstructionUI_Awake)(void*, const Il2CppMethodInfo*) = nullptr;
static ConstructionUpdateFn orig_GameProgress_Update = nullptr;
static CanPlacePartFn orig_CanPlacePartAtGridCell = nullptr;
static int (*orig_GetPartTypeCount)(void*, int32_t,
                                   const Il2CppMethodInfo*) = nullptr;
static int (*orig_PartDescGetCurrentCount)(void*,
                                           const Il2CppMethodInfo*) = nullptr;
static void* (*orig_PartCounterGetAtlasMaterial)(void*, void*, int32_t,
                                                  const Il2CppMethodInfo*) = nullptr;
static PowerupButtonSetTextFn orig_PowerupButton_SetText = nullptr;
static StaticIntCountFn orig_UnlimitedPowerupCounts[5] = {};
static CanMoveOnGridFn orig_CanMoveOnGrid = nullptr;
static MoveOnGridFn orig_MoveOnGrid = nullptr;
static bool (*orig_ContraptionValidate)(void*, const Il2CppMethodInfo*) = nullptr;
static CameraUpdateFn orig_IngameCamera_Update = nullptr;
static CameraUpdateFollowFn orig_IngameCamera_UpdateCameraFollow = nullptr;
static CameraUpdateGameFn orig_IngameCamera_UpdateGameCamera = nullptr;
static CameraUpdateBuildingFn orig_IngameCamera_UpdateCameraBuilding = nullptr;
static EnforceCameraLimitsFn orig_EnforceCameraLimits = nullptr;
static GetPanDeltaFn orig_GetPanDelta = nullptr;
static CameraGetZoomDeltaFn orig_GetZoomDelta = nullptr;
static CameraDoPanningFn orig_DoPanning = nullptr;
static LevelManagerSetGameStateFn orig_LevelManager_SetGameState = nullptr;
static PigOutOfBoundsFn orig_GameMode_OnPigOutOfBounds = nullptr;
static PigOutOfBoundsFn orig_CakeRaceMode_OnPigOutOfBounds = nullptr;
static bool (*orig_GetSuperBluePrintsAllowed)(void*, const Il2CppMethodInfo*) = nullptr;
static bool (*orig_CustomizationIsPartNew)(void*, const Il2CppMethodInfo*) = nullptr;
static void* g_emptyIl2CppString = nullptr;
static bool g_loggedEmptyTextAllocationError = false;
static InSettingsGetBoolFn orig_INSettings_GetBool = nullptr;
static InGameFlightMenuOnEnableFn orig_InGameFlightMenu_OnEnable = nullptr;
static ButtonOnActivateFn orig_Button_OnActivate = nullptr;
static WidgetSendInputFn orig_Widget_SendInput = nullptr;

struct ListMethodCache {
    Il2CppClass* klass = nullptr;
    MethodRef getCount;
    MethodRef getItem;
};

struct ClearMethodCache {
    Il2CppClass* klass = nullptr;
    MethodRef clear;
};

struct ZoomLimits {
    float originalMax = 0.0f;
    float originalMin = 0.0f;
    bool overridden = false;
};

static ListMethodCache g_listMethods;
static ClearMethodCache g_clearMethod;
static std::unordered_map<void*, ZoomLimits> g_zoomLimits;

static constexpr int32_t kBuildingCameraState = 4;
static constexpr int32_t kBuildingLevelState = 1;
static constexpr int32_t kUnlimitedInventoryCount = 1061109567;
static constexpr int32_t kUndefinedLevelState = 0;
static constexpr int32_t kIntroPreviewLevelState = 2;
static constexpr int32_t kPreviewWhileBuildingLevelState = 4;
static constexpr int32_t kPreviewWhileRunningLevelState = 5;
static constexpr int32_t kRunningLevelState = 6;
static constexpr float kBuildZoomMax = 300.0f;
static constexpr float kModdedRunZoomMax = 300.0f;
static constexpr float kRunZoomMin = 1.0f;
static constexpr float kCameraDepth = -15.0f;
static constexpr int32_t kInfiniteGridFeature = 17;
static constexpr int32_t kRenderInfiniteGridFeature = 18;
static constexpr int32_t kPartCounterFeature = 19;
static constexpr int32_t kCancelPigBoundsDetectionFeature = 34;
static constexpr int32_t kSetBuildingButtonPositionFeature = 30;
static constexpr int32_t kCancelPartValidationFeature = 32;
static constexpr int32_t kPartPlacementOperationFeature = 25;
static constexpr int32_t kPartDeletionOperationFeature = 26;
static constexpr int32_t kPartDeselectionOperationFeature = 27;
static constexpr float kBuildPanMultiplier = 1.0f;
static constexpr float kBuildZoomMultiplier = 1.0f;
static constexpr float kPanStartThresholdPixels = 30.0f;
static constexpr float kPartDeleteHoldSeconds = 0.4f;
static bool g_loggedBuildCamera = false;
static bool g_loggedCameraPan = false;
static bool g_loggedCameraLimits = false;
static bool g_loggedCameraZoom = false;
static bool g_loggedSelectionBypass = false;
static bool g_loggedCameraTouch = false;
static bool g_loggedBuildCameraStart = false;
static bool g_loggedManualCamera = false;
static bool g_loggedBuildFollowRemoved = false;
static bool g_loggedIntroPreviewSkipped = false;
static bool g_manualCameraEnabled = false;
static bool g_uiButtonConsumedForTouch = false;
static bool g_cameraToggleConsumedForTouch = false;
static void* g_cameraToggleButtonObject = nullptr;
static bool g_loggedCameraToggleCreated = false;
static void* g_partDeleteHoldUI = nullptr;
static int32_t g_partDeleteHoldFingerId = -1;
static float g_partDeleteHoldTime = 0.0f;
static bool g_partDeleteHoldTriggered = false;
static bool g_unlocksApplied = false;
static bool g_loggedUnlockWait = false;
static bool g_loggedPowerupFlags = false;
static bool g_loggedPigOutOfBoundsIgnored = false;
static bool g_loggedUnlimitedBuilderStock = false;
static bool g_loggedPartIconLookupUnavailable = false;
static bool g_loggedContraptionValidationBypass = false;
static bool g_metalFrameSkinTestCopyAdded = false;
static bool g_loggedMetalFrameSkinTestCopyError = false;
static bool g_pumpkinPartAdded = false;
static bool g_pumpkinUnlockApplied = false;
static bool g_loggedPumpkinPartError = false;
static uint32_t g_cameraDebugFrameCounter = 0;

static uintptr_t get_lib_base(const char* lib_name) {
    FILE* fp = fopen("/proc/self/maps", "r");
    if (!fp) return 0;
    char line[512];
    uintptr_t base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, lib_name)) {
            base = strtoull(line, nullptr, 16);
            break;
        }
    }
    fclose(fp);
    return base;
}

static bool get_mapped_library_path(const char* lib_name, char* output, size_t outputSize) {
    if (!output || outputSize == 0) return false;
    output[0] = '\0';
    FILE* fp = fopen("/proc/self/maps", "r");
    if (!fp) return false;

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        char* name = strchr(line, '/');
        if (!name) continue;
        name[strcspn(name, "\r\n")] = '\0';
        if (strstr(name, lib_name)) {
            size_t length = strlen(name);
            if (length >= outputSize) {
                fclose(fp);
                return false;
            }
            memcpy(output, name, length + 1);
            fclose(fp);
            return true;
        }
    }
    fclose(fp);
    return false;
}

template <typename T>
static bool load_api_symbol(T* destination, const char* name) {
    *destination = reinterpret_cast<T>(dlsym(g_bindings.api.handle, name));
    if (*destination) return true;
    LOGE("Missing IL2CPP export: %s", name);
    return false;
}

static bool load_runtime_api() {
    g_bindings.api.handle = dlopen("libil2cpp.so", RTLD_NOW);
    if (!g_bindings.api.handle) {
        char libraryPath[512];
        if (get_mapped_library_path("libil2cpp.so", libraryPath,
                                    sizeof(libraryPath))) {
            LOGI("Found mapped IL2CPP library: %s", libraryPath);
            g_bindings.api.handle = dlopen(libraryPath, RTLD_NOW);
        }
    }
    if (!g_bindings.api.handle) {
        g_bindings.api.handle = dlopen(nullptr, RTLD_NOW);
    }
    if (!g_bindings.api.handle) {
        g_bindings.api.handle = RTLD_DEFAULT;
        LOGI("Trying IL2CPP exports from the process default namespace");
    }

    bool loaded = true;
    loaded &= load_api_symbol(&g_bindings.api.domainGet, "il2cpp_domain_get");
    loaded &= load_api_symbol(&g_bindings.api.domainGetAssemblies, "il2cpp_domain_get_assemblies");
    loaded &= load_api_symbol(&g_bindings.api.assemblyGetImage, "il2cpp_assembly_get_image");
    loaded &= load_api_symbol(&g_bindings.api.imageGetName, "il2cpp_image_get_name");
    loaded &= load_api_symbol(&g_bindings.api.classFromName, "il2cpp_class_from_name");
    loaded &= load_api_symbol(&g_bindings.api.classGetNestedTypes, "il2cpp_class_get_nested_types");
    loaded &= load_api_symbol(&g_bindings.api.classGetName, "il2cpp_class_get_name");
    loaded &= load_api_symbol(&g_bindings.api.classGetMethodFromName, "il2cpp_class_get_method_from_name");
    loaded &= load_api_symbol(&g_bindings.api.classGetFieldFromName, "il2cpp_class_get_field_from_name");
    loaded &= load_api_symbol(&g_bindings.api.fieldGetOffset, "il2cpp_field_get_offset");
    loaded &= load_api_symbol(&g_bindings.api.objectGetClass, "il2cpp_object_get_class");
    loaded &= load_api_symbol(&g_bindings.api.threadAttach, "il2cpp_thread_attach");
    loaded &= load_api_symbol(&g_bindings.api.stringNew, "il2cpp_string_new");
    g_bindings.api.classGetType =
        reinterpret_cast<decltype(g_bindings.api.classGetType)>(
            dlsym(g_bindings.api.handle, "il2cpp_class_get_type"));
    g_bindings.api.typeGetObject =
        reinterpret_cast<decltype(g_bindings.api.typeGetObject)>(
            dlsym(g_bindings.api.handle, "il2cpp_type_get_object"));
    if (loaded) LOGI("Loaded required IL2CPP exports");
    return loaded;
}

static const Il2CppImage* find_game_image() {
    size_t assemblyCount = 0;
    const Il2CppAssembly** assemblies =
        g_bindings.api.domainGetAssemblies(g_bindings.api.domainGet(), &assemblyCount);
    if (!assemblies) return nullptr;

    for (size_t i = 0; i < assemblyCount; ++i) {
        const Il2CppImage* image = g_bindings.api.assemblyGetImage(assemblies[i]);
        if (image && g_bindings.api.classFromName(image, "", "ConstructionUI")) return image;
    }
    return nullptr;
}

static void log_available_images() {
    size_t assemblyCount = 0;
    const Il2CppAssembly** assemblies =
        g_bindings.api.domainGetAssemblies(g_bindings.api.domainGet(), &assemblyCount);
    if (!assemblies) {
        LOGE("IL2CPP returned no assembly list");
        return;
    }

    LOGI("IL2CPP currently exposes %zu assemblies", assemblyCount);
    for (size_t i = 0; i < assemblyCount; ++i) {
        const Il2CppImage* image = g_bindings.api.assemblyGetImage(assemblies[i]);
        const char* imageName = image ? g_bindings.api.imageGetName(image) : nullptr;
        LOGI("IL2CPP image[%zu]: %s", i, imageName ? imageName : "<unnamed>");
    }
}

static bool cache_images() {
    size_t assemblyCount = 0;
    const Il2CppAssembly** assemblies =
        g_bindings.api.domainGetAssemblies(g_bindings.api.domainGet(), &assemblyCount);
    if (!assemblies || assemblyCount == 0) return false;

    g_bindings.images = new const Il2CppImage*[assemblyCount];
    g_bindings.imageCount = 0;
    for (size_t i = 0; i < assemblyCount; ++i) {
        const Il2CppImage* image = g_bindings.api.assemblyGetImage(assemblies[i]);
        if (image) g_bindings.images[g_bindings.imageCount++] = image;
    }
    return g_bindings.imageCount != 0;
}

static Il2CppClass* find_game_class(const char* name) {
    Il2CppClass* klass = g_bindings.api.classFromName(g_bindings.gameImage, "", name);
    if (klass) return klass;
    klass = g_bindings.api.classFromName(g_bindings.gameImage, "Innovation", name);
    if (klass) return klass;
    for (size_t i = 0; i < g_bindings.imageCount; ++i) {
        klass = g_bindings.api.classFromName(g_bindings.images[i], "", name);
        if (klass) return klass;
        klass = g_bindings.api.classFromName(g_bindings.images[i], "Innovation", name);
        if (klass) return klass;
    }
    return nullptr;
}

static Il2CppClass* find_nested_class(Il2CppClass* parent, const char* name) {
    if (!parent || !name) return nullptr;
    void* iterator = nullptr;
    Il2CppClass* nested = nullptr;
    while ((nested = g_bindings.api.classGetNestedTypes(parent, &iterator))) {
        const char* nestedName = g_bindings.api.classGetName(nested);
        if (nestedName && strcmp(nestedName, name) == 0) return nested;
    }
    return nullptr;
}

static Il2CppClass* find_unity_class(const char* name) {
    for (size_t i = 0; i < g_bindings.imageCount; ++i) {
        Il2CppClass* klass = g_bindings.api.classFromName(g_bindings.images[i], "UnityEngine", name);
        if (klass) return klass;
    }
    return nullptr;
}

static MethodRef find_method(Il2CppClass* klass, const char* name, int argumentCount) {
    MethodRef result;
    if (!klass) return result;
    result.info = g_bindings.api.classGetMethodFromName(klass, name, argumentCount);
    if (result.info) result.address = result.info->methodPointer;
    return result;
}

static bool get_field_offset(Il2CppClass* klass, const char* name, size_t* offset) {
    if (!klass) return false;
    Il2CppField* field = g_bindings.api.classGetFieldFromName(klass, name);
    if (!field) return false;
    *offset = g_bindings.api.fieldGetOffset(field);
    return true;
}

static bool require_method(MethodRef* method, Il2CppClass* klass, const char* className,
                           const char* methodName, int argumentCount) {
    *method = find_method(klass, methodName, argumentCount);
    if (method->address) return true;
    LOGE("Could not resolve %s::%s", className, methodName);
    return false;
}

static bool resolve_bindings() {
    g_bindings.constructionUIClass = find_game_class("ConstructionUI");
    g_bindings.levelManagerClass = find_game_class("LevelManager");
    g_bindings.contraptionClass = find_game_class("Contraption");
    g_bindings.basePartClass = find_game_class("BasePart");
    g_bindings.ingameCameraClass = find_game_class("IngameCamera");
    g_bindings.gameProgressClass = find_game_class("GameProgress");
    g_bindings.gameModeClass = find_game_class("GameMode");
    g_bindings.cakeRaceModeClass = find_game_class("CakeRaceMode");
    g_bindings.customizationManagerClass = find_game_class("CustomizationManager");
    g_bindings.gameDataClass = find_game_class("GameData");
    g_bindings.sandboxLevelsClass = find_game_class("SandboxLevels");
    g_bindings.partDescClass =
        find_nested_class(g_bindings.constructionUIClass, "PartDesc");
    g_bindings.inSettingsClass = find_game_class("INSettings");
    g_bindings.powerupButtonClass = find_game_class("PowerupButton");
    g_bindings.guiManagerClass = find_game_class("GuiManager");
    g_bindings.guiPointerClass =
        find_nested_class(g_bindings.guiManagerClass, "Pointer");
    Il2CppClass* wpfClass = find_game_class("WPFMonoBehaviour");

    Il2CppClass* cameraClass = find_unity_class("Camera");
    Il2CppClass* inputClass = find_unity_class("Input");
    Il2CppClass* timeClass = find_unity_class("Time");
    Il2CppClass* screenClass = find_unity_class("Screen");
    Il2CppClass* gameObjectClass = find_unity_class("GameObject");
    Il2CppClass* componentClass = find_unity_class("Component");
    Il2CppClass* transformClass = find_unity_class("Transform");
    Il2CppClass* unityObjectClass = find_unity_class("Object");
    g_bindings.inGameFlightMenuClass = find_game_class("InGameFlightMenu");
    g_bindings.buttonClass = find_game_class("Button");
    g_bindings.widgetClass = find_game_class("Widget");
    g_bindings.partCounterClass = find_game_class("PartCounter");

    bool ok = true;
    ok &= require_method(&g_bindings.constructionUpdate, g_bindings.constructionUIClass,
                         "ConstructionUI", "Update", 0);
    g_bindings.constructionAwake =
        find_method(g_bindings.constructionUIClass, "Awake", 0);
    ok &= require_method(&g_bindings.canPlacePart, g_bindings.levelManagerClass,
                         "LevelManager", "CanPlacePartAtGridCell", 2);
    ok &= require_method(&g_bindings.levelManagerGetPartTypeCount,
                         g_bindings.levelManagerClass, "LevelManager",
                         "GetPartTypeCount", 1);
    ok &= require_method(&g_bindings.canMoveOnGrid, g_bindings.contraptionClass,
                         "Contraption", "CanMoveOnGrid", 2);
    ok &= require_method(&g_bindings.moveOnGrid, g_bindings.contraptionClass,
                         "Contraption", "MoveOnGrid", 2);
    ok &= require_method(&g_bindings.setPartPos, g_bindings.contraptionClass,
                         "Contraption", "SetPartPos", 3);
    g_bindings.contraptionValidate =
        find_method(g_bindings.contraptionClass, "ValidateContraption", 0);
    g_bindings.partDescGetCurrentCount =
        find_method(g_bindings.partDescClass, "get_CurrentCount", 0);
    if (!get_field_offset(g_bindings.partDescClass, "useCount",
                          &g_bindings.partDescUseCountOffset) ||
        !get_field_offset(g_bindings.partDescClass, "maxCount",
                          &g_bindings.partDescMaxCountOffset)) {
        LOGE("ConstructionUI.PartDesc stock bindings unavailable");
    }
    get_field_offset(g_bindings.levelManagerClass, "m_sandbox",
                     &g_bindings.levelManagerSandboxOffset);
    g_bindings.inSettingsGetBool =
        find_method(g_bindings.inSettingsClass, "GetBool", 1);
    g_bindings.partCounterGetAtlasMaterial =
        find_method(g_bindings.partCounterClass, "GetAtlasMaterial", 2);
    g_bindings.inGameFlightMenuOnEnable =
        find_method(g_bindings.inGameFlightMenuClass, "OnEnable", 0);
    g_bindings.buttonOnActivate =
        find_method(g_bindings.buttonClass, "OnActivate", 0);
    g_bindings.widgetSendInput =
        find_method(g_bindings.widgetClass, "SendInput", 1);
    g_bindings.gameObjectSetActive =
        find_method(gameObjectClass, "SetActive", 1);
    g_bindings.gameObjectGetTransform =
        find_method(gameObjectClass, "get_transform", 0);
    g_bindings.gameObjectGetComponent =
        find_method(gameObjectClass, "GetComponent", 1);
    g_bindings.componentGetGameObject =
        find_method(componentClass, "get_gameObject", 0);
    g_bindings.componentGetTransform =
        find_method(componentClass, "get_transform", 0);
    g_bindings.transformSetParent =
        find_method(transformClass, "SetParent", 2);
    g_bindings.transformSetLocalPosition =
        find_method(transformClass, "set_localPosition", 1);
    g_bindings.unityObjectInstantiate =
        find_method(unityObjectClass, "Instantiate", 4);
    g_bindings.unityObjectSetName =
        find_method(unityObjectClass, "set_name", 1);
    g_bindings.screenGetWidth = find_method(screenClass, "get_width", 0);
    get_field_offset(g_bindings.inGameFlightMenuClass, "snapshotButton",
                     &g_bindings.flightMenuSnapshotButtonOffset);
    g_bindings.powerupButtonSetText =
        find_method(g_bindings.powerupButtonClass, "SetText", 1);
    ok &= require_method(&g_bindings.getIngameCamera, wpfClass,
                         "WPFMonoBehaviour", "get_ingameCamera", 0);
    ok &= require_method(&g_bindings.getLevelManager, wpfClass,
                         "WPFMonoBehaviour", "get_levelManager", 0);
    ok &= require_method(&g_bindings.levelManagerGetConstructionUI,
                         g_bindings.levelManagerClass, "LevelManager", "get_ConstructionUI", 0);
    ok &= require_method(&g_bindings.constructionUIIsDragging,
                         g_bindings.constructionUIClass, "ConstructionUI", "IsDragging", 0);
    ok &= require_method(&g_bindings.guiManagerGetPointer,
                         g_bindings.guiManagerClass, "GuiManager", "GetPointer", 0);
    ok &= require_method(&g_bindings.levelManagerSetGameState, g_bindings.levelManagerClass,
                         "LevelManager", "SetGameState", 1);
    g_bindings.gameModeOnPigOutOfBounds =
        find_method(g_bindings.gameModeClass, "OnPigOutOfBounds", 1);
    g_bindings.cakeRaceModeOnPigOutOfBounds =
        find_method(g_bindings.cakeRaceModeClass, "OnPigOutOfBounds", 1);
    ok &= require_method(&g_bindings.cameraUpdate, g_bindings.ingameCameraClass,
                         "IngameCamera", "Update", 0);
    ok &= require_method(&g_bindings.cameraUpdateFollow,
                         g_bindings.ingameCameraClass, "IngameCamera",
                         "UpdateCameraFollow", 2);
    ok &= require_method(&g_bindings.cameraUpdateGame,
                         g_bindings.ingameCameraClass, "IngameCamera",
                         "UpdateGameCamera", 2);
    ok &= require_method(&g_bindings.cameraUpdateBuilding,
                         g_bindings.ingameCameraClass, "IngameCamera",
                         "UpdateCameraBuilding", 2);
    ok &= require_method(&g_bindings.enforceCameraLimits, g_bindings.ingameCameraClass,
                         "IngameCamera", "EnforceCameraLimits", 2);
    ok &= require_method(&g_bindings.getPanDelta, g_bindings.ingameCameraClass,
                         "IngameCamera", "GetPanDelta", 0);
    ok &= require_method(&g_bindings.cameraGetZoomDelta, g_bindings.ingameCameraClass,
                         "IngameCamera", "GetZoomDelta", 0);
    ok &= require_method(&g_bindings.cameraDoPanning, g_bindings.ingameCameraClass,
                         "IngameCamera", "DoPanning", 0);
    ok &= require_method(&g_bindings.inputGetTouchCount, inputClass,
                         "Input", "get_touchCount", 0);
    ok &= require_method(&g_bindings.inputGetTouchInjected, inputClass,
                         "Input", "GetTouch_Injected", 2);
    ok &= require_method(&g_bindings.timeGetDeltaTime, timeClass, "Time", "get_deltaTime", 0);
    ok &= require_method(&g_bindings.screenGetHeight, screenClass, "Screen", "get_height", 0);

    ok &= get_field_offset(g_bindings.constructionUIClass, "m_selectedElement",
                           &g_bindings.uiSelectedElementOffset);
    get_field_offset(g_bindings.constructionUIClass, "m_allowDragPlacement",
                     &g_bindings.uiAllowDragPlacementOffset);
    get_field_offset(g_bindings.constructionUIClass, "m_pointerTime",
                     &g_bindings.uiPointerTimeOffset);
    get_field_offset(g_bindings.constructionUIClass, "m_partDescs",
                     &g_bindings.uiPartDescsOffset);
    get_field_offset(g_bindings.constructionUIClass, "clearButton",
                     &g_bindings.uiClearButtonOffset);
    get_field_offset(g_bindings.constructionUIClass, "playButton",
                     &g_bindings.uiPlayButtonOffset);
    ok &= get_field_offset(g_bindings.guiPointerClass, "onWidget",
                           &g_bindings.guiPointerOnWidgetOffset);
    if (!get_field_offset(g_bindings.guiPointerClass, "secondaryDown",
                          &g_bindings.guiPointerSecondaryDownOffset)) {
        LOGE("GuiManager.Pointer.secondaryDown unavailable; touch part deletion fallback disabled");
    }
    ok &= get_field_offset(g_bindings.contraptionClass, "m_parts", &g_bindings.contraptionPartsOffset);
    if (!get_field_offset(g_bindings.contraptionClass, "m_runtimePartMap",
                          &g_bindings.contraptionPartMapOffset)) {
        ok &= get_field_offset(g_bindings.contraptionClass, "m_partMap",
                               &g_bindings.contraptionPartMapOffset);
    }
    ok &= get_field_offset(g_bindings.basePartClass, "m_coordX", &g_bindings.partCoordXOffset);
    ok &= get_field_offset(g_bindings.basePartClass, "m_coordY", &g_bindings.partCoordYOffset);
    get_field_offset(g_bindings.basePartClass, "m_constructionIconSprite",
                     &g_bindings.basePartConstructionIconOffset);
    get_field_offset(g_bindings.basePartClass, "customPartIndex",
                     &g_bindings.basePartCustomPartIndexOffset);
    if (g_bindings.basePartClass && g_bindings.api.classGetType &&
        g_bindings.api.typeGetObject) {
        void* basePartType = g_bindings.api.classGetType(g_bindings.basePartClass);
        g_bindings.basePartTypeObject =
            basePartType ? g_bindings.api.typeGetObject(basePartType) : nullptr;
    }
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_camera", &g_bindings.cameraObjectOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_state", &g_bindings.cameraStateOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "panPosition",
                           &g_bindings.cameraPanPositionOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_panningVelocity",
                           &g_bindings.cameraPanningVelocityOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "isPanning",
                           &g_bindings.cameraIsPanningOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_panStartPosition",
                           &g_bindings.cameraPanStartPositionOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_panTouchFingerId",
                           &g_bindings.cameraPanTouchFingerIdOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_isStartingPan",
                           &g_bindings.cameraIsStartingPanOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_panningSpeed",
                           &g_bindings.cameraPanningSpeedOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_freeCameraMode",
                           &g_bindings.cameraFreeModeOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_autoZoomEnabled",
                           &g_bindings.cameraAutoZoomEnabledOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_autoZoomAmount",
                           &g_bindings.cameraAutoZoomAmountOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass,
                           "m_returningToDefaultPosition",
                           &g_bindings.cameraReturningToDefaultPositionOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_returnToCenterTimer",
                           &g_bindings.cameraReturnToCenterTimerOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_cameraMaxZoom", &g_bindings.cameraMaxZoomOffset);
    ok &= get_field_offset(g_bindings.ingameCameraClass, "m_cameraMinZoom", &g_bindings.cameraMinZoomOffset);
    ok &= get_field_offset(g_bindings.levelManagerClass, "m_gameState",
                           &g_bindings.levelManagerGameStateOffset);
    ok &= get_field_offset(g_bindings.levelManagerClass, "m_SuperGlueAllowed",
                           &g_bindings.levelManagerSuperGlueAllowedOffset);
    ok &= get_field_offset(g_bindings.levelManagerClass, "m_SuperMagnetAllowed",
                           &g_bindings.levelManagerSuperMagnetAllowedOffset);
    ok &= get_field_offset(g_bindings.levelManagerClass, "m_TurboChargeAllowed",
                           &g_bindings.levelManagerTurboChargeAllowedOffset);
    if (!ok) {
        LOGE("Could not resolve required game fields or methods");
        return false;
    }

    g_bindings.cameraGetOrthographicSize = find_method(cameraClass, "get_orthographicSize", 0);
    g_bindings.gameProgressSetBool =
        find_method(g_bindings.gameProgressClass, "SetBool", 3);
    g_bindings.gameProgressUpdate =
        find_method(g_bindings.gameProgressClass, "Update", 0);
    g_bindings.gameProgressBluePrintCount =
        find_method(g_bindings.gameProgressClass, "BluePrintCount", 0);
    g_bindings.gameProgressNightVisionCount =
        find_method(g_bindings.gameProgressClass, "NightVisionCount", 0);
    g_bindings.gameProgressSuperGlueCount =
        find_method(g_bindings.gameProgressClass, "SuperGlueCount", 0);
    g_bindings.gameProgressSuperMagnetCount =
        find_method(g_bindings.gameProgressClass, "SuperMagnetCount", 0);
    g_bindings.gameProgressTurboChargeCount =
        find_method(g_bindings.gameProgressClass, "TurboChargeCount", 0);
    g_bindings.gameProgressSetSandboxUnlocked =
        find_method(g_bindings.gameProgressClass, "SetSandboxUnlocked", 2);
    g_bindings.gameProgressUnlockButton =
        find_method(g_bindings.gameProgressClass, "UnlockButton", 1);
    g_bindings.gameProgressGetSandboxUnlocked =
        find_method(g_bindings.gameProgressClass, "GetSandboxUnlocked", 1);
    g_bindings.customizationGetAllTierParts =
        find_method(g_bindings.customizationManagerClass, "GetAllTierParts", 2);
    g_bindings.customizationIsPartUnlocked =
        find_method(g_bindings.customizationManagerClass, "IsPartUnlocked", 1);
    g_bindings.customizationIsPartNew =
        find_method(g_bindings.customizationManagerClass, "IsPartNew", 1);
    g_bindings.customizationUnlockPart =
        find_method(g_bindings.customizationManagerClass, "UnlockPart", 2);
    g_bindings.levelManagerGetSuperBluePrintsAllowed =
        find_method(g_bindings.levelManagerClass, "get_SuperBluePrintsAllowed", 0);
    g_bindings.wpfGetGameData = find_method(wpfClass, "get_gameData", 0);
    g_bindings.gameDataGetPart =
        find_method(g_bindings.gameDataClass, "GetPart", 1);
    g_bindings.gameDataGetCustomPart =
        find_method(g_bindings.gameDataClass, "GetCustomPart", 1);
    Il2CppClass* customPartInfoClass = find_game_class("CustomPartInfo");
    g_bindings.customPartInfoGetPartList =
        find_method(customPartInfoClass, "get_PartList", 0);
    g_bindings.sandboxLevelsGetLevels =
        find_method(g_bindings.sandboxLevelsClass, "get_Levels", 0);
    get_field_offset(g_bindings.gameDataClass, "m_sandboxLevels",
                     &g_bindings.gameDataSandboxLevelsOffset);
    get_field_offset(g_bindings.gameDataClass, "m_parts",
                     &g_bindings.gameDataPartsOffset);

    LOGI("Resolved game bindings");
    return true;
}

static bool hook_method(const MethodRef& method, void* replacement, void** original, const char* name) {
    int status = DobbyHook(method.address, replacement, original);
    if (status != 0) {
        LOGE("DobbyHook failed for %s (status %d)", name, status);
        return false;
    }
    LOGI("Hooked %s at %p", name, method.address);
    return true;
}

static void* read_object_field(void* instance, size_t offset) {
    if (!instance) return nullptr;
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(instance) + offset);
}

template <typename T>
static T* field_address(void* instance, size_t offset) {
    if (!instance) return nullptr;
    return reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(instance) + offset);
}

static bool is_building_camera(void* instance) {
    int32_t* state = field_address<int32_t>(instance, g_bindings.cameraStateOffset);
    return state && *state == kBuildingCameraState;
}

static int32_t get_level_manager_state() {
    auto getLevelManager =
        reinterpret_cast<GetLevelManagerFn>(g_bindings.getLevelManager.address);
    void* levelManager = getLevelManager(g_bindings.getLevelManager.info);
    int32_t* state = field_address<int32_t>(levelManager, g_bindings.levelManagerGameStateOffset);
    return state ? *state : -1;
}

static bool is_build_camera_mode(void* instance) {
    int32_t levelState = get_level_manager_state();
    if (levelState >= 0) {
        return levelState == kBuildingLevelState ||
               levelState == kPreviewWhileBuildingLevelState;
    }
    return is_building_camera(instance);
}

static int32_t get_touch_count() {
    auto getTouchCount =
        reinterpret_cast<InputGetTouchCountFn>(g_bindings.inputGetTouchCount.address);
    return getTouchCount(g_bindings.inputGetTouchCount.info);
}

static void log_camera_debug(const char* source, void* instance,
                             Vector3* currentPosition, float* orthographicSize) {
    if (!instance || (++g_cameraDebugFrameCounter % 60 != 0)) return;
    int32_t levelState = get_level_manager_state();
    int32_t* cameraState =
        field_address<int32_t>(instance, g_bindings.cameraStateOffset);
    float* maxZoom =
        field_address<float>(instance, g_bindings.cameraMaxZoomOffset);
    float* minZoom =
        field_address<float>(instance, g_bindings.cameraMinZoomOffset);
    LOGI("CAMERA_DEBUG source=%s level=%d cameraState=%d pos=(%.2f,%.2f,%.2f) size=%.2f min=%.2f max=%.2f touches=%d",
         source, levelState, cameraState ? *cameraState : -1,
         currentPosition ? currentPosition->x : 0.0f,
         currentPosition ? currentPosition->y : 0.0f,
         currentPosition ? currentPosition->z : 0.0f,
         orthographicSize ? *orthographicSize : -1.0f,
         minZoom ? *minZoom : -1.0f,
         maxZoom ? *maxZoom : -1.0f,
         get_touch_count());
}

static bool get_touch(int32_t index, TouchData* touch) {
    if (!touch || index < 0 || index >= get_touch_count()) return false;
    auto getTouch = reinterpret_cast<InputGetTouchInjectedFn>(
        g_bindings.inputGetTouchInjected.address);
    getTouch(index, touch, g_bindings.inputGetTouchInjected.info);
    return true;
}

static float get_raw_pinch_zoom_delta() {
    TouchData first{};
    TouchData second{};
    if (get_touch_count() != 2 || !get_touch(0, &first) || !get_touch(1, &second)) return 0.0f;

    float previousFirstX = first.position.x - first.deltaPosition.x;
    float previousFirstY = first.position.y - first.deltaPosition.y;
    float previousSecondX = second.position.x - second.deltaPosition.x;
    float previousSecondY = second.position.y - second.deltaPosition.y;
    float currentDistance = std::hypot(first.position.x - second.position.x,
                                       first.position.y - second.position.y);
    float previousDistance = std::hypot(previousFirstX - previousSecondX,
                                        previousFirstY - previousSecondY);
    auto getDeltaTime =
        reinterpret_cast<TimeGetDeltaTimeFn>(g_bindings.timeGetDeltaTime.address);
    return -(currentDistance - previousDistance) *
           getDeltaTime(g_bindings.timeGetDeltaTime.info);
}

static bool is_pointer_over_widget() {
    auto getPointer =
        reinterpret_cast<GuiManagerGetPointerFn>(g_bindings.guiManagerGetPointer.address);
    void* pointer = getPointer(g_bindings.guiManagerGetPointer.info);
    bool* onWidget = field_address<bool>(pointer, g_bindings.guiPointerOnWidgetOffset);
    return !onWidget || *onWidget;
}

static bool is_construction_ui_dragging(void* constructionUI) {
    if (!constructionUI) return true;
    auto isDragging =
        reinterpret_cast<ConstructionUIIsDraggingFn>(g_bindings.constructionUIIsDragging.address);
    return isDragging(constructionUI, g_bindings.constructionUIIsDragging.info);
}

static void update_touch_pan_state(void* instance, bool allowCameraInput) {
    bool* isPanning = field_address<bool>(instance, g_bindings.cameraIsPanningOffset);
    bool* isStartingPan = field_address<bool>(instance, g_bindings.cameraIsStartingPanOffset);
    int32_t* panFingerId = field_address<int32_t>(instance, g_bindings.cameraPanTouchFingerIdOffset);
    float* panningSpeed = field_address<float>(instance, g_bindings.cameraPanningSpeedOffset);
    Vector3* panStartPosition =
        field_address<Vector3>(instance, g_bindings.cameraPanStartPositionOffset);
    if (!isPanning || !isStartingPan || !panFingerId || !panningSpeed || !panStartPosition) return;

    if (!allowCameraInput || !is_build_camera_mode(instance)) {
        *isPanning = false;
        *isStartingPan = false;
        *panningSpeed = 0.0f;
        return;
    }

    int32_t touchCount = get_touch_count();
    if (touchCount > 0 && !g_loggedCameraTouch) {
        int32_t* cameraState = field_address<int32_t>(instance, g_bindings.cameraStateOffset);
        LOGI("Touch input detected in camera mode (level state %d, camera state %d, touches %d)",
             get_level_manager_state(), cameraState ? *cameraState : -1, touchCount);
        g_loggedCameraTouch = true;
    }
    if (touchCount != 1) {
        *isPanning = false;
        *isStartingPan = false;
        *panningSpeed = 0.0f;
        return;
    }

    TouchData touch{};
    if (!get_touch(0, &touch) || touch.phase == 3 || touch.phase == 4) {
        *isPanning = false;
        *isStartingPan = false;
        *panningSpeed = 0.0f;
        return;
    }

    if (touch.phase == 0 || (!*isPanning && !*isStartingPan)) {
        panStartPosition->x = touch.position.x;
        panStartPosition->y = touch.position.y;
        panStartPosition->z = 0.0f;
        *panFingerId = touch.fingerId;
        *isPanning = false;
        *isStartingPan = true;
        return;
    }

    if (*isStartingPan && touch.fingerId == *panFingerId) {
        float dx = touch.position.x - panStartPosition->x;
        float dy = touch.position.y - panStartPosition->y;
        if (std::hypot(dx, dy) > kPanStartThresholdPixels) {
            *isPanning = true;
            *isStartingPan = false;
        }
    }
}

static bool resolve_list_methods(void* list) {
    if (!list) return false;
    Il2CppClass* klass = g_bindings.api.objectGetClass(list);
    if (!klass) return false;
    if (klass != g_listMethods.klass) {
        g_listMethods.klass = klass;
        g_listMethods.getCount = find_method(klass, "get_Count", 0);
        g_listMethods.getItem = find_method(klass, "get_Item", 1);
    }
    return g_listMethods.getCount.address && g_listMethods.getItem.address;
}

static bool get_list_count(void* list, int32_t* count) {
    if (!resolve_list_methods(list)) return false;
    auto getCount = reinterpret_cast<ListGetCountFn>(g_listMethods.getCount.address);
    *count = getCount(list, g_listMethods.getCount.info);
    return true;
}

static void* get_list_item(void* list, int32_t index) {
    if (!resolve_list_methods(list)) return nullptr;
    auto getItem = reinterpret_cast<ListGetItemFn>(g_listMethods.getItem.address);
    return getItem(list, index, g_listMethods.getItem.info);
}

static bool clear_collection(void* collection) {
    if (!collection) return true;
    Il2CppClass* klass = g_bindings.api.objectGetClass(collection);
    if (!klass) return false;
    if (klass != g_clearMethod.klass) {
        g_clearMethod.klass = klass;
        g_clearMethod.clear = find_method(klass, "Clear", 0);
    }
    if (!g_clearMethod.clear.address) return false;
    auto clear = reinterpret_cast<CollectionClearFn>(g_clearMethod.clear.address);
    clear(collection, g_clearMethod.clear.info);
    return true;
}

static void update_camera_zoom_limits(void* instance) {
    if (!instance) return;
    float* maxZoom = field_address<float>(instance, g_bindings.cameraMaxZoomOffset);
    float* minZoom = field_address<float>(instance, g_bindings.cameraMinZoomOffset);
    if (!maxZoom || !minZoom) return;

    ZoomLimits& limits = g_zoomLimits[instance];
    int32_t levelState = get_level_manager_state();
    bool running = levelState == kRunningLevelState ||
                   levelState == kPreviewWhileRunningLevelState;
    if (is_build_camera_mode(instance) || running) {
        if (!limits.overridden) {
            limits.originalMax = *maxZoom;
            limits.originalMin = *minZoom;
            limits.overridden = true;
        }
        *maxZoom = running ? kModdedRunZoomMax : kBuildZoomMax;
        if (running) *minZoom = kRunZoomMin;
        else *minZoom = limits.originalMin;
    } else if (limits.overridden) {
        *maxZoom = limits.originalMax;
        *minZoom = limits.originalMin;
        limits.overridden = false;
    }
}

static void apply_progress_unlocks() {
    if (g_unlocksApplied) return;

    if (!g_bindings.gameProgressSetBool.address ||
        !g_bindings.gameProgressSetSandboxUnlocked.address) {
        LOGE("Progress unlock bindings unavailable");
        return;
    }

    void* levels = nullptr;
    int32_t levelCount = 0;
    size_t identifierOffset = 0;
    if (g_bindings.wpfGetGameData.address &&
        g_bindings.sandboxLevelsGetLevels.address &&
        g_bindings.gameDataSandboxLevelsOffset) {
        using WpfGetGameDataFn = void* (*)(const Il2CppMethodInfo*);
        using SandboxGetLevelsFn = void* (*)(void*, const Il2CppMethodInfo*);
        auto getGameData = reinterpret_cast<WpfGetGameDataFn>(
            g_bindings.wpfGetGameData.address);
        auto getLevels = reinterpret_cast<SandboxGetLevelsFn>(
            g_bindings.sandboxLevelsGetLevels.address);
        void* gameData = getGameData(g_bindings.wpfGetGameData.info);
        void* sandboxLevels = read_object_field(
            gameData, g_bindings.gameDataSandboxLevelsOffset);
        levels = sandboxLevels
                     ? getLevels(sandboxLevels,
                                 g_bindings.sandboxLevelsGetLevels.info)
                     : nullptr;
        if (levels) get_list_count(levels, &levelCount);
        void* firstLevel = levelCount > 0 ? get_list_item(levels, 0) : nullptr;
        Il2CppClass* levelDataClass = firstLevel
                                          ? g_bindings.api.objectGetClass(firstLevel)
                                          : nullptr;
        if (levelDataClass) {
            get_field_offset(levelDataClass, "m_identifier", &identifierOffset);
        }
    }
    if (!levels || levelCount <= 0 || !identifierOffset) {
        if (!g_loggedUnlockWait) {
            LOGI("Waiting for sandbox data before applying unlocks");
            g_loggedUnlockWait = true;
        }
        return;
    }
    void* unlockAllKey = g_bindings.api.stringNew("UnlockAllLevels");
    void* permanentBlueprintKey = g_bindings.api.stringNew("PermanentBlueprint");
    void* secretPumpkinKey = g_bindings.api.stringNew("SecretPumpkin");
    void* sandboxField = g_bindings.api.stringNew("S-F");
    void* sandboxMoon = g_bindings.api.stringNew("S-M");
    void* sandboxButton = g_bindings.api.stringNew("EpisodeButtonSandbox");
    if (!unlockAllKey || !permanentBlueprintKey || !secretPumpkinKey ||
        !sandboxField || !sandboxMoon || !sandboxButton) {
        LOGE("Could not allocate IL2CPP strings for progress unlocks");
        return;
    }
    g_unlocksApplied = true;

    using GameProgressSetBoolFn = void (*)(void*, bool, int32_t,
                                           const Il2CppMethodInfo*);
    using GameProgressSetSandboxUnlockedFn = void (*)(void*, bool,
                                                       const Il2CppMethodInfo*);
    using GameProgressUnlockButtonFn = void (*)(void*,
                                                const Il2CppMethodInfo*);
    using GameProgressGetSandboxUnlockedFn = bool (*)(void*,
                                                       const Il2CppMethodInfo*);
    auto setBool = reinterpret_cast<GameProgressSetBoolFn>(
        g_bindings.gameProgressSetBool.address);
    auto setSandboxUnlocked = reinterpret_cast<GameProgressSetSandboxUnlockedFn>(
        g_bindings.gameProgressSetSandboxUnlocked.address);
    setBool(permanentBlueprintKey, true, 1, g_bindings.gameProgressSetBool.info);
    setBool(unlockAllKey, true, 1, g_bindings.gameProgressSetBool.info);
    setBool(secretPumpkinKey, true, 1, g_bindings.gameProgressSetBool.info);
    g_pumpkinUnlockApplied = true;
    setSandboxUnlocked(sandboxField, true,
                       g_bindings.gameProgressSetSandboxUnlocked.info);
    setSandboxUnlocked(sandboxMoon, true,
                       g_bindings.gameProgressSetSandboxUnlocked.info);
    if (g_bindings.gameProgressUnlockButton.address) {
        auto unlockButton = reinterpret_cast<GameProgressUnlockButtonFn>(
            g_bindings.gameProgressUnlockButton.address);
        unlockButton(sandboxButton, g_bindings.gameProgressUnlockButton.info);
    } else {
        LOGE("GameProgress.UnlockButton binding unavailable");
    }

    int32_t sandboxCount = 0;
    int32_t verifiedSandboxCount = 0;
    auto verifySandbox = [&](void* identifier) {
        if (!identifier || !g_bindings.gameProgressGetSandboxUnlocked.address) return;
        auto getSandboxUnlocked = reinterpret_cast<GameProgressGetSandboxUnlockedFn>(
            g_bindings.gameProgressGetSandboxUnlocked.address);
        if (getSandboxUnlocked(identifier,
                               g_bindings.gameProgressGetSandboxUnlocked.info)) {
            ++verifiedSandboxCount;
        }
    };
    verifySandbox(sandboxField);
    verifySandbox(sandboxMoon);

    for (int32_t i = 0; i < levelCount; ++i) {
        void* levelData = get_list_item(levels, i);
        void* identifier = read_object_field(levelData, identifierOffset);
        if (!identifier) continue;
        setSandboxUnlocked(identifier, true,
                           g_bindings.gameProgressSetSandboxUnlocked.info);
        ++sandboxCount;
        verifySandbox(identifier);
    }

    int32_t unlockedPartCount = 0;
    bool partsReady = g_bindings.customizationGetAllTierParts.address &&
                      g_bindings.customizationIsPartUnlocked.address &&
                      g_bindings.customizationUnlockPart.address;
    if (partsReady) {
        using GetAllTierPartsFn = void* (*)(int32_t, int32_t,
                                             const Il2CppMethodInfo*);
        using IsPartUnlockedFn = bool (*)(void*, const Il2CppMethodInfo*);
        using UnlockPartFn = void (*)(void*, void*,
                                      const Il2CppMethodInfo*);
        auto getAllTierParts = reinterpret_cast<GetAllTierPartsFn>(
            g_bindings.customizationGetAllTierParts.address);
        auto isPartUnlocked = reinterpret_cast<IsPartUnlockedFn>(
            g_bindings.customizationIsPartUnlocked.address);
        auto unlockPart = reinterpret_cast<UnlockPartFn>(
            g_bindings.customizationUnlockPart.address);
        void* unlockType = g_bindings.api.stringNew("Cheat");
        if (!unlockType) {
            LOGE("Could not allocate IL2CPP unlock type string");
            return;
        }

        for (int32_t tier = 1; tier <= 4; ++tier) {
            void* parts = getAllTierParts(
                tier, 0, g_bindings.customizationGetAllTierParts.info);
            int32_t count = 0;
            if (!parts || !get_list_count(parts, &count)) {
                LOGE("Could not enumerate custom parts for tier %d", tier);
                continue;
            }
            for (int32_t i = 0; i < count; ++i) {
                void* part = get_list_item(parts, i);
                if (part && !isPartUnlocked(
                                part, g_bindings.customizationIsPartUnlocked.info)) {
                    unlockPart(part, unlockType,
                               g_bindings.customizationUnlockPart.info);
                    ++unlockedPartCount;
                }
            }
        }
    } else {
        LOGE("Custom part unlock bindings unavailable");
    }

    LOGI("Applied unlocks: %d sandbox levels enumerated, %d verified, "
         "%d custom parts newly unlocked",
         sandboxCount, verifiedSandboxCount, unlockedPartCount);
}

static void reset_part_delete_hold() {
    g_partDeleteHoldUI = nullptr;
    g_partDeleteHoldFingerId = -1;
    g_partDeleteHoldTime = 0.0f;
    g_partDeleteHoldTriggered = false;
}

static void ensure_unlimited_builder_stock(void* constructionUI) {
    if (!constructionUI || !g_bindings.uiPartDescsOffset ||
        !g_bindings.partDescUseCountOffset ||
        !g_bindings.partDescMaxCountOffset) {
        return;
    }

    int32_t state = get_level_manager_state();
    if (state != kBuildingLevelState &&
        state != kPreviewWhileBuildingLevelState) {
        return;
    }

    void* partDescs = read_object_field(constructionUI,
                                        g_bindings.uiPartDescsOffset);
    int32_t count = 0;
    if (!partDescs || !get_list_count(partDescs, &count)) return;

    int32_t updated = 0;
    for (int32_t i = 0; i < count; ++i) {
        void* partDesc = get_list_item(partDescs, i);
        int32_t* useCount =
            field_address<int32_t>(partDesc, g_bindings.partDescUseCountOffset);
        int32_t* maxCount =
            field_address<int32_t>(partDesc, g_bindings.partDescMaxCountOffset);
        if (!useCount || !maxCount ||
            *maxCount == kUnlimitedInventoryCount) {
            continue;
        }
        *maxCount = kUnlimitedInventoryCount;
        ++updated;
    }

    if (updated > 0 && !g_loggedUnlimitedBuilderStock) {
        LOGI("Unlimited builder stock enabled for %d part descriptors", updated);
        g_loggedUnlimitedBuilderStock = true;
    }
}

static void ensure_pumpkin_part_in_game_data(void* gameData, void* parts) {
    if (g_pumpkinPartAdded) return;
    if (!gameData || !parts || !g_bindings.gameDataGetPart.address) {
        if (!g_loggedPumpkinPartError) {
            LOGE("Pumpkin unavailable: GameData bindings incomplete");
            g_loggedPumpkinPartError = true;
        }
        return;
    }

    using GameDataGetPartFn =
        void* (*)(void*, int32_t, const Il2CppMethodInfo*);
    auto getPart = reinterpret_cast<GameDataGetPartFn>(
        g_bindings.gameDataGetPart.address);
    if (getPart(gameData, 42, g_bindings.gameDataGetPart.info)) {
        g_pumpkinPartAdded = true;
        LOGI("Pumpkin prefab already present in GameData.m_parts");
        return;
    }

    if (!g_bindings.gameDataGetCustomPart.address ||
        !g_bindings.customPartInfoGetPartList.address ||
        !g_bindings.componentGetGameObject.address) {
        if (!g_loggedPumpkinPartError) {
            LOGE("Pumpkin unavailable: custom prefab bindings missing");
            g_loggedPumpkinPartError = true;
        }
        return;
    }

    if (!g_pumpkinUnlockApplied) {
        if (!g_bindings.gameProgressSetBool.address ||
            !g_bindings.api.stringNew) {
            if (!g_loggedPumpkinPartError) {
                LOGE("Pumpkin unavailable: progress unlock binding missing");
                g_loggedPumpkinPartError = true;
            }
            return;
        }
        void* secretPumpkinKey = g_bindings.api.stringNew("SecretPumpkin");
        if (!secretPumpkinKey) {
            if (!g_loggedPumpkinPartError) {
                LOGE("Pumpkin unavailable: could not allocate unlock key");
                g_loggedPumpkinPartError = true;
            }
            return;
        }
        using GameProgressSetBoolFn = void (*)(void*, bool, int32_t,
                                                const Il2CppMethodInfo*);
        auto setBool = reinterpret_cast<GameProgressSetBoolFn>(
            g_bindings.gameProgressSetBool.address);
        setBool(secretPumpkinKey, true, 1,
                g_bindings.gameProgressSetBool.info);
        g_pumpkinUnlockApplied = true;
    }

    using GameDataGetCustomPartFn =
        void* (*)(void*, int32_t, const Il2CppMethodInfo*);
    using CustomPartInfoGetPartListFn =
        void* (*)(void*, const Il2CppMethodInfo*);
    using ComponentGetGameObjectFn =
        void* (*)(void*, const Il2CppMethodInfo*);
    auto getCustomPart = reinterpret_cast<GameDataGetCustomPartFn>(
        g_bindings.gameDataGetCustomPart.address);
    auto getPartList = reinterpret_cast<CustomPartInfoGetPartListFn>(
        g_bindings.customPartInfoGetPartList.address);
    auto getGameObject = reinterpret_cast<ComponentGetGameObjectFn>(
        g_bindings.componentGetGameObject.address);
    void* customPartInfo = getCustomPart(
        gameData, 42, g_bindings.gameDataGetCustomPart.info);
    void* customParts = customPartInfo
                            ? getPartList(
                                  customPartInfo,
                                  g_bindings.customPartInfoGetPartList.info)
                            : nullptr;
    int32_t customPartCount = 0;
    if (!customParts || !get_list_count(customParts, &customPartCount) ||
        customPartCount <= 0) {
        if (!g_loggedPumpkinPartError) {
            LOGE("Pumpkin unavailable: no registered custom prefab");
            g_loggedPumpkinPartError = true;
        }
        return;
    }

    void* pumpkinComponent = get_list_item(customParts, 0);
    void* pumpkinGameObject = pumpkinComponent
                                  ? getGameObject(
                                        pumpkinComponent,
                                        g_bindings.componentGetGameObject.info)
                                  : nullptr;
    Il2CppClass* listClass = g_bindings.api.objectGetClass(parts);
    MethodRef addMethod = find_method(listClass, "Add", 1);
    if (!pumpkinGameObject || !addMethod.address) {
        if (!g_loggedPumpkinPartError) {
            LOGE("Pumpkin unavailable: prefab or GameData.m_parts.Add missing");
            g_loggedPumpkinPartError = true;
        }
        return;
    }

    using ListAddFn = void (*)(void*, void*, const Il2CppMethodInfo*);
    auto add = reinterpret_cast<ListAddFn>(addMethod.address);
    add(parts, pumpkinGameObject, addMethod.info);
    g_pumpkinPartAdded = true;
    LOGI("Added existing Pumpkin custom prefab to GameData.m_parts");
}

static void ensure_pumpkin_in_game_data() {
    if (g_pumpkinPartAdded) return;
    if (!g_bindings.wpfGetGameData.address ||
        !g_bindings.gameDataPartsOffset) {
        ensure_pumpkin_part_in_game_data(nullptr, nullptr);
        return;
    }

    using WpfGetGameDataFn = void* (*)(const Il2CppMethodInfo*);
    auto getGameData = reinterpret_cast<WpfGetGameDataFn>(
        g_bindings.wpfGetGameData.address);
    void* gameData = getGameData(g_bindings.wpfGetGameData.info);
    void* parts = read_object_field(gameData, g_bindings.gameDataPartsOffset);
    ensure_pumpkin_part_in_game_data(gameData, parts);
}

static void add_metal_frame_skin_test_copy() {
    if (g_metalFrameSkinTestCopyAdded) return;
    if (!g_bindings.wpfGetGameData.address ||
        !g_bindings.gameDataGetCustomPart.address ||
        !g_bindings.customPartInfoGetPartList.address ||
        !g_bindings.unityObjectInstantiate.address ||
        !g_bindings.unityObjectSetName.address ||
        !g_bindings.componentGetGameObject.address ||
        !g_bindings.gameObjectSetActive.address ||
        !g_bindings.customizationUnlockPart.address ||
        !g_bindings.basePartConstructionIconOffset ||
        !g_bindings.basePartCustomPartIndexOffset) {
        if (!g_loggedMetalFrameSkinTestCopyError) {
            LOGE("MetalFrame skin test copy unavailable: runtime bindings missing");
            g_loggedMetalFrameSkinTestCopyError = true;
        }
        return;
    }

    using WpfGetGameDataFn = void* (*)(const Il2CppMethodInfo*);
    using GameDataGetCustomPartFn =
        void* (*)(void*, int32_t, const Il2CppMethodInfo*);
    using CustomPartInfoGetPartListFn =
        void* (*)(void*, const Il2CppMethodInfo*);
    using UnityInstantiateFn = void* (*)(void*, Vector3, Quaternion, void*,
                                         const Il2CppMethodInfo*);
    using UnityObjectSetNameFn =
        void (*)(void*, void*, const Il2CppMethodInfo*);
    using ComponentGetGameObjectFn =
        void* (*)(void*, const Il2CppMethodInfo*);
    using GameObjectSetActiveFn =
        void (*)(void*, bool, const Il2CppMethodInfo*);
    using ListAddFn = void (*)(void*, void*, const Il2CppMethodInfo*);
    using UnlockPartFn =
        void (*)(void*, void*, const Il2CppMethodInfo*);
    auto getGameData = reinterpret_cast<WpfGetGameDataFn>(
        g_bindings.wpfGetGameData.address);
    auto getCustomPart = reinterpret_cast<GameDataGetCustomPartFn>(
        g_bindings.gameDataGetCustomPart.address);
    auto getPartList = reinterpret_cast<CustomPartInfoGetPartListFn>(
        g_bindings.customPartInfoGetPartList.address);
    auto instantiate = reinterpret_cast<UnityInstantiateFn>(
        g_bindings.unityObjectInstantiate.address);
    auto setName = reinterpret_cast<UnityObjectSetNameFn>(
        g_bindings.unityObjectSetName.address);
    auto getGameObject = reinterpret_cast<ComponentGetGameObjectFn>(
        g_bindings.componentGetGameObject.address);
    auto setActive = reinterpret_cast<GameObjectSetActiveFn>(
        g_bindings.gameObjectSetActive.address);
    auto unlockPart = reinterpret_cast<UnlockPartFn>(
        g_bindings.customizationUnlockPart.address);

    void* gameData = getGameData(g_bindings.wpfGetGameData.info);
    void* customPartInfo =
        gameData ? getCustomPart(gameData, 18,
                                 g_bindings.gameDataGetCustomPart.info)
                 : nullptr;
    void* customParts =
        customPartInfo
            ? getPartList(customPartInfo,
                          g_bindings.customPartInfoGetPartList.info)
            : nullptr;
    int32_t count = 0;
    if (!customParts || !get_list_count(customParts, &count) || count <= 0) {
        if (!g_loggedMetalFrameSkinTestCopyError) {
            LOGE("MetalFrame skin test copy unavailable: no registered skins");
            g_loggedMetalFrameSkinTestCopyError = true;
        }
        return;
    }

    void* source = nullptr;
    int32_t highestIndex = 0;
    for (int32_t i = 0; i < count; ++i) {
        void* part = get_list_item(customParts, i);
        if (!part) continue;
        int32_t* customPartIndex =
            field_address<int32_t>(part,
                                   g_bindings.basePartCustomPartIndexOffset);
        if (customPartIndex && *customPartIndex > highestIndex) {
            highestIndex = *customPartIndex;
        }
        if (!source &&
            read_object_field(part,
                              g_bindings.basePartConstructionIconOffset)) {
            source = part;
        }
    }
    if (!source || highestIndex == INT32_MAX) {
        if (!g_loggedMetalFrameSkinTestCopyError) {
            LOGE("MetalFrame skin test copy unavailable: no usable source skin");
            g_loggedMetalFrameSkinTestCopyError = true;
        }
        return;
    }

    int32_t newIndex = highestIndex + 1;
    char copyName[64];
    snprintf(copyName, sizeof(copyName), "Part_MetalFrame_%d_SET", newIndex);
    void* duplicateName = g_bindings.api.stringNew(copyName);
    void* unlockType = g_bindings.api.stringNew("Cheat");
    Il2CppClass* listClass = g_bindings.api.objectGetClass(customParts);
    MethodRef addMethod = find_method(listClass, "Add", 1);
    if (!duplicateName || !unlockType || !addMethod.address) {
        if (!g_loggedMetalFrameSkinTestCopyError) {
            LOGE("MetalFrame skin test copy unavailable: name or list binding missing");
            g_loggedMetalFrameSkinTestCopyError = true;
        }
        return;
    }

    void* duplicate = instantiate(
        source, Vector3{0.0f, 0.0f, 0.0f},
        Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, nullptr,
        g_bindings.unityObjectInstantiate.info);
    int32_t* customPartIndex =
        field_address<int32_t>(duplicate,
                               g_bindings.basePartCustomPartIndexOffset);
    void* gameObject = duplicate
                           ? getGameObject(
                                 duplicate,
                                 g_bindings.componentGetGameObject.info)
                           : nullptr;
    if (!duplicate || !customPartIndex || !gameObject) {
        if (!g_loggedMetalFrameSkinTestCopyError) {
            LOGE("MetalFrame skin test copy failed: Unity could not clone the skin");
            g_loggedMetalFrameSkinTestCopyError = true;
        }
        return;
    }

    setName(duplicate, duplicateName, g_bindings.unityObjectSetName.info);
    *customPartIndex = newIndex;
    setActive(gameObject, false, g_bindings.gameObjectSetActive.info);
    auto add = reinterpret_cast<ListAddFn>(addMethod.address);
    add(customParts, duplicate, addMethod.info);
    unlockPart(duplicate, unlockType,
               g_bindings.customizationUnlockPart.info);
    g_metalFrameSkinTestCopyAdded = true;
    LOGI("Added runtime MetalFrame skin test copy at custom index %d",
         newIndex);
}

static void hook_ConstructionUI_Awake(void* instance,
                                     const Il2CppMethodInfo* method) {
    ensure_pumpkin_in_game_data();
    add_metal_frame_skin_test_copy();
    orig_ConstructionUI_Awake(instance, method);
}

static void hook_ConstructionUI_Update(void* instance, const Il2CppMethodInfo* method) {
    ensure_unlimited_builder_stock(instance);
    bool* pointerSecondaryDown = nullptr;
    bool previousSecondaryDown = false;
    bool synthesizeDeleteDown = false;
    if (!g_uiButtonConsumedForTouch) {
        if (instance && get_level_manager_state() == kBuildingLevelState &&
            g_bindings.guiPointerSecondaryDownOffset != 0) {
            auto getPointer = reinterpret_cast<GuiManagerGetPointerFn>(
                g_bindings.guiManagerGetPointer.address);
            void* pointer = getPointer(g_bindings.guiManagerGetPointer.info);
            pointerSecondaryDown = field_address<bool>(
                pointer, g_bindings.guiPointerSecondaryDownOffset);
            bool* onWidget = field_address<bool>(
                pointer, g_bindings.guiPointerOnWidgetOffset);
            TouchData touch{};
            if (pointerSecondaryDown && onWidget && get_touch_count() == 1 &&
                get_touch(0, &touch) && touch.phase != 3 && touch.phase != 4) {
                if (g_partDeleteHoldUI != instance ||
                    g_partDeleteHoldFingerId != touch.fingerId) {
                    g_partDeleteHoldUI = instance;
                    g_partDeleteHoldFingerId = touch.fingerId;
                    g_partDeleteHoldTime = 0.0f;
                    g_partDeleteHoldTriggered = false;
                }
                if (!g_partDeleteHoldTriggered && !*onWidget &&
                    !is_construction_ui_dragging(instance) && touch.phase == 2) {
                    auto getDeltaTime = reinterpret_cast<TimeGetDeltaTimeFn>(
                        g_bindings.timeGetDeltaTime.address);
                    g_partDeleteHoldTime +=
                        getDeltaTime(g_bindings.timeGetDeltaTime.info);
                    if (g_partDeleteHoldTime >= kPartDeleteHoldSeconds) {
                        previousSecondaryDown = *pointerSecondaryDown;
                        *pointerSecondaryDown = true;
                        synthesizeDeleteDown = true;
                        g_partDeleteHoldTriggered = true;
                        LOGI("Single-part long-press deletion enabled");
                    }
                } else if (!g_partDeleteHoldTriggered) {
                    g_partDeleteHoldTime = 0.0f;
                }
            } else {
                reset_part_delete_hold();
            }
        } else {
            reset_part_delete_hold();
        }
        Vector3* pointerTime =
            instance && g_bindings.uiPointerTimeOffset
                ? field_address<Vector3>(instance, g_bindings.uiPointerTimeOffset)
                : nullptr;
        if (g_partDeleteHoldTriggered && pointerTime) {
            pointerTime->y = 0.0f;
        }
        orig_ConstructionUI_Update(instance, method);
        if (g_partDeleteHoldTriggered && pointerTime) {
            pointerTime->y = 0.0f;
        }
        if (synthesizeDeleteDown) *pointerSecondaryDown = previousSecondaryDown;
    } else {
        reset_part_delete_hold();
    }
    if (!instance) return;

    apply_progress_unlocks();
    bool* allowDragPlacement =
        field_address<bool>(instance, g_bindings.uiAllowDragPlacementOffset);
    if (allowDragPlacement) *allowDragPlacement = false;
    auto getLevelManager =
        reinterpret_cast<GetLevelManagerFn>(g_bindings.getLevelManager.address);
    void* levelManager = getLevelManager(g_bindings.getLevelManager.info);
    if (levelManager) {
        *field_address<bool>(levelManager,
                             g_bindings.levelManagerSuperGlueAllowedOffset) = true;
        *field_address<bool>(levelManager,
                             g_bindings.levelManagerSuperMagnetAllowedOffset) = true;
        *field_address<bool>(levelManager,
                             g_bindings.levelManagerTurboChargeAllowedOffset) = true;
        if (!g_loggedPowerupFlags) {
            LOGI("Power-up permissions enabled for this level");
            g_loggedPowerupFlags = true;
        }
    }

    if (g_bindings.uiClearButtonOffset && g_bindings.uiPlayButtonOffset &&
        g_bindings.gameObjectGetTransform.address &&
        g_bindings.transformSetLocalPosition.address &&
        g_bindings.screenGetWidth.address &&
        g_bindings.screenGetHeight.address) {
        auto getTransform = reinterpret_cast<GameObjectGetTransformFn>(
            g_bindings.gameObjectGetTransform.address);
        auto setLocalPosition = reinterpret_cast<TransformSetLocalPositionFn>(
            g_bindings.transformSetLocalPosition.address);
        auto getScreenWidth =
            reinterpret_cast<ScreenGetWidthFn>(g_bindings.screenGetWidth.address);
        auto getScreenHeight =
            reinterpret_cast<ScreenGetHeightFn>(g_bindings.screenGetHeight.address);
        int32_t width = getScreenWidth(g_bindings.screenGetWidth.info);
        int32_t height = getScreenHeight(g_bindings.screenGetHeight.info);
        if (width > 0 && height > 0) {
            float rightEdge =
                static_cast<float>(width) / static_cast<float>(height) * 10.0f;
            void* clearButton =
                read_object_field(instance, g_bindings.uiClearButtonOffset);
            void* playButton =
                read_object_field(instance, g_bindings.uiPlayButtonOffset);
            if (clearButton) {
                void* transform =
                    getTransform(clearButton, g_bindings.gameObjectGetTransform.info);
                if (transform) {
                    setLocalPosition(transform, Vector3{rightEdge - 5.93333f, 4.0f, 0.0f},
                                     g_bindings.transformSetLocalPosition.info);
                }
            }
            if (playButton) {
                void* transform =
                    getTransform(playButton, g_bindings.gameObjectGetTransform.info);
                if (transform) {
                    setLocalPosition(transform, Vector3{rightEdge - 1.9869f, 4.0f, 0.0f},
                                     g_bindings.transformSetLocalPosition.info);
                }
            }
        }
    }
}

static void hook_GameProgress_Update(void* instance,
                                    const Il2CppMethodInfo* method) {
    orig_GameProgress_Update(instance, method);
    apply_progress_unlocks();
}

static bool hook_CanPlacePartAtGridCell(void* instance, int32_t, int32_t,
                                        const Il2CppMethodInfo*) {
    return instance != nullptr;
}

static bool part_type_has_construction_icon(int32_t partType) {
    if (!g_bindings.wpfGetGameData.address ||
        !g_bindings.gameDataGetPart.address ||
        !g_bindings.gameObjectGetComponent.address ||
        !g_bindings.basePartTypeObject ||
        !g_bindings.basePartConstructionIconOffset) {
        if (!g_loggedPartIconLookupUnavailable) {
            LOGE("All-parts stock unavailable: construction icon bindings missing");
            g_loggedPartIconLookupUnavailable = true;
        }
        return false;
    }

    using WpfGetGameDataFn = void* (*)(const Il2CppMethodInfo*);
    using GameDataGetPartFn =
        void* (*)(void*, int32_t, const Il2CppMethodInfo*);
    using GameObjectGetComponentFn =
        void* (*)(void*, void*, const Il2CppMethodInfo*);
    auto getGameData = reinterpret_cast<WpfGetGameDataFn>(
        g_bindings.wpfGetGameData.address);
    auto getPart = reinterpret_cast<GameDataGetPartFn>(
        g_bindings.gameDataGetPart.address);
    auto getComponent = reinterpret_cast<GameObjectGetComponentFn>(
        g_bindings.gameObjectGetComponent.address);

    void* gameData = getGameData(g_bindings.wpfGetGameData.info);
    void* part = gameData
                     ? getPart(gameData, partType,
                               g_bindings.gameDataGetPart.info)
                     : nullptr;
    void* basePart =
        part ? getComponent(part, g_bindings.basePartTypeObject,
                            g_bindings.gameObjectGetComponent.info)
             : nullptr;
    return read_object_field(basePart,
                             g_bindings.basePartConstructionIconOffset) !=
           nullptr;
}

static int hook_GetPartTypeCount(void* instance, int32_t partType,
                                const Il2CppMethodInfo* method) {
    if (!instance) return 0;
    int32_t count = orig_GetPartTypeCount
                        ? orig_GetPartTypeCount(instance, partType, method)
                        : 0;
    if (count > 0 || partType == 18 || partType == 42 ||
        part_type_has_construction_icon(partType)) {
        return kUnlimitedInventoryCount;
    }
    return 0;
}

static bool hook_ContraptionValidate(void* instance,
                                     const Il2CppMethodInfo*) {
    if (!instance) return false;
    if (!g_loggedContraptionValidationBypass) {
        LOGI("Contraption validation bypass enabled for all levels");
        g_loggedContraptionValidationBypass = true;
    }
    return true;
}

static int hook_PartDescGetCurrentCount(void* instance,
                                        const Il2CppMethodInfo* method) {
    int32_t* useCount =
        field_address<int32_t>(instance, g_bindings.partDescUseCountOffset);
    if (useCount) return *useCount;
    return orig_PartDescGetCurrentCount
               ? orig_PartDescGetCurrentCount(instance, method)
               : 0;
}

static bool hook_INSettings_GetBool(int32_t feature,
                                    const Il2CppMethodInfo* method) {
    if (feature == kPartCounterFeature) return true;
    if (feature == kPartPlacementOperationFeature) return false;
    if (feature == kPartDeletionOperationFeature) return false;
    if (feature == kInfiniteGridFeature ||
        feature == kRenderInfiniteGridFeature ||
        feature == kCancelPigBoundsDetectionFeature ||
        feature == kCancelPartValidationFeature ||
        feature == kPartDeselectionOperationFeature ||
        feature == kSetBuildingButtonPositionFeature) {
        return true;
    }
    return orig_INSettings_GetBool(feature, method);
}

static bool hook_CustomizationIsPartNew(void*,
                                        const Il2CppMethodInfo*) {
    return false;
}

static void* hook_PartCounterGetAtlasMaterial(void* instance, void* currentMaterial,
                                               int32_t, const Il2CppMethodInfo* method) {
    if (orig_PartCounterGetAtlasMaterial) {
        return orig_PartCounterGetAtlasMaterial(instance, currentMaterial, 1,
                                                method);
    }
    return currentMaterial;
}

static void* get_empty_il2cpp_string() {
    if (g_emptyIl2CppString) return g_emptyIl2CppString;
    g_emptyIl2CppString = g_bindings.api.stringNew("");
    if (!g_emptyIl2CppString && !g_loggedEmptyTextAllocationError) {
        LOGE("Could not allocate empty UI text string");
        g_loggedEmptyTextAllocationError = true;
    }
    return g_emptyIl2CppString;
}

static int32_t hook_UnlimitedPowerupCount(const Il2CppMethodInfo*) {
    return kUnlimitedInventoryCount;
}

static void hook_PowerupButton_SetText(void* instance, void* text,
                                       const Il2CppMethodInfo* method) {
    if (!instance) return;
    void* emptyText = get_empty_il2cpp_string();
    if (!emptyText) {
        LOGE("Could not allocate empty power-up label; preserving original text");
        orig_PowerupButton_SetText(instance, text, method);
        return;
    }
    orig_PowerupButton_SetText(instance, emptyText, method);
}

static bool hook_GetSuperBluePrintsAllowed(void* instance,
                                          const Il2CppMethodInfo*) {
    return instance != nullptr;
}

static bool hook_CanMoveOnGrid(void* instance, int32_t, int32_t,
                               const Il2CppMethodInfo*) {
    if (!instance) return false;
    void* parts = read_object_field(instance, g_bindings.contraptionPartsOffset);
    int32_t count = 0;
    return get_list_count(parts, &count) && count > 0;
}

static void hook_MoveOnGrid(void* instance, int32_t dx, int32_t dy,
                            const Il2CppMethodInfo* method) {
    if (!instance) return;
    void* parts = read_object_field(instance, g_bindings.contraptionPartsOffset);
    int32_t count = 0;
    if (!get_list_count(parts, &count)) {
        orig_MoveOnGrid(instance, dx, dy, method);
        return;
    }

    void* partMap = read_object_field(instance, g_bindings.contraptionPartMapOffset);
    if (!clear_collection(partMap)) {
        LOGE("Could not clear the contraption part map; using the game's bounded move");
        orig_MoveOnGrid(instance, dx, dy, method);
        return;
    }

    auto setPartPos = reinterpret_cast<SetPartPosFn>(g_bindings.setPartPos.address);
    for (int32_t i = 0; i < count; ++i) {
        void* part = get_list_item(parts, i);
        if (!part) continue;
        int32_t x = *field_address<int32_t>(part, g_bindings.partCoordXOffset);
        int32_t y = *field_address<int32_t>(part, g_bindings.partCoordYOffset);
        setPartPos(instance, x + dx, y + dy, part, g_bindings.setPartPos.info);
    }
}

static void hook_IngameCamera_UpdateCameraFollow(
    void* instance, Vector3* currentPosition, float* orthographicSize,
    const Il2CppMethodInfo* method);
static Vector3 hook_GetPanDelta(void* instance, const Il2CppMethodInfo* method);
static float hook_GetZoomDelta(void* instance, const Il2CppMethodInfo* method);

static void hook_IngameCamera_UpdateCameraFollow(
    void* instance, Vector3* currentPosition, float* orthographicSize,
    const Il2CppMethodInfo* method) {
    log_camera_debug("UpdateCameraFollow", instance, currentPosition,
                     orthographicSize);
    int32_t levelState = get_level_manager_state();
    if (!instance || !currentPosition || !orthographicSize) {
        orig_IngameCamera_UpdateCameraFollow(instance, currentPosition,
                                             orthographicSize, method);
        return;
    }
    bool manualCameraActive =
        g_manualCameraEnabled || levelState == kBuildingLevelState;
    if (!manualCameraActive &&
        levelState == kRunningLevelState) {
        update_camera_zoom_limits(instance);
        orig_IngameCamera_UpdateCameraFollow(instance, currentPosition,
                                             orthographicSize, method);
        *orthographicSize = std::max(kRunZoomMin,
                                     std::min(kModdedRunZoomMax, *orthographicSize));
        update_camera_zoom_limits(instance);
        return;
    }
    if (!manualCameraActive ||
        (levelState != kRunningLevelState && levelState != kBuildingLevelState)) {
        orig_IngameCamera_UpdateCameraFollow(instance, currentPosition,
                                             orthographicSize, method);
        return;
    }

    if (levelState == kRunningLevelState && g_manualCameraEnabled) {
        orig_IngameCamera_UpdateCameraFollow(instance, currentPosition,
                                             orthographicSize, method);
    }

    bool* freeCameraMode =
        field_address<bool>(instance, g_bindings.cameraFreeModeOffset);
    bool* autoZoomEnabled =
        field_address<bool>(instance, g_bindings.cameraAutoZoomEnabledOffset);
    float* autoZoomAmount =
        field_address<float>(instance, g_bindings.cameraAutoZoomAmountOffset);
    bool* returningToDefaultPosition =
        field_address<bool>(
            instance, g_bindings.cameraReturningToDefaultPositionOffset);
    float* returnToCenterTimer =
        field_address<float>(instance, g_bindings.cameraReturnToCenterTimerOffset);
    bool* isPanning =
        field_address<bool>(instance, g_bindings.cameraIsPanningOffset);
    float* panningSpeed =
        field_address<float>(instance, g_bindings.cameraPanningSpeedOffset);
    Vector3* panningVelocity =
        field_address<Vector3>(instance, g_bindings.cameraPanningVelocityOffset);
    Vector3* panPosition =
        field_address<Vector3>(instance, g_bindings.cameraPanPositionOffset);
    float* minZoom = field_address<float>(instance, g_bindings.cameraMinZoomOffset);
    float* maxZoom = field_address<float>(instance, g_bindings.cameraMaxZoomOffset);

    *freeCameraMode = false;
    *autoZoomEnabled = true;
    *autoZoomAmount = 0.0f;
    *returningToDefaultPosition = false;
    *returnToCenterTimer = 0.0f;
    if (!g_loggedManualCamera) {
        LOGI("Manual camera pan retained while pig-follow remains enabled");
        g_loggedManualCamera = true;
    }

    Vector3 panDelta{0.0f, 0.0f, 0.0f};
    if (*isPanning) {
        panDelta = hook_GetPanDelta(instance, g_bindings.getPanDelta.info);
    } else if (*panningSpeed > 10.0f) {
        float deltaTime = reinterpret_cast<TimeGetDeltaTimeFn>(
            g_bindings.timeGetDeltaTime.address)(
            g_bindings.timeGetDeltaTime.info);
        float velocityMagnitude =
            std::hypot(panningVelocity->x, panningVelocity->y);
        if (deltaTime > 0.0f && velocityMagnitude > 0.0f) {
            float scale = deltaTime * (*panningSpeed - 10.0f) /
                          velocityMagnitude;
            panDelta.x = panningVelocity->x * scale;
            panDelta.y = panningVelocity->y * scale;
        }
        *panningSpeed *= std::pow(0.925f, deltaTime / (1.0f / 60.0f));
    }

    currentPosition->x += panDelta.x;
    currentPosition->y += panDelta.y;
    panPosition->x += panDelta.x;
    panPosition->y += panDelta.y;

    float zoomDelta =
        hook_GetZoomDelta(instance, g_bindings.cameraGetZoomDelta.info);
    *orthographicSize =
        std::max(*minZoom, std::min(*maxZoom, *orthographicSize + zoomDelta));
}

static void hook_IngameCamera_UpdateCameraBuilding(
    void* instance, Vector3* currentPosition, float* orthographicSize,
    const Il2CppMethodInfo* method) {
    if (!instance || !currentPosition || !orthographicSize ||
        get_level_manager_state() != kBuildingLevelState) {
        orig_IngameCamera_UpdateCameraBuilding(instance, currentPosition,
                                               orthographicSize, method);
        return;
    }

    if (!g_loggedBuildFollowRemoved) {
        LOGI("Build camera target-return disabled; manual pan and zoom retained");
        g_loggedBuildFollowRemoved = true;
    }
    hook_IngameCamera_UpdateCameraFollow(instance, currentPosition,
                                         orthographicSize, method);
}

static void hook_InGameFlightMenu_OnEnable(
    void* instance, const Il2CppMethodInfo* method) {
    orig_InGameFlightMenu_OnEnable(instance, method);

    void* buttonObject =
        read_object_field(instance, g_bindings.flightMenuSnapshotButtonOffset);
    if (!buttonObject) {
        LOGE("Could not find the hidden camera button in the flight menu");
        return;
    }

    g_cameraToggleButtonObject = buttonObject;
    auto getTransform = reinterpret_cast<GameObjectGetTransformFn>(
        g_bindings.gameObjectGetTransform.address);
    auto getMenuTransform = reinterpret_cast<ComponentGetTransformFn>(
        g_bindings.componentGetTransform.address);
    auto setParent = reinterpret_cast<TransformSetParentFn>(
        g_bindings.transformSetParent.address);
    auto setLocalPosition = reinterpret_cast<TransformSetLocalPositionFn>(
        g_bindings.transformSetLocalPosition.address);
    auto setActive = reinterpret_cast<GameObjectSetActiveFn>(
        g_bindings.gameObjectSetActive.address);
    auto getScreenWidth =
        reinterpret_cast<ScreenGetWidthFn>(g_bindings.screenGetWidth.address);
    auto getScreenHeight =
        reinterpret_cast<ScreenGetHeightFn>(g_bindings.screenGetHeight.address);

    int32_t width = getScreenWidth(g_bindings.screenGetWidth.info);
    int32_t height = getScreenHeight(g_bindings.screenGetHeight.info);
    if (width > 0 && height > 0) {
        void* buttonTransform = getTransform(
            buttonObject, g_bindings.gameObjectGetTransform.info);
        void* menuTransform = getMenuTransform(
            instance, g_bindings.componentGetTransform.info);
        if (buttonTransform && menuTransform) {
            setParent(buttonTransform, menuTransform, false,
                      g_bindings.transformSetParent.info);
            float right = static_cast<float>(width) /
                          static_cast<float>(height) * 10.0f - 1.9869f;
            setLocalPosition(buttonTransform, Vector3{right, 3.0f, 0.0f},
                             g_bindings.transformSetLocalPosition.info);
        } else {
            LOGE("Could not position the camera toggle button");
        }
    }
    setActive(buttonObject, true, g_bindings.gameObjectSetActive.info);
    if (!g_loggedCameraToggleCreated) {
        LOGI("Camera toggle shown at the top-right of the flight HUD");
        g_loggedCameraToggleCreated = true;
    }
}

static void hook_Widget_SendInput(void* instance, InputEventData input,
                                  const Il2CppMethodInfo* method) {
    if (input.type == 0) g_uiButtonConsumedForTouch = true;
    orig_Widget_SendInput(instance, input, method);
}

static void reset_camera_to_pig_follow() {
    if (!g_bindings.getIngameCamera.address) {
        LOGE("Could not restore pig-follow camera: camera accessor unavailable");
        return;
    }
    auto getIngameCamera =
        reinterpret_cast<GetIngameCameraFn>(g_bindings.getIngameCamera.address);
    void* camera = getIngameCamera(g_bindings.getIngameCamera.info);
    if (!camera) {
        LOGE("Could not restore pig-follow camera: camera instance unavailable");
        return;
    }

    bool* freeCameraMode =
        field_address<bool>(camera, g_bindings.cameraFreeModeOffset);
    bool* autoZoomEnabled =
        field_address<bool>(camera, g_bindings.cameraAutoZoomEnabledOffset);
    float* autoZoomAmount =
        field_address<float>(camera, g_bindings.cameraAutoZoomAmountOffset);
    bool* returningToDefaultPosition = field_address<bool>(
        camera, g_bindings.cameraReturningToDefaultPositionOffset);
    float* returnToCenterTimer =
        field_address<float>(camera, g_bindings.cameraReturnToCenterTimerOffset);
    bool* isPanning =
        field_address<bool>(camera, g_bindings.cameraIsPanningOffset);
    bool* isStartingPan =
        field_address<bool>(camera, g_bindings.cameraIsStartingPanOffset);
    float* panningSpeed =
        field_address<float>(camera, g_bindings.cameraPanningSpeedOffset);
    Vector3* panningVelocity =
        field_address<Vector3>(camera, g_bindings.cameraPanningVelocityOffset);
    Vector3* panPosition =
        field_address<Vector3>(camera, g_bindings.cameraPanPositionOffset);
    Vector3* panStartPosition =
        field_address<Vector3>(camera, g_bindings.cameraPanStartPositionOffset);
    int32_t* panFingerId =
        field_address<int32_t>(camera, g_bindings.cameraPanTouchFingerIdOffset);
    if (!freeCameraMode || !autoZoomEnabled || !autoZoomAmount ||
        !returningToDefaultPosition || !returnToCenterTimer || !isPanning ||
        !isStartingPan || !panningSpeed || !panningVelocity || !panPosition ||
        !panStartPosition || !panFingerId) {
        LOGE("Could not restore pig-follow camera: camera fields unavailable");
        return;
    }

    *freeCameraMode = false;
    *autoZoomEnabled = true;
    *autoZoomAmount = 0.0f;
    *returningToDefaultPosition = false;
    *returnToCenterTimer = 0.0f;
    *isPanning = false;
    *isStartingPan = false;
    *panningSpeed = 0.0f;
    *panningVelocity = Vector3{0.0f, 0.0f, 0.0f};
    *panPosition = Vector3{0.0f, 0.0f, 0.0f};
    *panStartPosition = Vector3{0.0f, 0.0f, 0.0f};
    *panFingerId = -1;
    int32_t* cameraState =
        field_address<int32_t>(camera, g_bindings.cameraStateOffset);
    if (cameraState) *cameraState = 0;
}

static void hook_Button_OnActivate(void* instance,
                                   const Il2CppMethodInfo* method) {
    g_uiButtonConsumedForTouch = true;
    if (g_cameraToggleButtonObject) {
        auto getGameObject = reinterpret_cast<ComponentGetGameObjectFn>(
            g_bindings.componentGetGameObject.address);
        void* buttonObject = getGameObject(
            instance, g_bindings.componentGetGameObject.info);
        if (buttonObject == g_cameraToggleButtonObject) {
            if (g_cameraToggleConsumedForTouch) return;
            g_cameraToggleConsumedForTouch = true;
            g_manualCameraEnabled = !g_manualCameraEnabled;
            if (g_manualCameraEnabled) {
                LOGI("Manual camera enabled");
            } else {
                reset_camera_to_pig_follow();
                LOGI("Camera following pig; run zoom range %.0f..%.0f",
                     kRunZoomMin, kBuildZoomMax);
            }
            return;
        }
    }
    orig_Button_OnActivate(instance, method);
}

static void hook_IngameCamera_Update(void* instance, const Il2CppMethodInfo* method) {
    if (get_touch_count() == 0) {
        g_uiButtonConsumedForTouch = false;
        g_cameraToggleConsumedForTouch = false;
    }

    auto getLevelManager =
        reinterpret_cast<GetLevelManagerFn>(g_bindings.getLevelManager.address);
    auto getConstructionUI = reinterpret_cast<LevelManagerGetConstructionUIFn>(
        g_bindings.levelManagerGetConstructionUI.address);
    void* levelManager = getLevelManager(g_bindings.getLevelManager.info);
    void* constructionUI =
        levelManager ? getConstructionUI(
                           levelManager, g_bindings.levelManagerGetConstructionUI.info)
                     : nullptr;
    bool isDragging = is_construction_ui_dragging(constructionUI);
    bool allowCameraInput =
        get_level_manager_state() != kBuildingLevelState &&
        !is_pointer_over_widget() && !isDragging;
    int32_t* cameraState =
        field_address<int32_t>(instance, g_bindings.cameraStateOffset);
    if (get_level_manager_state() == kBuildingLevelState && cameraState &&
        *cameraState == 0) {
        *cameraState = kBuildingCameraState;
        if (!g_loggedBuildCameraStart) {
            LOGI("Skipped automatic build-camera target snap");
            g_loggedBuildCameraStart = true;
        }
    }
    if (is_build_camera_mode(instance)) {
        update_touch_pan_state(instance, allowCameraInput);
    }
    int32_t* selectedElement =
        field_address<int32_t>(constructionUI, g_bindings.uiSelectedElementOffset);
    int32_t previousSelectedElement = 0;
    bool selectionTemporarilyCleared =
        allowCameraInput && selectedElement && is_building_camera(instance) &&
        *selectedElement != -1;
    if (selectionTemporarilyCleared) {
        previousSelectedElement = *selectedElement;
        *selectedElement = -1;
        if (!g_loggedSelectionBypass) {
            LOGI("Camera input enabled outside widgets and part drags");
            g_loggedSelectionBypass = true;
        }
    }

    update_camera_zoom_limits(instance);
    orig_IngameCamera_Update(instance, method);
    update_camera_zoom_limits(instance);
    if (selectionTemporarilyCleared) *selectedElement = previousSelectedElement;
    if (!g_loggedBuildCamera && is_building_camera(instance)) {
        float minZoom = *field_address<float>(instance, g_bindings.cameraMinZoomOffset);
        float maxZoom = *field_address<float>(instance, g_bindings.cameraMaxZoomOffset);
        LOGI("Build camera using modded zoom limits %.2f..%.2f", minZoom, maxZoom);
        g_loggedBuildCamera = true;
    }
}

static void hook_EnforceCameraLimits(void* instance, Vector3* newPosition,
                                    float* orthographicSize, const Il2CppMethodInfo* method) {
    int32_t levelState = get_level_manager_state();
    if (is_build_camera_mode(instance) ||
        levelState == kRunningLevelState ||
        levelState == kPreviewWhileRunningLevelState) {
        if (newPosition) newPosition->z = kCameraDepth;
        if (!g_loggedCameraLimits) {
            LOGI("Camera level bounds disabled while building and running");
            g_loggedCameraLimits = true;
        }
        return;
    }

    orig_EnforceCameraLimits(instance, newPosition, orthographicSize, method);
}

static Vector3 hook_GetPanDelta(void* instance, const Il2CppMethodInfo* method) {
    if (get_level_manager_state() == kBuildingLevelState) {
        return Vector3{0.0f, 0.0f, 0.0f};
    }
    if (!is_build_camera_mode(instance)) return orig_GetPanDelta(instance, method);
    if (get_touch_count() != 1) return Vector3{0.0f, 0.0f, 0.0f};

    bool* isPanning = field_address<bool>(instance, g_bindings.cameraIsPanningOffset);
    if (!isPanning || !*isPanning) return Vector3{0.0f, 0.0f, 0.0f};

    TouchData touch{};
    int32_t* panFingerId =
        field_address<int32_t>(instance, g_bindings.cameraPanTouchFingerIdOffset);
    if (!panFingerId || !get_touch(0, &touch) || touch.fingerId != *panFingerId) {
        return Vector3{0.0f, 0.0f, 0.0f};
    }

    void* camera = read_object_field(instance, g_bindings.cameraObjectOffset);
    if (!camera) return Vector3{0.0f, 0.0f, 0.0f};
    auto getOrthographicSize =
        reinterpret_cast<CameraGetFloatFn>(g_bindings.cameraGetOrthographicSize.address);
    auto getScreenHeight =
        reinterpret_cast<ScreenGetHeightFn>(g_bindings.screenGetHeight.address);
    float orthographicSize =
        getOrthographicSize(camera, g_bindings.cameraGetOrthographicSize.info);
    int32_t screenHeight = getScreenHeight(g_bindings.screenGetHeight.info);
    if (orthographicSize <= 0.0f || screenHeight <= 0) {
        return Vector3{0.0f, 0.0f, 0.0f};
    }

    float unitsPerPixel = 2.0f * orthographicSize / static_cast<float>(screenHeight);
    Vector3 delta{-touch.deltaPosition.x * unitsPerPixel * kBuildPanMultiplier,
                  -touch.deltaPosition.y * unitsPerPixel * kBuildPanMultiplier, 0.0f};
    if (!g_loggedCameraPan && (delta.x != 0.0f || delta.y != 0.0f)) {
        LOGI("Build camera received raw touch pan input");
        g_loggedCameraPan = true;
    }
    return delta;
}

static void hook_DoPanning(void* instance, const Il2CppMethodInfo* method) {
    if (get_level_manager_state() == kBuildingLevelState) {
        bool* isPanning = field_address<bool>(instance, g_bindings.cameraIsPanningOffset);
        bool* isStartingPan = field_address<bool>(instance, g_bindings.cameraIsStartingPanOffset);
        float* panningSpeed = field_address<float>(instance, g_bindings.cameraPanningSpeedOffset);
        if (isPanning) *isPanning = false;
        if (isStartingPan) *isStartingPan = false;
        if (panningSpeed) *panningSpeed = 0.0f;
        return;
    }
    orig_DoPanning(instance, method);
    if (!is_building_camera(instance) || get_touch_count() != 2 ||
        is_pointer_over_widget()) {
        return;
    }

    auto getLevelManager =
        reinterpret_cast<GetLevelManagerFn>(g_bindings.getLevelManager.address);
    auto getConstructionUI = reinterpret_cast<LevelManagerGetConstructionUIFn>(
        g_bindings.levelManagerGetConstructionUI.address);
    void* levelManager = getLevelManager(g_bindings.getLevelManager.info);
    void* constructionUI =
        levelManager ? getConstructionUI(
                           levelManager, g_bindings.levelManagerGetConstructionUI.info)
                     : nullptr;
    if (is_construction_ui_dragging(constructionUI)) return;

    bool* isPanning = field_address<bool>(instance, g_bindings.cameraIsPanningOffset);
    if (isPanning) *isPanning = true;
}

static float hook_GetZoomDelta(void* instance, const Il2CppMethodInfo* method) {
    if (get_level_manager_state() == kBuildingLevelState) {
        return 0.0f;
    }
    float delta = orig_GetZoomDelta(instance, method);
    int32_t levelState = get_level_manager_state();
    if ((levelState == kRunningLevelState ||
         levelState == kPreviewWhileRunningLevelState) &&
        delta == 0.0f && get_touch_count() == 2 &&
        !is_pointer_over_widget()) {
        delta = get_raw_pinch_zoom_delta();
    }
    if (is_build_camera_mode(instance)) {
        if (delta == 0.0f && !is_pointer_over_widget()) {
            auto getLevelManager =
                reinterpret_cast<GetLevelManagerFn>(g_bindings.getLevelManager.address);
            auto getConstructionUI = reinterpret_cast<LevelManagerGetConstructionUIFn>(
                g_bindings.levelManagerGetConstructionUI.address);
            void* levelManager = getLevelManager(g_bindings.getLevelManager.info);
            void* constructionUI =
                levelManager ? getConstructionUI(
                                   levelManager, g_bindings.levelManagerGetConstructionUI.info)
                             : nullptr;
            if (!is_construction_ui_dragging(constructionUI)) {
                delta = get_raw_pinch_zoom_delta();
            }
        }
        delta *= kBuildZoomMultiplier;
        if (!g_loggedCameraZoom && delta != 0.0f) {
            LOGI("Build camera received touch zoom input");
            g_loggedCameraZoom = true;
        }
    }
    return delta;
}

static void hook_IngameCamera_UpdateGameCamera(
    void* instance, Vector3* currentPosition, float* orthographicSize,
    const Il2CppMethodInfo* method) {
    log_camera_debug("UpdateGameCamera", instance, currentPosition,
                     orthographicSize);
    if (!instance || !currentPosition || !orthographicSize) return;
    int32_t levelState = get_level_manager_state();
    if (levelState == kRunningLevelState ||
        levelState == kPreviewWhileRunningLevelState) {
        update_camera_zoom_limits(instance);
        orig_IngameCamera_UpdateGameCamera(instance, currentPosition,
                                           orthographicSize, method);
        *orthographicSize = std::max(kRunZoomMin,
                                     std::min(kModdedRunZoomMax, *orthographicSize));
        update_camera_zoom_limits(instance);
        return;
    }
    orig_IngameCamera_UpdateGameCamera(instance, currentPosition,
                                       orthographicSize, method);
}

static void hook_LevelManager_SetGameState(void* instance, int32_t newState,
                                           const Il2CppMethodInfo* method) {
    if (newState == kIntroPreviewLevelState &&
        get_level_manager_state() == kUndefinedLevelState) {
        newState = kBuildingLevelState;
        if (!g_loggedIntroPreviewSkipped) {
            LOGI("Skipped automatic intro camera preview");
            g_loggedIntroPreviewSkipped = true;
        }
    }
    orig_LevelManager_SetGameState(instance, newState, method);
    if (newState == kRunningLevelState) {
        reset_camera_to_pig_follow();
    }
}

static void hook_IgnorePigOutOfBounds(void* instance, void*,
                                      const Il2CppMethodInfo*) {
    if (!instance) return;
    if (!g_loggedPigOutOfBoundsIgnored) {
        LOGI("Ignored out-of-bounds run stop; pig may continue outside the level");
        g_loggedPigOutOfBoundsIgnored = true;
    }
}

static bool install_hooks() {
    bool anyInstalled = false;
    if (g_bindings.constructionAwake.address) {
        anyInstalled |= hook_method(
            g_bindings.constructionAwake,
            reinterpret_cast<void*>(hook_ConstructionUI_Awake),
            reinterpret_cast<void**>(&orig_ConstructionUI_Awake),
            "ConstructionUI.Awake (Pumpkin and skin test)");
    } else {
        LOGE("ConstructionUI.Awake unavailable; part registration disabled");
    }

    if (g_bindings.inSettingsGetBool.address) {
        anyInstalled |= hook_method(
            g_bindings.inSettingsGetBool,
            reinterpret_cast<void*>(hook_INSettings_GetBool),
            reinterpret_cast<void**>(&orig_INSettings_GetBool),
            "INSettings.GetBool");
    } else {
        LOGE("INSettings.GetBool binding unavailable; native grid and button layout not forced");
    }
    if (g_bindings.partCounterGetAtlasMaterial.address) {
        anyInstalled |= hook_method(
            g_bindings.partCounterGetAtlasMaterial,
            reinterpret_cast<void*>(hook_PartCounterGetAtlasMaterial),
            reinterpret_cast<void**>(&orig_PartCounterGetAtlasMaterial),
            "PartCounter.GetAtlasMaterial");
    } else {
        LOGE("PartCounter.GetAtlasMaterial binding unavailable");
    }
    if (g_bindings.customizationIsPartNew.address) {
        anyInstalled |= hook_method(
            g_bindings.customizationIsPartNew,
            reinterpret_cast<void*>(hook_CustomizationIsPartNew),
            reinterpret_cast<void**>(&orig_CustomizationIsPartNew),
            "CustomizationManager.IsPartNew");
    } else {
        LOGE("CustomizationManager.IsPartNew binding unavailable");
    }
    anyInstalled |= hook_method(g_bindings.canPlacePart, reinterpret_cast<void*>(hook_CanPlacePartAtGridCell),
                                reinterpret_cast<void**>(&orig_CanPlacePartAtGridCell),
                                "LevelManager.CanPlacePartAtGridCell");
    anyInstalled |= hook_method(
        g_bindings.levelManagerGetPartTypeCount,
        reinterpret_cast<void*>(hook_GetPartTypeCount),
        reinterpret_cast<void**>(&orig_GetPartTypeCount),
        "LevelManager.GetPartTypeCount (unlimited builder stock)");
    if (g_bindings.contraptionValidate.address) {
        anyInstalled |= hook_method(
            g_bindings.contraptionValidate,
            reinterpret_cast<void*>(hook_ContraptionValidate),
            reinterpret_cast<void**>(&orig_ContraptionValidate),
            "Contraption.ValidateContraption");
    } else {
        LOGE("Contraption.ValidateContraption binding unavailable");
    }
    if (g_bindings.partDescGetCurrentCount.address &&
        g_bindings.partDescUseCountOffset) {
        anyInstalled |= hook_method(
            g_bindings.partDescGetCurrentCount,
            reinterpret_cast<void*>(hook_PartDescGetCurrentCount),
            reinterpret_cast<void**>(&orig_PartDescGetCurrentCount),
            "ConstructionUI.PartDesc.get_CurrentCount (placed parts)");
    } else {
        LOGE("ConstructionUI.PartDesc.CurrentCount binding unavailable");
    }
    bool moveReady = g_bindings.canMoveOnGrid.address && g_bindings.moveOnGrid.address &&
                     g_bindings.setPartPos.address && g_bindings.contraptionPartsOffset &&
                     g_bindings.contraptionPartMapOffset && g_bindings.partCoordXOffset &&
                     g_bindings.partCoordYOffset;
    if (moveReady) {
        anyInstalled |= hook_method(g_bindings.canMoveOnGrid, reinterpret_cast<void*>(hook_CanMoveOnGrid),
                                    reinterpret_cast<void**>(&orig_CanMoveOnGrid),
                                    "Contraption.CanMoveOnGrid");
        anyInstalled |= hook_method(g_bindings.moveOnGrid, reinterpret_cast<void*>(hook_MoveOnGrid),
                                    reinterpret_cast<void**>(&orig_MoveOnGrid),
                                    "Contraption.MoveOnGrid");
    } else {
        LOGE("Contraption movement bindings incomplete");
    }

    bool cameraReady = g_bindings.cameraUpdate.address &&
                       g_bindings.cameraUpdateFollow.address &&
                       g_bindings.cameraUpdateGame.address &&
                       g_bindings.cameraUpdateBuilding.address &&
                       g_bindings.enforceCameraLimits.address &&
                       g_bindings.getPanDelta.address && g_bindings.cameraGetZoomDelta.address &&
                       g_bindings.cameraDoPanning.address &&
                       g_bindings.inputGetTouchCount.address &&
                       g_bindings.inputGetTouchInjected.address &&
                       g_bindings.timeGetDeltaTime.address && g_bindings.screenGetHeight.address &&
                       g_bindings.guiManagerGetPointer.address &&
                       g_bindings.constructionUIIsDragging.address &&
                       g_bindings.guiPointerOnWidgetOffset &&
                       g_bindings.cameraStateOffset && g_bindings.cameraIsPanningOffset &&
                       g_bindings.cameraPanStartPositionOffset &&
                       g_bindings.cameraPanTouchFingerIdOffset &&
                       g_bindings.cameraIsStartingPanOffset &&
                       g_bindings.cameraPanningSpeedOffset &&
                       g_bindings.cameraPanPositionOffset &&
                       g_bindings.cameraPanningVelocityOffset &&
                       g_bindings.cameraFreeModeOffset &&
                       g_bindings.cameraAutoZoomEnabledOffset &&
                       g_bindings.cameraAutoZoomAmountOffset &&
                       g_bindings.cameraReturningToDefaultPositionOffset &&
                       g_bindings.cameraReturnToCenterTimerOffset &&
                       g_bindings.cameraMaxZoomOffset && g_bindings.cameraMinZoomOffset;
    if (cameraReady) {
        anyInstalled |= hook_method(g_bindings.cameraUpdate, reinterpret_cast<void*>(hook_IngameCamera_Update),
                                    reinterpret_cast<void**>(&orig_IngameCamera_Update),
                                    "IngameCamera.Update");
        anyInstalled |= hook_method(
            g_bindings.cameraUpdateFollow,
            reinterpret_cast<void*>(hook_IngameCamera_UpdateCameraFollow),
            reinterpret_cast<void**>(&orig_IngameCamera_UpdateCameraFollow),
            "IngameCamera.UpdateCameraFollow");
        anyInstalled |= hook_method(
            g_bindings.cameraUpdateGame,
            reinterpret_cast<void*>(hook_IngameCamera_UpdateGameCamera),
            reinterpret_cast<void**>(&orig_IngameCamera_UpdateGameCamera),
            "IngameCamera.UpdateGameCamera");
        anyInstalled |= hook_method(
            g_bindings.cameraUpdateBuilding,
            reinterpret_cast<void*>(hook_IngameCamera_UpdateCameraBuilding),
            reinterpret_cast<void**>(&orig_IngameCamera_UpdateCameraBuilding),
            "IngameCamera.UpdateCameraBuilding");
        anyInstalled |= hook_method(g_bindings.enforceCameraLimits,
                                    reinterpret_cast<void*>(hook_EnforceCameraLimits),
                                    reinterpret_cast<void**>(&orig_EnforceCameraLimits),
                                    "IngameCamera.EnforceCameraLimits");
        anyInstalled |= hook_method(g_bindings.getPanDelta, reinterpret_cast<void*>(hook_GetPanDelta),
                                    reinterpret_cast<void**>(&orig_GetPanDelta),
                                    "IngameCamera.GetPanDelta");
        anyInstalled |= hook_method(g_bindings.cameraGetZoomDelta,
                                    reinterpret_cast<void*>(hook_GetZoomDelta),
                                    reinterpret_cast<void**>(&orig_GetZoomDelta),
                                    "IngameCamera.GetZoomDelta");
        anyInstalled |= hook_method(g_bindings.cameraDoPanning,
                                    reinterpret_cast<void*>(hook_DoPanning),
                                    reinterpret_cast<void**>(&orig_DoPanning),
                                    "IngameCamera.DoPanning");
    } else {
        LOGE("Camera bindings incomplete");
    }

    if (g_bindings.widgetSendInput.address) {
        anyInstalled |= hook_method(
            g_bindings.widgetSendInput,
            reinterpret_cast<void*>(hook_Widget_SendInput),
            reinterpret_cast<void**>(&orig_Widget_SendInput),
            "Widget.SendInput");
    } else {
        LOGE("Widget.SendInput unavailable; UI touch-through guard disabled");
    }

    bool cameraToggleReady =
        g_bindings.inGameFlightMenuOnEnable.address &&
        g_bindings.buttonOnActivate.address &&
        g_bindings.gameObjectSetActive.address &&
        g_bindings.gameObjectGetTransform.address &&
        g_bindings.componentGetGameObject.address &&
        g_bindings.componentGetTransform.address &&
        g_bindings.transformSetParent.address &&
        g_bindings.transformSetLocalPosition.address &&
        g_bindings.screenGetWidth.address &&
        g_bindings.flightMenuSnapshotButtonOffset;
    if (cameraToggleReady) {
        anyInstalled |= hook_method(
            g_bindings.inGameFlightMenuOnEnable,
            reinterpret_cast<void*>(hook_InGameFlightMenu_OnEnable),
            reinterpret_cast<void**>(&orig_InGameFlightMenu_OnEnable),
            "InGameFlightMenu.OnEnable");
        anyInstalled |= hook_method(
            g_bindings.buttonOnActivate,
            reinterpret_cast<void*>(hook_Button_OnActivate),
            reinterpret_cast<void**>(&orig_Button_OnActivate),
            "Button.OnActivate");
    } else {
        LOGE("Camera toggle UI bindings incomplete; toggle button unavailable");
    }

    anyInstalled |= hook_method(g_bindings.levelManagerSetGameState,
                                reinterpret_cast<void*>(hook_LevelManager_SetGameState),
                                reinterpret_cast<void**>(&orig_LevelManager_SetGameState),
                                "LevelManager.SetGameState");
    if (g_bindings.gameModeOnPigOutOfBounds.address) {
        anyInstalled |= hook_method(
            g_bindings.gameModeOnPigOutOfBounds,
            reinterpret_cast<void*>(hook_IgnorePigOutOfBounds),
            reinterpret_cast<void**>(&orig_GameMode_OnPigOutOfBounds),
            "GameMode.OnPigOutOfBounds");
    } else {
        LOGE("GameMode.OnPigOutOfBounds unavailable; base out-of-bounds stop not suppressed");
    }
    if (g_bindings.cakeRaceModeOnPigOutOfBounds.address) {
        anyInstalled |= hook_method(
            g_bindings.cakeRaceModeOnPigOutOfBounds,
            reinterpret_cast<void*>(hook_IgnorePigOutOfBounds),
            reinterpret_cast<void**>(&orig_CakeRaceMode_OnPigOutOfBounds),
            "CakeRaceMode.OnPigOutOfBounds");
    }
    if (g_bindings.gameProgressUpdate.address) {
        anyInstalled |= hook_method(
            g_bindings.gameProgressUpdate,
            reinterpret_cast<void*>(hook_GameProgress_Update),
            reinterpret_cast<void**>(&orig_GameProgress_Update),
            "GameProgress.Update");
    } else {
        LOGE("GameProgress.Update binding unavailable; unlocks will run on construction UI");
    }
    if (g_bindings.levelManagerGetSuperBluePrintsAllowed.address) {
        anyInstalled |= hook_method(
            g_bindings.levelManagerGetSuperBluePrintsAllowed,
            reinterpret_cast<void*>(hook_GetSuperBluePrintsAllowed),
            reinterpret_cast<void**>(&orig_GetSuperBluePrintsAllowed),
            "LevelManager.get_SuperBluePrintsAllowed");
    }

    if (g_bindings.constructionUpdate.address) {
        anyInstalled |= hook_method(g_bindings.constructionUpdate,
                                    reinterpret_cast<void*>(hook_ConstructionUI_Update),
                                    reinterpret_cast<void**>(&orig_ConstructionUI_Update),
                                    "ConstructionUI.Update");
    } else {
        LOGE("ConstructionUI.Update binding unavailable");
    }

    const MethodRef* powerupCountMethods[] = {
        &g_bindings.gameProgressBluePrintCount,
        &g_bindings.gameProgressNightVisionCount,
        &g_bindings.gameProgressSuperGlueCount,
        &g_bindings.gameProgressSuperMagnetCount,
        &g_bindings.gameProgressTurboChargeCount};
    const char* powerupCountNames[] = {
        "GameProgress.BluePrintCount (unlimited)",
        "GameProgress.NightVisionCount (unlimited)",
        "GameProgress.SuperGlueCount (unlimited)",
        "GameProgress.SuperMagnetCount (unlimited)",
        "GameProgress.TurboChargeCount (unlimited)"};
    for (size_t i = 0;
         i < sizeof(powerupCountMethods) / sizeof(powerupCountMethods[0]);
         ++i) {
        if (powerupCountMethods[i]->address) {
            anyInstalled |= hook_method(
                *powerupCountMethods[i],
                reinterpret_cast<void*>(hook_UnlimitedPowerupCount),
                reinterpret_cast<void**>(&orig_UnlimitedPowerupCounts[i]),
                powerupCountNames[i]);
        } else {
            LOGE("%s binding unavailable", powerupCountNames[i]);
        }
    }

    if (g_bindings.powerupButtonSetText.address) {
        anyInstalled |= hook_method(
            g_bindings.powerupButtonSetText,
            reinterpret_cast<void*>(hook_PowerupButton_SetText),
            reinterpret_cast<void**>(&orig_PowerupButton_SetText),
            "PowerupButton.SetText");
    } else {
        LOGE("PowerupButton.SetText binding unavailable; power-up counts may remain visible");
    }
    LOGI("Hook installation %s", anyInstalled ? "started" : "failed");
    return anyInstalled;
}

static void* hack_thread(void*) {
    uintptr_t il2cppBase = 0;
    while ((il2cppBase = get_lib_base("libil2cpp.so")) == 0) {
        sleep(1);
    }
    LOGI("libil2cpp.so loaded at 0x%lx", static_cast<unsigned long>(il2cppBase));

    if (!load_runtime_api()) return nullptr;
    Il2CppDomain* domain = nullptr;
    for (int attempt = 0; attempt < 120 && !(domain = g_bindings.api.domainGet()); ++attempt) {
        sleep(1);
    }
    if (!domain) {
        LOGE("IL2CPP domain did not become available");
        return nullptr;
    }
    LOGI("IL2CPP domain ready");
    g_bindings.api.threadAttach(domain);

    for (int attempt = 0; attempt < 120 &&
                            !(g_bindings.gameImage = find_game_image());
         ++attempt) {
        if (attempt == 0) {
            LOGI("Waiting for the image containing ConstructionUI");
            log_available_images();
        }
        sleep(1);
    }
    if (!g_bindings.gameImage) {
        LOGE("No IL2CPP image containing ConstructionUI became available");
        return nullptr;
    }
    LOGI("Found game image containing ConstructionUI");
    if (!cache_images()) {
        LOGE("Could not enumerate IL2CPP assemblies");
        return nullptr;
    }
    LOGI("Cached %zu IL2CPP images", g_bindings.imageCount);
    if (!resolve_bindings()) return nullptr;
    if (!install_hooks()) LOGE("No native hooks were installed");
    return nullptr;
}

__attribute__((constructor))
void lib_main() {
    pthread_t thread;
    int result = pthread_create(&thread, nullptr, hack_thread, nullptr);
    if (result != 0) {
        LOGE("pthread_create failed (%d)", result);
        return;
    }
    pthread_detach(thread);
    LOGI("Initialization thread started");
}
