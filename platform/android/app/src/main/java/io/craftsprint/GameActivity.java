package io.craftsprint;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.GradientDrawable;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.os.Handler;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.ScrollView;
import java.io.InputStream;
import java.io.ByteArrayOutputStream;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class GameActivity extends Activity {

    static { System.loadLibrary("craftsprint"); }

    private native void    surfaceCreated();
    private native boolean loadPlayerModel(byte[] data);
    // Invoke on the GL thread after model load; PNG dimensions must match its UV skin.
    private native boolean loadPlayerSkinTextureOnGlThread(byte[] data);
    private native boolean loadBlockTexture(int textureId, byte[] data);
    private native void finishBlockTextureLoading();

    // Queue texture upload on GLSurfaceView's GL thread; callers can invoke this from the UI thread.
    public void applyPlayerSkinTexture(final byte[] data) {
        if (data == null || glView == null) return;
        glView.queueEvent(new Runnable() {
            @Override public void run() { loadPlayerSkinTextureOnGlThread(data); }
        });
    }
    private native void    resize(int w, int h);
    private native void    step(float dt);
    private native void    handleSwipe(float dx, float dy);
    private native void    triggerSneak();
    private native int[]   getUiState();
    private native void    setHighScore(int s);
    private native int     getHighScore();
    private native void    stopGame();
    private native void    restartGame();
    private native void    setGraphicsQuality(int quality);
    private native void    setDebugLabEnabled(boolean enabled);
    private native boolean selectDebugLab(int lab);
    private native void adjustDebugCamera(float yawDelta, float pitchDelta, float zoomDelta);
    private native void moveDebugCamera(float rightDelta, float forwardDelta);
    private native void moveWorldDebugPlayer(float rightAxis, float forwardAxis, float deltaSeconds);
    private native void setWorldDebugModes(boolean fly, boolean sneak, boolean sprint);
    private native void setWorldDebugVerticalInput(float axis);
    private native void jumpWorldDebugPlayer();
    private native void setDebugPlayerMode(int mode);
    private native void setDebugPlayerSneak(boolean enabled);
    private native void setDebugPlayerSlide(boolean enabled);
    private native void jumpDebugPlayer();
    private native boolean isVoxelDebugSceneReady();
    private native int     getDebugLabStatus(int lab);
    private native float   getDebugFps();
    private native float   getDebugFrameTimeMs();
    private native int     getDebugActiveChunks();
    private native int     getDebugVisibleFaces();
    private native int     getDebugDrawCalls();
    private native int     getDebugMemoryKb();

    // Views
    private GLSurfaceView glView;
    private TextView      scoreTv, comboTv, biomeTv, diedTv;
    private View          distBarFill;
    private FrameLayout   gameOverLayout;
    private TextView      finalScoreTv, highScoreTv, deathMsgTv;
    private FrameLayout   debugPanel;
    private TextView      debugInfoTv, debugSelectionTv, debugHintTv, debugCompactTv;
    private DebugJoystick debugJoystick;
    private LinearLayout worldDebugControls;
    private LinearLayout playerDebugControls;
    private Button playerSneakButton;
    private boolean playerDebugSneakEnabled = false;
    private long lastPlayerTapMs = 0L;
    private final Handler playerGestureHandler = new Handler();
    private Runnable pendingPlayerTap;
    private boolean worldDebugFlyEnabled = false;
    private boolean worldDebugSneakEnabled = false;
    private boolean worldDebugSprintEnabled = false;
    private boolean       debugDetailsExpanded = false;
    private String        debugSelectedLabName = "VOXEL";
    private boolean       debugLaunch = false;
    private boolean       debugTexturesLoaded = false;
    private int           selectedDebugLab = 0;
    private boolean       lastDebugSceneReady = false;
    private boolean       debugSceneStatusInitialized = false;

    // State
    private float   startX, startY;
    private int     activePointerId = MotionEvent.INVALID_POINTER_ID;
    private boolean trackingTouch = false;
    // Reset frame timing across Activity pauses so background time is never simulated.
    private volatile boolean resetFrameClock = true;
    private boolean lastGameOver = false;
    private int     lastBiome   = -1;
    private int     lastScore   = -1;
    private int     lastCombo   = -1;
    private int     lastDist    = -1;

    private Typeface mcFont;
    private Bitmap   btnBmp;

    private static final String[] DEATH_MSGS = {
        "Steve was blown up by TNT",
        "Steve tried to swim in lava",
        "Steve fell from a high place",
        "Steve was slain by a Creeper",
        "Steve burned to a crisp"
    };
    private static final String[] BIOME_EMOJIS = {
        "🌿 Plains", "🌵 Desert", "🔥 Nether", "❄ Snowy"
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // Full screen, keep screen on
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN |
                             WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        try {
            mcFont = Typeface.createFromAsset(getAssets(), "fonts/Minecraft.ttf");
            InputStream bi = getAssets().open("button_bg.png");
            btnBmp = BitmapFactory.decodeStream(bi);
        } catch (Exception e) { mcFont = Typeface.DEFAULT_BOLD; }

        debugLaunch = BuildConfig.DEBUG && getIntent().getBooleanExtra("craftsprint_debug_lab", false);

        FrameLayout root = new FrameLayout(this);
        root.setLayoutParams(new ViewGroup.LayoutParams(-1, -1));

        // ── GL Surface — MATCH_PARENT ──────────────────────────
        glView = new GLSurfaceView(this);
        glView.setEGLContextClientVersion(2);
        glView.setRenderer(new GLSurfaceView.Renderer() {
            private long lastNs = System.nanoTime();
            private long lastUiSyncNs = 0L;
            private boolean freshRunStarted = false;
            public void onSurfaceCreated(GL10 gl, EGLConfig cfg) {
                surfaceCreated();
                // The Debug APK also uses the shared PNG atlas for gameplay terrain,
                // even when the hidden Debug Lab HUD was not explicitly opened.
                if (BuildConfig.DEBUG && !debugTexturesLoaded)
                    debugTexturesLoaded = loadBundledBlockTextures();
                if (debugLaunch) setDebugLabEnabled(true);
                loadBundledPlayerModel();
                SharedPreferences prefs = getSharedPreferences("craftsprint", Context.MODE_PRIVATE);
                setGraphicsQuality(prefs.getInt("gfx-quality", 3));
                lastNs = System.nanoTime();
                resetFrameClock = true;
                lastUiSyncNs = 0L;
            }
            public void onSurfaceChanged(GL10 gl, int w, int h) {
                resize(w, h);
                if (!freshRunStarted) {
                    restartGame();
                    freshRunStarted = true;
                }
            }
            public void onDrawFrame(GL10 gl) {
                long now = System.nanoTime();
                if (resetFrameClock) {
                    lastNs = now;
                    resetFrameClock = false;
                }
                float dt = (now - lastNs) / 1_000_000_000f;
                if (dt > 0.1f) dt = 1f / 60f;
                lastNs = now;
                step(dt);
                // HUD values do not need 60 updates per second; cap UI sync at 10 Hz.
                if (now - lastUiSyncNs >= 100_000_000L) {
                    lastUiSyncNs = now;
                    runOnUiThread(GameActivity.this::syncUI);
                }
            }
        });
        root.addView(glView, new FrameLayout.LayoutParams(-1, -1)); // MATCH_PARENT both

        // ── HUD top ────────────────────────────────────────────
        LinearLayout hudTop = new LinearLayout(this);
        hudTop.setOrientation(LinearLayout.HORIZONTAL);
        hudTop.setPadding(dp(12), dp(12), dp(12), 0);
        hudTop.setGravity(Gravity.CENTER_VERTICAL);

        scoreTv = makePillTv("Score: 0", 16, Color.WHITE);
        biomeTv = makePillTv("🌿 Plains", 11, Color.parseColor("#55ffff"));
        comboTv = makePillTv("×1", 14, Color.YELLOW);
        comboTv.setVisibility(View.GONE);

        LinearLayout.LayoutParams scoreLP = new LinearLayout.LayoutParams(0, -2, 1f);
        hudTop.addView(scoreTv, scoreLP);
        hudTop.addView(biomeTv);
        hudTop.addView(comboTv);

        root.addView(hudTop, new FrameLayout.LayoutParams(-1, -2, Gravity.TOP));

        // ── Distance bar (bottom strip) ────────────────────────
        FrameLayout distBarWrap = new FrameLayout(this);
        distBarWrap.setBackgroundColor(Color.parseColor("#55000000"));
        distBarFill = new View(this);
        distBarFill.setBackgroundColor(Color.parseColor("#55ff55"));
        distBarWrap.addView(distBarFill,
            new FrameLayout.LayoutParams(0, -1));  // width set dynamically
        root.addView(distBarWrap,
            new FrameLayout.LayoutParams(-1, dp(5), Gravity.BOTTOM));

        // ── Death Screen ───────────────────────────────────────
        gameOverLayout = new FrameLayout(this);
        gameOverLayout.setBackgroundColor(Color.parseColor("#AA640000"));
        gameOverLayout.setVisibility(View.GONE);

        // YOU DIED
        diedTv = new TextView(this);
        diedTv.setText("YOU DIED!");
        diedTv.setTextSize(48); diedTv.setTextColor(Color.WHITE);
        diedTv.setTypeface(mcFont); diedTv.setGravity(Gravity.CENTER);
        diedTv.setShadowLayer(10, 5, 5, Color.BLACK);
        FrameLayout.LayoutParams dp1 = new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER);
        dp1.bottomMargin = dp(200);
        gameOverLayout.addView(diedTv, dp1);

        // Death cause
        deathMsgTv = new TextView(this);
        deathMsgTv.setTextSize(13); deathMsgTv.setTextColor(Color.LTGRAY);
        deathMsgTv.setTypeface(mcFont); deathMsgTv.setGravity(Gravity.CENTER);
        FrameLayout.LayoutParams dp2 = new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER);
        dp2.bottomMargin = dp(140);
        gameOverLayout.addView(deathMsgTv, dp2);

        // Final score
        finalScoreTv = new TextView(this);
        finalScoreTv.setTextSize(20); finalScoreTv.setTextColor(Color.parseColor("#ffffa0"));
        finalScoreTv.setTypeface(mcFont); finalScoreTv.setGravity(Gravity.CENTER);
        FrameLayout.LayoutParams dp3 = new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER);
        dp3.bottomMargin = dp(80);
        gameOverLayout.addView(finalScoreTv, dp3);

        // High score
        highScoreTv = new TextView(this);
        highScoreTv.setTextSize(14); highScoreTv.setTextColor(Color.parseColor("#55ff55"));
        highScoreTv.setTypeface(mcFont); highScoreTv.setGravity(Gravity.CENTER);
        FrameLayout.LayoutParams dp4 = new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER);
        dp4.bottomMargin = dp(30);
        gameOverLayout.addView(highScoreTv, dp4);

        // Buttons row — centered
        LinearLayout btnRow = new LinearLayout(this);
        btnRow.setOrientation(LinearLayout.HORIZONTAL);
        btnRow.setGravity(Gravity.CENTER);
        btnRow.setPadding(dp(8), 0, dp(8), 0);
        btnRow.addView(makeMcBtn("⚔ Respawn", dp(50), v -> {
            restartGame();
            gameOverLayout.setVisibility(View.GONE);
            lastGameOver = false;
            lastScore = -1;
            lastCombo = -1;
            lastDist = -1;
            lastBiome = -1;
            comboTv.setVisibility(View.GONE);
        }));
        btnRow.addView(makeMcBtn("🏠 Title", dp(50), v -> {
            stopGame();
            finish();
        }));
        FrameLayout.LayoutParams brP = new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER);
        brP.topMargin = dp(80);
        gameOverLayout.addView(btnRow, brP);

        root.addView(gameOverLayout, new FrameLayout.LayoutParams(-1, -1));
        if (debugLaunch) buildDebugPanel(root);
        setContentView(root);
    }


    private void buildDebugPanel(FrameLayout root) {
        debugPanel = new FrameLayout(this);
        debugPanel.setClipChildren(false);
        debugPanel.setClipToPadding(false);
        debugPanel.setBackgroundColor(Color.TRANSPARENT);

        // Root order: GL view, gameplay HUD, distance bar, game-over overlay.
        for (int i = 1; i <= 3 && i < root.getChildCount(); i++)
            root.getChildAt(i).setVisibility(View.GONE);

        debugCompactTv = makePillTv("CRAFTSPRINT // DEBUG", 10, Color.YELLOW);
        debugCompactTv.setBackground(debugCardBackground(170));
        debugCompactTv.setPadding(dp(8), dp(5), dp(8), dp(5));
        FrameLayout.LayoutParams titleParams = new FrameLayout.LayoutParams(-2, -2, Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        titleParams.topMargin = dp(8);
        debugPanel.addView(debugCompactTv, titleParams);

        // Top-left: live performance telemetry.
        debugInfoTv = makePillTv("FPS: --\nFrame: -- ms\nDraw calls: --", 9, Color.WHITE);
        debugInfoTv.setBackground(debugCardBackground(178));
        FrameLayout.LayoutParams statsParams = new FrameLayout.LayoutParams(-2, -2, Gravity.TOP | Gravity.LEFT);
        statsParams.setMargins(dp(8), dp(8), 0, 0);
        debugPanel.addView(debugInfoTv, statsParams);

        // Top-right: scene picker, availability and close control.
        LinearLayout sceneCard = new LinearLayout(this);
        sceneCard.setOrientation(LinearLayout.VERTICAL);
        sceneCard.setPadding(dp(6), dp(6), dp(6), dp(6));
        sceneCard.setBackground(debugCardBackground(190));
        Button labPicker = makeDebugButton("VOXEL LAB  ▾", 9);
        sceneCard.addView(labPicker, new LinearLayout.LayoutParams(-1, dp(34)));
        debugSelectionTv = makePillTv("PARTIAL · scene active", 8, Color.YELLOW);
        debugSelectionTv.setBackgroundColor(Color.TRANSPARENT);
        debugSelectionTv.setPadding(dp(3), dp(4), dp(3), dp(2));
        sceneCard.addView(debugSelectionTv, new LinearLayout.LayoutParams(-1, -2));
        Button close = makeDebugButton("CLOSE HUD  ✕", 8);
        sceneCard.addView(close, new LinearLayout.LayoutParams(-1, dp(32)));
        FrameLayout.LayoutParams sceneParams = new FrameLayout.LayoutParams(dp(148), -2, Gravity.TOP | Gravity.RIGHT);
        sceneParams.setMargins(0, dp(8), dp(8), 0);
        debugPanel.addView(sceneCard, sceneParams);

        String[] names = {"Voxel Lab", "World Lab", "Nature Lab", "Render Lab",
            "Player Lab", "UI Lab", "Performance Lab", "Feature Sandbox"};
        String[] states = {"PARTIAL", "PARTIAL", "NOT READY", "PARTIAL",
            "PARTIAL", "PARTIAL", "PARTIAL", "NOT READY"};
        labPicker.setOnClickListener(v -> {
            android.widget.PopupMenu menu = new android.widget.PopupMenu(this, labPicker);
            for (int i = 0; i < names.length; i++)
                menu.getMenu().add(0, i, i, names[i] + " · " + states[i]);
            menu.setOnMenuItemClickListener(item -> {
                int lab = item.getItemId();
                if (!selectDebugLab(lab)) return false;
                selectedDebugLab = lab;
                if (lab != 1) setWorldDebugVerticalInput(0f);
                if (worldDebugControls != null)
                    worldDebugControls.setVisibility(lab == 1 ? View.VISIBLE : View.GONE);
                if (playerDebugControls != null)
                    playerDebugControls.setVisibility(lab == 4 ? View.VISIBLE : View.GONE);
                debugSelectedLabName = names[lab].replace(" Lab", "").toUpperCase(java.util.Locale.US);
                labPicker.setText(names[lab].toUpperCase(java.util.Locale.US) + "  ▾");
                debugSelectionTv.setText(states[lab] + (lab <= 1 || lab == 4 ? " · scene active" : " · placeholder"));
                debugHintTv.setText(lab == 1
                    ? "WORLD LAB\nJoystick: Move · Drag: Look\nJump · Fly · Sneak · Sprint"
                    : lab == 0
                        ? "VOXEL LAB\nChunks: " + getDebugActiveChunks() + "\nFaces: " + getDebugVisibleFaces() + "\nMesh: " + getDebugMemoryKb() + " KB"
                        : lab == 4
                            ? "PLAYER LAB\nTap / Swipe Up: Jump\nSwipe Down: Slide · Double Tap: Sneak\nDrag: Orbit · PNG: Change Skin"
                            : "WORLD\n" + names[lab].toUpperCase(java.util.Locale.US) + "\nNo visual test scene implemented yet.");
                if (debugJoystick != null)
                    debugJoystick.setVisibility(lab <= 1 ? View.VISIBLE : View.GONE);
                return true;
            });
            menu.show();
        });

        // Bottom-left: world/geometry counters.
        debugHintTv = makePillTv("WORLD\nChunks: --\nFaces: --\nMesh: -- KB", 9, Color.WHITE);
        debugHintTv.setBackground(debugCardBackground(178));
        FrameLayout.LayoutParams worldParams = new FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM | Gravity.LEFT);
        worldParams.setMargins(dp(8), 0, 0, dp(12));
        debugPanel.addView(debugHintTv, worldParams);

        // Bottom-right: touch-friendly camera zoom controls.
        LinearLayout cameraCard = new LinearLayout(this);
        cameraCard.setOrientation(LinearLayout.VERTICAL);
        cameraCard.setPadding(dp(5), dp(5), dp(5), dp(5));
        cameraCard.setBackground(debugCardBackground(190));
        TextView cameraLabel = makePillTv("CAMERA", 8, Color.YELLOW);
        cameraLabel.setBackgroundColor(Color.TRANSPARENT);
        cameraLabel.setPadding(dp(3), dp(2), dp(3), dp(3));
        cameraCard.addView(cameraLabel);
        Button zoomIn = makeDebugButton("+ ZOOM", 9);
        Button zoomOut = makeDebugButton("− ZOOM", 9);
        cameraCard.addView(zoomIn, new LinearLayout.LayoutParams(dp(92), dp(34)));
        cameraCard.addView(zoomOut, new LinearLayout.LayoutParams(dp(92), dp(34)));
        zoomIn.setOnClickListener(v -> { if (selectedDebugLab <= 1 || selectedDebugLab == 4) adjustDebugCamera(0f, 0f, -0.12f); });
        zoomOut.setOnClickListener(v -> { if (selectedDebugLab <= 1 || selectedDebugLab == 4) adjustDebugCamera(0f, 0f, 0.12f); });


        playerDebugControls = new LinearLayout(this);
        playerDebugControls.setOrientation(LinearLayout.VERTICAL);
        playerDebugControls.setPadding(dp(5), dp(5), dp(5), dp(5));
        playerDebugControls.setBackground(debugCardBackground(205));
        LinearLayout playerModes = new LinearLayout(this);
        Button idlePlayer = makeDebugButton("IDLE", 8);
        Button walkPlayer = makeDebugButton("WALK", 8);
        Button runPlayer = makeDebugButton("RUN", 8);
        playerModes.addView(idlePlayer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerModes.addView(walkPlayer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerModes.addView(runPlayer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerDebugControls.addView(playerModes);
        LinearLayout playerActions = new LinearLayout(this);
        Button sneakPlayer = makeDebugButton("SNEAK", 8);
        playerSneakButton = sneakPlayer;
        Button jumpPlayer = makeDebugButton("JUMP", 8);
        Button slidePlayer = makeDebugButton("SLIDE", 8);
        playerActions.addView(sneakPlayer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerActions.addView(jumpPlayer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerActions.addView(slidePlayer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerDebugControls.addView(playerActions);
        LinearLayout skinRow = new LinearLayout(this);
        Button customSkin = makeDebugButton("CUSTOM PNG", 8);
        Button skinArnix = makeDebugButton("ARNIX 90", 8);
        Button skinGamer = makeDebugButton("GAMER", 8);
        skinRow.addView(customSkin, new LinearLayout.LayoutParams(0, dp(32), 1.2f));
        skinRow.addView(skinArnix, new LinearLayout.LayoutParams(0, dp(32), 1f));
        skinRow.addView(skinGamer, new LinearLayout.LayoutParams(0, dp(32), 1f));
        playerDebugControls.addView(skinRow);
        playerDebugControls.setVisibility(View.GONE);
        FrameLayout.LayoutParams playerControlsParams = new FrameLayout.LayoutParams(-1, -2, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        playerControlsParams.setMargins(dp(8), 0, dp(8), dp(136));
        debugPanel.addView(playerDebugControls, playerControlsParams);
        idlePlayer.setOnClickListener(v -> { if (selectedDebugLab == 4) setDebugPlayerMode(0); });
        walkPlayer.setOnClickListener(v -> { if (selectedDebugLab == 4) setDebugPlayerMode(1); });
        runPlayer.setOnClickListener(v -> { if (selectedDebugLab == 4) setDebugPlayerMode(2); });
        sneakPlayer.setOnClickListener(v -> {
            if (selectedDebugLab != 4) return;
            playerDebugSneakEnabled = !playerDebugSneakEnabled;
            setDebugPlayerSneak(playerDebugSneakEnabled);
            sneakPlayer.setText(playerDebugSneakEnabled ? "SNEAK: ON" : "SNEAK");
        });
        jumpPlayer.setOnClickListener(v -> { if (selectedDebugLab == 4) jumpDebugPlayer(); });
        slidePlayer.setOnTouchListener((view, event) -> {
            if (selectedDebugLab != 4) return false;
            if (event.getAction() == MotionEvent.ACTION_DOWN) setDebugPlayerSlide(true);
            else if (event.getAction() == MotionEvent.ACTION_UP || event.getAction() == MotionEvent.ACTION_CANCEL)
                setDebugPlayerSlide(false);
            return true;
        });
        customSkin.setOnClickListener(v -> { if (selectedDebugLab == 4) openPlayerSkinPicker(); });
        skinArnix.setOnClickListener(v -> { if (selectedDebugLab == 4) loadBundledPlayerSkin("arnix90.png"); });
        skinGamer.setOnClickListener(v -> { if (selectedDebugLab == 4) loadBundledPlayerSkin("gamerarnabxyz.png"); });

        worldDebugControls = new LinearLayout(this);
        worldDebugControls.setOrientation(LinearLayout.VERTICAL);
        worldDebugControls.setPadding(dp(4), dp(4), dp(4), dp(4));
        worldDebugControls.setBackground(debugCardBackground(190));
        Button jumpButton = makeDebugButton("JUMP", 9);
        Button flyButton = makeDebugButton("FLY: OFF", 9);
        Button sneakButton = makeDebugButton("SNEAK: OFF", 9);
        Button sprintButton = makeDebugButton("SPRINT: OFF", 9);
        Button flyUpButton = makeDebugButton("FLY UP ▲", 9);
        Button flyDownButton = makeDebugButton("FLY DOWN ▼", 9);
        worldDebugControls.addView(jumpButton, new LinearLayout.LayoutParams(dp(100), dp(30)));
        worldDebugControls.addView(flyButton, new LinearLayout.LayoutParams(dp(100), dp(30)));
        worldDebugControls.addView(sneakButton, new LinearLayout.LayoutParams(dp(100), dp(30)));
        worldDebugControls.addView(sprintButton, new LinearLayout.LayoutParams(dp(100), dp(30)));
        worldDebugControls.addView(flyUpButton, new LinearLayout.LayoutParams(dp(100), dp(30)));
        worldDebugControls.addView(flyDownButton, new LinearLayout.LayoutParams(dp(100), dp(30)));
        worldDebugControls.setVisibility(View.GONE);
        FrameLayout.LayoutParams modeParams = new FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM | Gravity.LEFT);
        modeParams.setMargins(dp(8), 0, 0, dp(136));
        debugPanel.addView(worldDebugControls, modeParams);
        jumpButton.setOnClickListener(v -> { if (selectedDebugLab == 1) jumpWorldDebugPlayer(); });
        flyButton.setOnClickListener(v -> {
            if (selectedDebugLab != 1) return;
            worldDebugFlyEnabled = !worldDebugFlyEnabled;
            flyButton.setText(worldDebugFlyEnabled ? "FLY: ON" : "FLY: OFF");
            if (!worldDebugFlyEnabled) setWorldDebugVerticalInput(0f);
            setWorldDebugModes(worldDebugFlyEnabled, worldDebugSneakEnabled, worldDebugSprintEnabled);
        });
        sneakButton.setOnClickListener(v -> {
            if (selectedDebugLab != 1) return;
            worldDebugSneakEnabled = !worldDebugSneakEnabled;
            sneakButton.setText(worldDebugSneakEnabled ? "SNEAK: ON" : "SNEAK: OFF");
            setWorldDebugModes(worldDebugFlyEnabled, worldDebugSneakEnabled, worldDebugSprintEnabled);
        });
        sprintButton.setOnClickListener(v -> {
            if (selectedDebugLab != 1) return;
            worldDebugSprintEnabled = !worldDebugSprintEnabled;
            sprintButton.setText(worldDebugSprintEnabled ? "SPRINT: ON" : "SPRINT: OFF");
            setWorldDebugModes(worldDebugFlyEnabled, worldDebugSneakEnabled, worldDebugSprintEnabled);
        });
        View.OnTouchListener flyVerticalListener = (view, event) -> {
            if (selectedDebugLab != 1 || !worldDebugFlyEnabled) {
                setWorldDebugVerticalInput(0f);
                return true;
            }
            if (event.getAction() == MotionEvent.ACTION_DOWN) {
                setWorldDebugVerticalInput(view == flyUpButton ? 1f : -1f);
            } else if (event.getAction() == MotionEvent.ACTION_UP ||
                       event.getAction() == MotionEvent.ACTION_CANCEL) {
                setWorldDebugVerticalInput(0f);
            }
            return true;
        };
        flyUpButton.setOnTouchListener(flyVerticalListener);
        flyDownButton.setOnTouchListener(flyVerticalListener);
        FrameLayout.LayoutParams cameraParams = new FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM | Gravity.RIGHT);
        cameraParams.setMargins(0, 0, dp(8), dp(12));
        debugPanel.addView(cameraCard, cameraParams);

        // Directional camera/player movement joystick is shared by both voxel labs.
        debugJoystick = new DebugJoystick(this);
        FrameLayout.LayoutParams joystickParams = new FrameLayout.LayoutParams(
            dp(112), dp(112), Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        joystickParams.bottomMargin = dp(12);
        debugPanel.addView(debugJoystick, joystickParams);

        close.setOnClickListener(v -> {
            worldDebugFlyEnabled = false;
            worldDebugSneakEnabled = false;
            worldDebugSprintEnabled = false;
            setWorldDebugModes(false, false, false);
            setWorldDebugVerticalInput(0f);
            if (pendingPlayerTap != null) { playerGestureHandler.removeCallbacks(pendingPlayerTap); pendingPlayerTap = null; }
            setDebugPlayerSlide(false);
            setDebugLabEnabled(false);
            debugPanel.setVisibility(View.GONE);
            debugPanel.setOnTouchListener(null);
            debugLaunch = false;
            for (int i = 1; i <= 3 && i < root.getChildCount(); i++)
                root.getChildAt(i).setVisibility(View.VISIBLE);
        });

        root.addView(debugPanel, new FrameLayout.LayoutParams(-1, -1));
        installDebugPreviewTouchControls();
        refreshDebugHint();
    }

    private void installDebugPreviewTouchControls() {
        debugPanel.setOnTouchListener(new View.OnTouchListener() {
            private float lastX, lastY, touchStartX, touchStartY, lastPinchDistance;
            private boolean multiTouch;

            private float pointerDistance(MotionEvent event) {
                if (event.getPointerCount() < 2) return 0f;
                float dx = event.getX(0) - event.getX(1);
                float dy = event.getY(0) - event.getY(1);
                return (float) Math.sqrt(dx * dx + dy * dy);
            }

            @Override public boolean onTouch(View view, MotionEvent event) {
                int action = event.getActionMasked();
                if (action == MotionEvent.ACTION_DOWN) {
                    lastX = event.getX();
                    lastY = event.getY();
                    touchStartX = lastX;
                    touchStartY = lastY;
                    multiTouch = false;
                    return true;
                }
                if (action == MotionEvent.ACTION_POINTER_DOWN) {
                    lastPinchDistance = pointerDistance(event);
                    multiTouch = true;
                    return true;
                }
                if (action == MotionEvent.ACTION_MOVE) {
                    if (event.getPointerCount() >= 2) {
                        float distance = pointerDistance(event);
                        if (lastPinchDistance > 0f && distance > 0f && (selectedDebugLab <= 1 || selectedDebugLab == 4)) {
                            float delta = ((lastPinchDistance - distance) / densityScale()) * 0.002f;
                            adjustDebugCamera(0f, 0f, delta);
                        }
                        lastPinchDistance = distance;
                    } else if (!multiTouch && (selectedDebugLab <= 1 || selectedDebugLab == 4)) {
                        float dx = (event.getX() - lastX) / densityScale();
                        float dy = (event.getY() - lastY) / densityScale();
                        adjustDebugCamera(dx * 0.008f, -dy * 0.006f, 0f);
                    }
                    lastX = event.getX();
                    lastY = event.getY();
                    return true;
                }
                if (action == MotionEvent.ACTION_POINTER_UP) {
                    lastPinchDistance = 0f;
                    multiTouch = true;
                    return true;
                }
                if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL) {
                    if (selectedDebugLab == 4 && action == MotionEvent.ACTION_UP && !multiTouch) {
                        float dx = (event.getX() - touchStartX) / densityScale();
                        float dy = (event.getY() - touchStartY) / densityScale();
                        float tapX = touchStartX / densityScale();
                        float tapY = touchStartY / densityScale();
                        boolean onPlayer = tapX > debugPanel.getWidth() / densityScale() * 0.24f &&
                            tapX < debugPanel.getWidth() / densityScale() * 0.76f &&
                            tapY > debugPanel.getHeight() / densityScale() * 0.16f &&
                            tapY < debugPanel.getHeight() / densityScale() * 0.86f;
                        if (onPlayer && Math.abs(dy) > 42f) {
                            if (pendingPlayerTap != null) { playerGestureHandler.removeCallbacks(pendingPlayerTap); pendingPlayerTap = null; }
                            if (dy < 0f) jumpDebugPlayer();
                            else { setDebugPlayerSlide(true); playerGestureHandler.postDelayed(() -> setDebugPlayerSlide(false), 650L); }
                        } else if (onPlayer && Math.abs(dx) < 24f && Math.abs(dy) < 24f) {
                            long now = android.os.SystemClock.uptimeMillis();
                            if (pendingPlayerTap != null && now - lastPlayerTapMs < 320L) {
                                playerGestureHandler.removeCallbacks(pendingPlayerTap);
                                pendingPlayerTap = null;
                                playerDebugSneakEnabled = !playerDebugSneakEnabled;
                                setDebugPlayerSneak(playerDebugSneakEnabled);
                                if (playerSneakButton != null)
                                    playerSneakButton.setText(playerDebugSneakEnabled ? "SNEAK: ON" : "SNEAK");
                            } else {
                                lastPlayerTapMs = now;
                                pendingPlayerTap = () -> { pendingPlayerTap = null; jumpDebugPlayer(); };
                                playerGestureHandler.postDelayed(pendingPlayerTap, 320L);
                            }
                        }
                    }
                    lastPinchDistance = 0f;
                    multiTouch = false;
                    return true;
                }
                return true;
            }
        });
    }

    private final class DebugJoystick extends View {
        private final Paint basePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint ringPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint knobPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float knobX;
        private float knobY;
        private float directionX;
        private float directionY;
        private boolean dragging;
        private long lastMovementNs = 0L;
        private final Handler movementHandler = new Handler();
        private final Runnable movementTick = new Runnable() {
            @Override public void run() {
                if (!dragging) return;
                long nowNs = System.nanoTime();
                float deltaSeconds = lastMovementNs > 0L
                    ? (nowNs - lastMovementNs) / 1_000_000_000f : 0.016f;
                lastMovementNs = nowNs;
                if (Math.abs(directionX) > 0.04f || Math.abs(directionY) > 0.04f) {
                    if (selectedDebugLab == 1)
                        moveWorldDebugPlayer(directionX, -directionY, deltaSeconds);
                    else if (selectedDebugLab == 0)
                        moveDebugCamera(directionX * 0.10f, -directionY * 0.10f);
                }
                movementHandler.postDelayed(this, 16L);
            }
        };

        DebugJoystick(Context context) {
            super(context);
            basePaint.setColor(Color.argb(105, 12, 20, 15));
            ringPaint.setColor(Color.argb(210, 190, 215, 175));
            ringPaint.setStyle(Paint.Style.STROKE);
            ringPaint.setStrokeWidth(dp(2));
            knobPaint.setColor(Color.argb(225, 205, 225, 185));
            setLayerType(View.LAYER_TYPE_SOFTWARE, null);
        }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            float cx = getWidth() * 0.5f;
            float cy = getHeight() * 0.5f;
            float radius = Math.min(getWidth(), getHeight()) * 0.43f;
            canvas.drawCircle(cx, cy, radius, basePaint);
            canvas.drawCircle(cx, cy, radius, ringPaint);
            canvas.drawCircle(cx + knobX, cy + knobY, radius * 0.34f, knobPaint);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            int action = event.getActionMasked();
            float cx = getWidth() * 0.5f;
            float cy = getHeight() * 0.5f;
            float radius = Math.min(getWidth(), getHeight()) * 0.30f;
            if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_MOVE) {
                float dx = event.getX() - cx;
                float dy = event.getY() - cy;
                float length = (float) Math.sqrt(dx * dx + dy * dy);
                if (length > radius && length > 0f) {
                    dx *= radius / length;
                    dy *= radius / length;
                }
                if (action == MotionEvent.ACTION_DOWN) {
                    dragging = true;
                    lastMovementNs = System.nanoTime();
                    movementHandler.removeCallbacks(movementTick);
                    movementHandler.post(movementTick);
                }
                if (dragging) {
                    directionX = dx / radius;
                    directionY = dy / radius;
                }
                knobX = dx;
                knobY = dy;
                invalidate();
                return true;
            }
            if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL) {
                dragging = false;
                lastMovementNs = 0L;
                directionX = 0f;
                directionY = 0f;
                movementHandler.removeCallbacks(movementTick);
                knobX = 0f;
                knobY = 0f;
                invalidate();
                return true;
            }
            return true;
        }
    }

    private float densityScale() {
        return getResources().getDisplayMetrics().density;
    }

    private GradientDrawable debugCardBackground(int alpha) {
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.argb(alpha, 12, 18, 14));
        bg.setCornerRadius(dp(7));
        bg.setStroke(dp(1), Color.argb(125, 190, 210, 180));
        return bg;
    }

    private Button makeDebugButton(String text, int textSize) {
        Button button = new Button(this);
        button.setText(text);
        button.setTextColor(Color.WHITE);
        button.setTextSize(textSize);
        button.setAllCaps(false);
        button.setTypeface(mcFont);
        button.setMinWidth(dp(0));
        button.setPadding(dp(5), 0, dp(5), 0);
        button.setBackground(debugCardBackground(235));
        return button;
    }

    private void refreshDebugHint() {
        if (debugHintTv == null) return;
        boolean ready = isVoxelDebugSceneReady();
        lastDebugSceneReady = ready;
        debugSceneStatusInitialized = true;
        debugSelectionTv.setText(ready ? "PARTIAL · SCENE READY" : "PARTIAL · SCENE NOT READY");
        debugHintTv.setText(ready
            ? "WORLD\n4 chunks rendered. Drag to rotate; pinch to zoom."
            : "WORLD\nGPU renderer or mesh upload failed. Check Android log.");
    }

    // Load the eight small 16x16 block PNGs on the GL thread during Debug Lab startup.
    private boolean loadBundledBlockTextures() {
        boolean allLoaded = true;
        String[] files = {"grass.png", "grass_side.png", "dirt.png", "stone.png",
            "log_oak.png", "log_oak_top.png", "tnt_side.png", "tnt_top.png",
            "leaves_oak_opaque.png", "log_birch.png", "log_birch_top.png",
            "leaves_birch_opaque.png", "gravel.png", "sand.png",
            "water_still.png", "water_flow.png", "water_still_grey.png", "water_flow_grey.png",
            "cobblestone.png", "stone_granite.png", "stone_andesite.png", "stone_diorite.png",
            "deepslate.png", "tuff.png", "calcite.png", "sandstone_top.png",
            "sandstone_normal.png", "sandstone_bottom.png", "snow.png", "ice.png",
            "coal_ore.png", "iron_ore.png", "gold_ore.png", "diamond_ore.png",
            "moss_block.png", "clay.png", "rail_normal.png", "rail_golden.png", "rail_detector.png"};
        int[] textureIds = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,
            19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39};
        for (int i = 0; i < files.length; i++) {
            try (InputStream input = getAssets().open("blocks/textures/" + files[i]);
                 ByteArrayOutputStream output = new ByteArrayOutputStream()) {
                byte[] buffer = new byte[1024];
                int count;
                while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
                if (!loadBlockTexture(textureIds[i], output.toByteArray())) {
                    if (textureIds[i] <= 14) allLoaded = false;
                    android.util.Log.w("CraftSprint", "Debug block texture rejected: " + files[i]);
                }
            } catch (Exception error) {
                if (textureIds[i] <= 14) allLoaded = false;
                android.util.Log.w("CraftSprint", "Unable to load optional/core Debug block texture: " + files[i], error);
            }
        }
        finishBlockTextureLoading();
        return allLoaded;
    }

    // Load the bundled GLB on the GL thread after the context is ready.

    private static final int REQUEST_PLAYER_SKIN = 7301;
    private void openPlayerSkinPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("image/png");
        startActivityForResult(intent, REQUEST_PLAYER_SKIN);
    }
    private void loadBundledPlayerSkin(String fileName) {
        try (InputStream input = getAssets().open("player/arnix/" + fileName);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[4096]; int count;
            while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
            applyPlayerSkinTexture(output.toByteArray());
        } catch (Exception error) {
            android.util.Log.w("CraftSprint", "Unable to load bundled player skin " + fileName, error);
        }
    }
    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_PLAYER_SKIN || resultCode != RESULT_OK || data == null) return;
        Uri uri = data.getData();
        if (uri == null) return;
        try (InputStream input = getContentResolver().openInputStream(uri);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) return;
            byte[] buffer = new byte[4096]; int count;
            while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
            applyPlayerSkinTexture(output.toByteArray());
        } catch (Exception error) {
            android.util.Log.w("CraftSprint", "Unable to read custom player skin", error);
        }
    }

    private void loadBundledPlayerModel() {
        try (InputStream input = getAssets().open("player/arnix/model.glb");
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[8192];
            int count;
            while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
            if (!loadPlayerModel(output.toByteArray())) {
                android.util.Log.w("CraftSprint", "Bundled Arnix model was rejected; cube fallback remains active.");
            }
        } catch (Exception error) {
            android.util.Log.w("CraftSprint", "Unable to read bundled Arnix model; cube fallback remains active.", error);
        }
    }

    // ── syncUI ────────────────────────────────────────────────────
    private void syncUI() {
        if (debugLaunch && debugInfoTv != null) {
            debugInfoTv.setText(String.format(java.util.Locale.US, "FPS: %.1f   Frame: %.2f ms\nChunks: %d   Faces: %d\nBatches: %d   Mesh: %d KB", getDebugFps(), getDebugFrameTimeMs(), getDebugActiveChunks(), getDebugVisibleFaces(), getDebugDrawCalls(), getDebugMemoryKb()));
            if (debugCompactTv != null) debugCompactTv.setText("CRAFTSPRINT // DEBUG");
            if (debugHintTv != null && selectedDebugLab <= 1) debugHintTv.setText(String.format(java.util.Locale.US, "%s\nChunks: %d\nFaces: %d\nMesh: %d KB", selectedDebugLab == 0 ? "VOXEL LAB" : "WORLD LAB", getDebugActiveChunks(), getDebugVisibleFaces(), getDebugMemoryKb()));
            if (selectedDebugLab == 0) {
                boolean ready = isVoxelDebugSceneReady();
                if (!debugSceneStatusInitialized || ready != lastDebugSceneReady) refreshDebugHint();
            }
            return; // Keep gameplay HUD/death synchronization out of Debug Lab.
        }
        // Read one consistent, synchronized snapshot from the native game thread.
        int[] state = getUiState();
        if (state == null || state.length < 4) return;
        int score = state[0];
        int dist = state[1];
        int combo = state[2];
        boolean go = state[3] != 0;

        if (score != lastScore) {
            scoreTv.setText("Score: " + score);
            lastScore = score;
        }

        if (combo != lastCombo) {
            if (combo > 1) {
                comboTv.setText("×" + combo + " COMBO");
                comboTv.setVisibility(View.VISIBLE);
            } else {
                comboTv.setVisibility(View.GONE);
            }
            lastCombo = combo;
        }

        // Biome — USE ACTUAL DISTANCE
        int biome = 0;
        if      (dist > 2000) biome = 2;
        else if (dist > 1000) biome = 3;
        else if (dist > 400)  biome = 1;
        if (biome != lastBiome) {
            lastBiome = biome;
            biomeTv.setText(BIOME_EMOJIS[biome]);
            // Flash effect for biome change (Android parity)
            biomeTv.animate().scaleX(1.2f).scaleY(1.2f).setDuration(100).withEndAction(() -> 
                biomeTv.animate().scaleX(1f).scaleY(1f).setDuration(100).start()).start();
        }

        // Distance bar (Gradient style parity)
        if (dist != lastDist) {
            float pct = Math.min(dist / 2500f, 1f);
            View wrap = (View) distBarFill.getParent();
            if (wrap != null && wrap.getWidth() > 0) {
                ViewGroup.LayoutParams lp = distBarFill.getLayoutParams();
                lp.width = (int)(wrap.getWidth() * pct);
                distBarFill.setLayoutParams(lp);
                
                // Sync with gradient logic
                GradientDrawable gd = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT, 
                    new int[] {Color.parseColor("#55ff55"), Color.parseColor("#ffff00"), Color.parseColor("#ff5555")});
                distBarFill.setBackground(gd);
            }
            lastDist = dist;
        }

        // Game over
        if (go && !lastGameOver) {
            // Death animation parity
            gameOverLayout.setAlpha(0f);
            gameOverLayout.animate().alpha(1f).setDuration(400).start();
            
            // Wobble effect
            diedTv.animate().scaleX(1.1f).scaleY(1.1f).setDuration(300).withEndAction(() ->
                diedTv.animate().scaleX(1f).scaleY(1f).setDuration(300).start()).start();
                
            lastGameOver = true;
            deathMsgTv.setText(DEATH_MSGS[(int)(Math.random() * DEATH_MSGS.length)]);
            finalScoreTv.setText("Score: " + score);

            SharedPreferences prefs = getSharedPreferences("craftsprint", Context.MODE_PRIVATE);
            int saved = prefs.getInt("cs_best", 0);
            if (score > saved) {
                prefs.edit().putInt("cs_best", score).apply();
                highScoreTv.setText("🏆 New Best!");
            } else {
                highScoreTv.setText("Best: " + saved);
            }
            gameOverLayout.setVisibility(View.VISIBLE);
        }
    }

    // ── Touch ─────────────────────────────────────────────────────
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (lastGameOver) {
            trackingTouch = false;
            activePointerId = MotionEvent.INVALID_POINTER_ID;
            return true;
        }

        int action = e.getActionMasked();
        switch (action) {
            case MotionEvent.ACTION_DOWN:
                activePointerId = e.getPointerId(0);
                startX = e.getX(0);
                startY = e.getY(0);
                trackingTouch = true;
                break;

            case MotionEvent.ACTION_POINTER_UP:
                // Do not transfer an in-progress gesture to another finger.
                if (trackingTouch && e.getPointerId(e.getActionIndex()) == activePointerId) {
                    trackingTouch = false;
                    activePointerId = MotionEvent.INVALID_POINTER_ID;
                }
                break;

            case MotionEvent.ACTION_UP:
                if (trackingTouch && e.getPointerId(0) == activePointerId) {
                    float rawDx = e.getX(0) - startX;
                    float rawDy = startY - e.getY(0);
                    trackingTouch = false;
                    activePointerId = MotionEvent.INVALID_POINTER_ID;

                    if (Math.abs(rawDx) < 20.0f && Math.abs(rawDy) < 20.0f) {
                        long heldMs = e.getEventTime() - e.getDownTime();
                        if (heldMs >= 450L) triggerSneak();
                        else handleSwipe(0.0f, 0.0f);
                        break;
                    }

                    SharedPreferences prefs = getSharedPreferences("craftsprint", Context.MODE_PRIVATE);
                    int sensitivity = prefs.getInt("sensitivity", 50);
                    float multiplier = 0.2f + (sensitivity / 100.0f) * 1.8f;
                    float scaledDx = rawDx * multiplier;
                    float scaledDy = rawDy * multiplier;
                    if (Math.abs(scaledDx) >= 20.0f || Math.abs(scaledDy) >= 20.0f) {
                        handleSwipe(scaledDx, scaledDy);
                    }
                }
                break;

            case MotionEvent.ACTION_CANCEL:
                trackingTouch = false;
                activePointerId = MotionEvent.INVALID_POINTER_ID;
                break;
        }
        return true;
    }

    @Override protected void onPause() {
        resetFrameClock = true;
        glView.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        resetFrameClock = true;
        glView.onResume();
    }

    // ── Helpers ───────────────────────────────────────────────────
    private TextView makePillTv(String text, int sp, int color) {
        TextView tv = new TextView(this);
        tv.setText(text); tv.setTextSize(sp); tv.setTextColor(color);
        tv.setTypeface(mcFont);
        tv.setShadowLayer(3, 2, 2, Color.BLACK);
        // Sync with Web: rgba(0,0,0,0.55), 2px solid border
        tv.setBackgroundColor(Color.parseColor("#88000000"));
        GradientDrawable border = new GradientDrawable();
        border.setColor(Color.parseColor("#88000000"));
        border.setStroke(dp(2), Color.parseColor("#40FFFFFF"));
        tv.setBackground(border);
        tv.setPadding(dp(12), dp(6), dp(12), dp(6));
        return tv;
    }

    private Button makeMcBtn(String text, int heightPx, View.OnClickListener clk) {
        Button b = new Button(this);
        b.setText(text); b.setTypeface(mcFont);
        b.setTextColor(Color.WHITE); b.setTextSize(16); // Sync size
        b.setAllCaps(false);
        b.setShadowLayer(3, 2, 2, Color.BLACK);
        b.setOnClickListener(clk);
        // Sync with Web: pixelated button style
        if (btnBmp != null) {
            b.setBackground(new BitmapDrawable(getResources(), btnBmp));
        } else {
            GradientDrawable gd = new GradientDrawable();
            gd.setColor(Color.parseColor("#555555"));
            gd.setStroke(dp(3), Color.BLACK);
            b.setBackground(gd);
        }
        // Share the available row width equally so both buttons fit on narrow phones.
        b.setMinWidth(0);
        b.setPadding(dp(4), 0, dp(4), 0);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, heightPx, 1f);
        p.setMargins(dp(4), dp(8), dp(4), dp(8));
        b.setLayoutParams(p);
        return b;
    }

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }
}
