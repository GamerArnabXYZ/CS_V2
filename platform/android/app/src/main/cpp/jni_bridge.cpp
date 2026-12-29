#ifndef __EMSCRIPTEN__
#include <jni.h>
#include <android/log.h>
#include <mutex>
#include <vector>
#endif

#include "engine/core/Engine.hpp"

// ─── Android ─────────────────────────────────────────────────────
#ifndef __EMSCRIPTEN__
static Engine* gEngine = nullptr;
static std::mutex gEngineMutex;

extern "C" {

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_surfaceCreated(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (!gEngine) gEngine = new Engine();
    gEngine->surfaceCreated();
}

JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_loadPlayerModel(JNIEnv* env, jobject, jbyteArray data) {
    if (!data) return JNI_FALSE;
    const jsize length = env->GetArrayLength(data);
    if (length <= 0) return JNI_FALSE;
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return JNI_FALSE;
    std::lock_guard<std::mutex> lock(gEngineMutex);
    char error[256] = {};
    bool loaded = gEngine && gEngine->loadPlayerModel(bytes, (std::size_t)length, error, sizeof(error));
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (!loaded) __android_log_print(ANDROID_LOG_WARN, "CraftSprint", "Player GLB load failed: %s", error);
    return loaded ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_loadPlayerSkinTextureOnGlThread(JNIEnv* env, jobject, jbyteArray data) {
    if (!data) return JNI_FALSE;
    const jsize length = env->GetArrayLength(data);
    if (length <= 0) return JNI_FALSE;
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return JNI_FALSE;
    std::lock_guard<std::mutex> lock(gEngineMutex);
    char error[256] = {};
    bool loaded = gEngine && gEngine->setPlayerSkinTexture(
        reinterpret_cast<const unsigned char*>(bytes), (std::size_t)length, error, sizeof(error));
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (!loaded) __android_log_print(ANDROID_LOG_WARN, "CraftSprint", "External player skin load failed: %s", error);
    return loaded ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_resize(JNIEnv*, jobject, jint w, jint h) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->resize(w, h);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_step(JNIEnv*, jobject, jfloat dt) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) { gEngine->update(dt); gEngine->render(); }
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_handleSwipe(JNIEnv*, jobject, jfloat dx, jfloat dy) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) InputManager::instance().handleSwipe(dx, dy);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_triggerSneak(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) InputManager::instance().triggerSneak();
}

JNIEXPORT jintArray JNICALL
Java_io_craftsprint_GameActivity_getUiState(JNIEnv* env, jobject) {
    jint values[4] = {0, 0, 1, 0};
    {
        std::lock_guard<std::mutex> lock(gEngineMutex);
        if (gEngine) {
            values[0] = (jint)gEngine->score;
            values[1] = (jint)gEngine->getDistance();
            values[2] = (jint)gEngine->comboBonus;
            values[3] = gEngine->isGameOver ? 1 : 0;
        }
    }

    jintArray result = env->NewIntArray(4);
    if (result != nullptr) env->SetIntArrayRegion(result, 0, 4, values);
    return result;
}

JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getScore(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? gEngine->score : 0;
}

JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getDistance(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? (jint)gEngine->getDistance() : 0;
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setHighScore(JNIEnv*, jobject, jint s) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setHighScore(s);
}

JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getHighScore(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? gEngine->highScore : 0;
}

JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getComboBonus(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? gEngine->comboBonus : 1;
}

JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_isGameOver(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? (jboolean)gEngine->isGameOver : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_stopGame(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->stopGame();
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_restartGame(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->restartGame();
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setGraphicsQuality(JNIEnv*, jobject, jint quality) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setGraphicsQuality((int)quality);
}


#if defined(CRAFTSPRINT_DEBUG_LAB)
JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_debugVersionTap(JNIEnv*, jobject, jlong timestampMs) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return (gEngine && gEngine->debugVersionTap(static_cast<std::uint64_t>(timestampMs)))
        ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setDebugLabEnabled(JNIEnv*, jobject, jboolean enabled) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setDebugLabEnabled(enabled == JNI_TRUE);
}

JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getDebugLabStatus(JNIEnv*, jobject, jint lab) {
    if (lab < 0 || lab >= static_cast<jint>(DebugManager::LAB_COUNT))
        return static_cast<jint>(DebugLabStatus::NOT_READY);
    return static_cast<jint>(DebugManager::labInfoAt(static_cast<std::size_t>(lab)).status);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_adjustDebugCamera(JNIEnv*, jobject, jfloat yawDelta, jfloat pitchDelta, jfloat zoomDelta) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->adjustDebugCamera(yawDelta, pitchDelta, zoomDelta);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_moveDebugCamera(JNIEnv*, jobject, jfloat rightDelta, jfloat forwardDelta) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->moveDebugCamera(rightDelta, forwardDelta);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_moveWorldDebugPlayer(JNIEnv*, jobject, jfloat rightAxis,
                                                       jfloat forwardAxis, jfloat deltaSeconds) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->moveWorldDebugPlayer(rightAxis, forwardAxis, deltaSeconds);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setWorldDebugModes(JNIEnv*, jobject, jboolean fly, jboolean sneak, jboolean sprint) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) {
        gEngine->setWorldDebugFly(fly == JNI_TRUE);
        gEngine->setWorldDebugSneak(sneak == JNI_TRUE);
        gEngine->setWorldDebugSprint(sprint == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setWorldDebugVerticalInput(JNIEnv*, jobject, jfloat axis) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setWorldDebugVerticalInput(axis);
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_jumpWorldDebugPlayer(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->jumpWorldDebugPlayer();
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setDebugPlayerMode(JNIEnv*, jobject, jint mode) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine && mode >= 0 && mode <= 2) gEngine->setDebugPlayerMode(static_cast<std::uint8_t>(mode));
}
JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setDebugPlayerSneak(JNIEnv*, jobject, jboolean enabled) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setDebugPlayerSneak(enabled == JNI_TRUE);
}
JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_setDebugPlayerSlide(JNIEnv*, jobject, jboolean enabled) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setDebugPlayerSlide(enabled == JNI_TRUE);
}
JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_jumpDebugPlayer(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->jumpDebugPlayer();
}

JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_isVoxelDebugSceneReady(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return (gEngine && gEngine->isVoxelDebugSceneReady()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jfloat JNICALL
Java_io_craftsprint_GameActivity_getDebugFrameTimeMs(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? gEngine->debugManager().stats().frameTimeMs : 0.0f;
}

JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_isDebugLabEnabled(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return (gEngine && gEngine->isDebugLabEnabled()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_selectDebugLab(JNIEnv*, jobject, jint lab) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return (gEngine && lab >= 0 && lab < static_cast<jint>(DebugManager::LAB_COUNT) &&
            gEngine->selectDebugLab(static_cast<std::uint8_t>(lab))) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jfloat JNICALL
Java_io_craftsprint_GameActivity_getDebugFps(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? gEngine->debugManager().stats().fps : 0.0f;
}
JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getDebugActiveChunks(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? static_cast<jint>(gEngine->debugManager().stats().activeChunks) : 0;
}
JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getDebugVisibleFaces(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? static_cast<jint>(gEngine->debugManager().stats().visibleFaces) : 0;
}
JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getDebugDrawCalls(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? static_cast<jint>(gEngine->debugManager().stats().drawCalls) : 0;
}
JNIEXPORT jint JNICALL
Java_io_craftsprint_GameActivity_getDebugMemoryKb(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    return gEngine ? static_cast<jint>(gEngine->debugManager().stats().memoryEstimateKb) : 0;
}
JNIEXPORT jboolean JNICALL
Java_io_craftsprint_GameActivity_loadBlockTexture(JNIEnv* env, jobject, jint textureId, jbyteArray data) {
    if (!data || textureId <= 0 || textureId >= static_cast<jint>(BlockTextureId::COUNT)) return JNI_FALSE;
    const jsize length = env->GetArrayLength(data);
    if (length <= 0) return JNI_FALSE;
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return JNI_FALSE;
    std::lock_guard<std::mutex> lock(gEngineMutex);
    char error[256] = {};
    const bool loaded = gEngine && gEngine->loadBlockTexture(
        static_cast<BlockTextureId>(textureId),
        reinterpret_cast<const unsigned char*>(bytes), static_cast<std::size_t>(length),
        error, sizeof(error));
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (!loaded) __android_log_print(ANDROID_LOG_WARN, "CraftSprint", "Block texture load failed: %s", error);
    return loaded ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_io_craftsprint_GameActivity_finishBlockTextureLoading(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->finalizeBlockTextureLoading();
}

#endif // CRAFTSPRINT_DEBUG_LAB

} // extern "C"
#endif // !__EMSCRIPTEN__

// ─── Web / Emscripten ────────────────────────────────────────────
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#include <GLES2/gl2.h>
#include <cstdio>
#include <vector>

static Engine* emEngine     = nullptr;
static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE webglCtx = 0;
static double  lastTime     = 0;
static int     lastScore    = -1;
static bool    lastGameOver = false;
static int     lastCombo    = 1;
static int     canvasPixelW = 1;
static int     canvasPixelH = 1;
static bool    loopStarted  = false;
static bool    loopPaused   = false;
static bool    contextCallbacksRegistered = false;

// Keep the WebGL drawing buffer and engine projection in sync with viewport changes.
static void update_canvas_size() {
    int sw = EM_ASM_INT({ return Math.max(1, window.innerWidth | 0); });
    int sh = EM_ASM_INT({ return Math.max(1, window.innerHeight | 0); });
    double dpr = EM_ASM_DOUBLE({
        return Math.min(Math.max(window.devicePixelRatio || 1.0, 1.0), 1.5);
    });

    canvasPixelW = (int)(sw * dpr);
    canvasPixelH = (int)(sh * dpr);

    EM_ASM_({
        var c = document.getElementById('canvas');
        if (!c) return;
        c.style.position = 'fixed';
        c.style.top = '0';
        c.style.left = '0';
        c.style.display = 'block';
        c.style.width = $0 + 'px';
        c.style.height = $1 + 'px';
    }, sw, sh);

    emscripten_set_canvas_element_size("#canvas", canvasPixelW, canvasPixelH);
}

static EM_BOOL on_webgl_context_lost(int, const void*, void*) {
    // Stop issuing GL commands while the browser has invalidated the context.
    if (loopStarted && !loopPaused) {
        emscripten_pause_main_loop();
        loopPaused = true;
    }
    // Prevent the default handler so the browser is allowed to restore this context.
    return EM_TRUE;
}

static EM_BOOL on_webgl_context_restored(int, const void*, void*) {
    if (!emEngine || webglCtx <= 0) return EM_TRUE;
    if (emscripten_webgl_make_context_current(webglCtx) != EMSCRIPTEN_RESULT_SUCCESS)
        return EM_TRUE;

    // All GL object handles from the lost context are invalid; rebuild them.
    update_canvas_size();
    emEngine->surfaceCreated();
    emEngine->resize(canvasPixelW, canvasPixelH);
    lastTime = emscripten_get_now();

    // A restored context must remain paused if its page is still backgrounded.
    if (loopStarted && loopPaused && !EM_ASM_INT({ return document.hidden ? 1 : 0; })) {
        loopPaused = false;
        emscripten_resume_main_loop();
    }
    return EM_TRUE;
}

static void register_webgl_context_callbacks() {
    if (contextCallbacksRegistered) return;
    EMSCRIPTEN_RESULT lost = emscripten_set_webglcontextlost_callback(
        "#canvas", nullptr, EM_FALSE, on_webgl_context_lost);
    EMSCRIPTEN_RESULT restored = emscripten_set_webglcontextrestored_callback(
        "#canvas", nullptr, EM_FALSE, on_webgl_context_restored);
    contextCallbacksRegistered = (lost == EMSCRIPTEN_RESULT_SUCCESS &&
                                  restored == EMSCRIPTEN_RESULT_SUCCESS);
}

#if defined(CRAFTSPRINT_DEBUG_LAB)
static void load_embedded_block_textures() {
    const char* paths[] = {
        "/assets/blocks/textures/grass.png",
        "/assets/blocks/textures/grass_side.png",
        "/assets/blocks/textures/dirt.png",
        "/assets/blocks/textures/stone.png",
        "/assets/blocks/textures/log_oak.png",
        "/assets/blocks/textures/log_oak_top.png",
        "/assets/blocks/textures/tnt_side.png",
        "/assets/blocks/textures/tnt_top.png",
        "/assets/blocks/textures/leaves_oak_opaque.png",
        "/assets/blocks/textures/log_birch.png",
        "/assets/blocks/textures/log_birch_top.png",
        "/assets/blocks/textures/leaves_birch_opaque.png",
        "/assets/blocks/textures/gravel.png",
        "/assets/blocks/textures/sand.png",
        "/assets/blocks/textures/water_still.png",
        "/assets/blocks/textures/water_flow.png",
        "/assets/blocks/textures/water_still_grey.png",
        "/assets/blocks/textures/water_flow_grey.png",
        "/assets/blocks/textures/cobblestone.png",
        "/assets/blocks/textures/stone_granite.png",
        "/assets/blocks/textures/stone_andesite.png",
        "/assets/blocks/textures/stone_diorite.png",
        "/assets/blocks/textures/deepslate.png",
        "/assets/blocks/textures/tuff.png",
        "/assets/blocks/textures/calcite.png",
        "/assets/blocks/textures/sandstone_top.png",
        "/assets/blocks/textures/sandstone_normal.png",
        "/assets/blocks/textures/sandstone_bottom.png",
        "/assets/blocks/textures/snow.png",
        "/assets/blocks/textures/ice.png",
        "/assets/blocks/textures/coal_ore.png",
        "/assets/blocks/textures/iron_ore.png",
        "/assets/blocks/textures/gold_ore.png",
        "/assets/blocks/textures/diamond_ore.png",
        "/assets/blocks/textures/moss_block.png",
        "/assets/blocks/textures/clay.png",
        "/assets/blocks/textures/rail_normal.png",
        "/assets/blocks/textures/rail_golden.png",
        "/assets/blocks/textures/rail_detector.png"
    };
    const unsigned int textureIds[] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,
        19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39};
    for (std::size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        FILE* file = std::fopen(paths[i], "rb");
        if (!file) {
            std::fprintf(stderr, "CraftSprint: missing Debug block texture %s\\n", paths[i]);
            continue;
        }
        std::fseek(file, 0, SEEK_END);
        long length = std::ftell(file);
        std::rewind(file);
        if (length <= 0 || length > 1024 * 1024) {
            std::fclose(file);
            continue;
        }
        std::vector<unsigned char> bytes(static_cast<std::size_t>(length));
        const bool readOk = std::fread(bytes.data(), 1, bytes.size(), file) == bytes.size();
        std::fclose(file);
        if (!readOk) continue;
        char error[256] = {};
        if (!emEngine->loadBlockTexture(static_cast<BlockTextureId>(textureIds[i]),
                bytes.data(), bytes.size(), error, sizeof(error))) {
            std::fprintf(stderr, "CraftSprint: block texture load failed (%s): %s\\n",
                         paths[i], error);
        }
    }
    emEngine->finalizeBlockTextureLoading();
}
#endif

static void main_loop() {
    if (!emEngine) return;

    double now = emscripten_get_now();
    float dt   = (float)((now - lastTime) / 1000.0);
    lastTime   = now;
    if (dt > 0.1f) dt = 1.0f / 60.0f;

    emEngine->update(dt);
    emEngine->render();

    bool changed = (emEngine->score     != lastScore)    ||
                   (emEngine->isGameOver != lastGameOver) ||
                   (emEngine->comboBonus != lastCombo);
    if (changed) {
        lastScore    = emEngine->score;
        lastGameOver = emEngine->isGameOver;
        lastCombo    = emEngine->comboBonus;
        EM_ASM_({
            if (typeof updateUI === 'function')
                updateUI($0, $1, $2, $3, $4);
        }, emEngine->score,
           (int)emEngine->isGameOver,
           emEngine->comboBonus,
           emEngine->highScore,
           (int)emEngine->getDistance());
    }
}

extern "C" {

EMSCRIPTEN_KEEPALIVE void stop_game()    { if (emEngine) emEngine->stopGame();    }
EMSCRIPTEN_KEEPALIVE void restart_game() { if (emEngine) emEngine->restartGame(); }
EMSCRIPTEN_KEEPALIVE int  get_distance() { return emEngine ? (int)emEngine->getDistance() : 0; }
EMSCRIPTEN_KEEPALIVE void set_high_score(int s) { if (emEngine) emEngine->setHighScore(s); }
EMSCRIPTEN_KEEPALIVE void set_graphics_quality(int quality) {
    if (emEngine) emEngine->setGraphicsQuality(quality);
}

EMSCRIPTEN_KEEPALIVE int set_player_skin(const unsigned char* bytes, int length) {
    if (!emEngine || !bytes || length <= 0) return 0;
    char error[256] = {};
    const bool loaded = emEngine->setPlayerSkinTexture(bytes, (std::size_t)length, error, sizeof(error));
    if (!loaded) std::fprintf(stderr, "CraftSprint: external player skin load failed: %s\n", error);
    return loaded ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE void start_game() {
    lastTime = emscripten_get_now();
    update_canvas_size();

    if (webglCtx <= 0) {
        EmscriptenWebGLContextAttributes attrs;
        emscripten_webgl_init_context_attributes(&attrs);
        attrs.majorVersion    = 1;
        attrs.minorVersion    = 0;
        attrs.alpha           = 0;
        attrs.depth           = 1;
        attrs.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
        webglCtx = emscripten_webgl_create_context("#canvas", &attrs);
    }
    if (webglCtx > 0) {
        emscripten_webgl_make_context_current(webglCtx);
        register_webgl_context_callbacks();
    }

    if (!emEngine) emEngine = new Engine();
    emEngine->init(canvasPixelW, canvasPixelH);
#if defined(CRAFTSPRINT_DEBUG_LAB)
    load_embedded_block_textures();
#endif
    // The GLB is embedded by Emscripten so the web build needs no extra network request.
    FILE* modelFile = std::fopen("/assets/player/arnix/model.glb", "rb");
    if (modelFile) {
        std::fseek(modelFile, 0, SEEK_END);
        long modelSize = std::ftell(modelFile);
        std::rewind(modelFile);
        if (modelSize > 0 && modelSize <= 16 * 1024 * 1024) {
            std::vector<unsigned char> modelBytes((std::size_t)modelSize);
            if (std::fread(modelBytes.data(), 1, modelBytes.size(), modelFile) == modelBytes.size()) {
                char error[256] = {};
                if (!emEngine->loadPlayerModel(modelBytes.data(), modelBytes.size(), error, sizeof(error)))
                    std::fprintf(stderr, "CraftSprint: Web player GLB load failed: %s\\n", error);
            }
        }
        std::fclose(modelFile);
    }

    if (!loopStarted) {
        // Return to C++ so we can safely pause immediately if startup happened in a hidden tab.
        emscripten_set_main_loop(main_loop, 0, 0);
        loopStarted = true;
        if (EM_ASM_INT({ return document.hidden ? 1 : 0; })) {
            emscripten_pause_main_loop();
            loopPaused = true;
        }
    }
}

EMSCRIPTEN_KEEPALIVE void resize_game() {
    if (!emEngine || webglCtx <= 0) return;
    if (emscripten_webgl_make_context_current(webglCtx) != EMSCRIPTEN_RESULT_SUCCESS) return;
    update_canvas_size();
    emEngine->resize(canvasPixelW, canvasPixelH);
}

EMSCRIPTEN_KEEPALIVE void pause_game_loop() {
    if (loopStarted && !loopPaused) {
        emscripten_pause_main_loop();
        loopPaused = true;
    }
}

EMSCRIPTEN_KEEPALIVE void resume_game_loop() {
    if (loopStarted && loopPaused) {
        lastTime = emscripten_get_now();
        loopPaused = false;
        emscripten_resume_main_loop();
    }
}


EMSCRIPTEN_KEEPALIVE int debug_build_enabled() {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    return 1;
#else
    return 0;
#endif
}
EMSCRIPTEN_KEEPALIVE int debug_version_tap(double timestampMs) {
    return emEngine && emEngine->debugVersionTap(static_cast<std::uint64_t>(timestampMs)) ? 1 : 0;
}
EMSCRIPTEN_KEEPALIVE void debug_set_enabled(int enabled) { if (emEngine) emEngine->setDebugLabEnabled(enabled != 0); }
EMSCRIPTEN_KEEPALIVE int debug_is_enabled() {
    return emEngine && emEngine->isDebugLabEnabled() ? 1 : 0;
}
EMSCRIPTEN_KEEPALIVE int debug_select_lab(int lab) {
    return emEngine && lab >= 0 && lab < static_cast<int>(DebugManager::LAB_COUNT) &&
        emEngine->selectDebugLab(static_cast<std::uint8_t>(lab)) ? 1 : 0;
}
EMSCRIPTEN_KEEPALIVE int debug_get_selected_lab() {
    return emEngine ? static_cast<int>(emEngine->debugManager().selectedLab()) : 0;
}
EMSCRIPTEN_KEEPALIVE int debug_get_lab_status(int lab) {
    if (!emEngine || lab < 0 || lab >= static_cast<int>(DebugManager::LAB_COUNT))
        return static_cast<int>(DebugLabStatus::NOT_READY);
    return static_cast<int>(DebugManager::labInfoAt(static_cast<std::size_t>(lab)).status);
}
EMSCRIPTEN_KEEPALIVE void debug_camera_adjust(float yawDelta, float pitchDelta, float zoomDelta) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->adjustDebugCamera(yawDelta, pitchDelta, zoomDelta);
#else
    (void)yawDelta;
    (void)pitchDelta;
    (void)zoomDelta;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_camera_move(float rightDelta, float forwardDelta) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->moveDebugCamera(rightDelta, forwardDelta);
#else
    (void)rightDelta;
    (void)forwardDelta;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_world_player_move(float rightAxis, float forwardAxis, float deltaSeconds) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->moveWorldDebugPlayer(rightAxis, forwardAxis, deltaSeconds);
#else
    (void)rightAxis;
    (void)forwardAxis;
    (void)deltaSeconds;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_world_player_modes(int flyEnabled, int sneakEnabled, int sprintEnabled) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) {
        emEngine->setWorldDebugFly(flyEnabled != 0);
        emEngine->setWorldDebugSneak(sneakEnabled != 0);
        emEngine->setWorldDebugSprint(sprintEnabled != 0);
    }
#else
    (void)flyEnabled;
    (void)sneakEnabled;
    (void)sprintEnabled;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_world_player_vertical(float axis) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->setWorldDebugVerticalInput(axis);
#else
    (void)axis;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_world_player_jump() {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->jumpWorldDebugPlayer();
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_player_mode(int mode) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine && mode >= 0 && mode <= 2) emEngine->setDebugPlayerMode(static_cast<std::uint8_t>(mode));
#else
    (void)mode;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_player_sneak(int enabled) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->setDebugPlayerSneak(enabled != 0);
#else
    (void)enabled;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_player_slide(int enabled) {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->setDebugPlayerSlide(enabled != 0);
#else
    (void)enabled;
#endif
}
EMSCRIPTEN_KEEPALIVE void debug_player_jump() {
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (emEngine) emEngine->jumpDebugPlayer();
#endif
}
EMSCRIPTEN_KEEPALIVE float debug_get_fps() {
    return emEngine ? emEngine->debugManager().stats().fps : 0.0f;
}
EMSCRIPTEN_KEEPALIVE float debug_get_frame_time_ms() {
    return emEngine ? emEngine->debugManager().stats().frameTimeMs : 0.0f;
}
EMSCRIPTEN_KEEPALIVE int debug_get_active_chunks() {
    return emEngine ? static_cast<int>(emEngine->debugManager().stats().activeChunks) : 0;
}
EMSCRIPTEN_KEEPALIVE int debug_get_visible_faces() {
    return emEngine ? static_cast<int>(emEngine->debugManager().stats().visibleFaces) : 0;
}
EMSCRIPTEN_KEEPALIVE int debug_get_draw_calls() {
    return emEngine ? static_cast<int>(emEngine->debugManager().stats().drawCalls) : 0;
}
EMSCRIPTEN_KEEPALIVE int debug_get_memory_kb() {
    return emEngine ? static_cast<int>(emEngine->debugManager().stats().memoryEstimateKb) : 0;
}

EMSCRIPTEN_KEEPALIVE void handle_swipe(float dx, float dy) {
    InputManager::instance().handleSwipe(dx, dy);
}

EMSCRIPTEN_KEEPALIVE void trigger_sneak() {
    InputManager::instance().triggerSneak();
}

} // extern "C"
#endif // __EMSCRIPTEN__
