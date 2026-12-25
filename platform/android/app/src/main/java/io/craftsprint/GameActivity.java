package io.craftsprint;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.GradientDrawable;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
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
    private native int[]   getUiState();
    private native void    setHighScore(int s);
    private native int     getHighScore();
    private native void    stopGame();
    private native void    restartGame();
    private native void    setGraphicsQuality(int quality);
    private native void    setDebugLabEnabled(boolean enabled);
    private native boolean selectDebugLab(int lab);
    private native void adjustDebugCamera(float yawDelta, float pitchDelta, float zoomDelta);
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
    private LinearLayout  debugPanel;
    private TextView      debugInfoTv, debugSelectionTv, debugHintTv;
    private boolean       debugLaunch = false;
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
        // Keep the GL preview visible; only the lower controls card is opaque.
        debugPanel = new LinearLayout(this);
        debugPanel.setOrientation(LinearLayout.VERTICAL);
        debugPanel.setPadding(dp(10), dp(10), dp(10), dp(8));
        debugPanel.setBackgroundColor(Color.TRANSPARENT);
        debugPanel.setGravity(Gravity.BOTTOM);

        if (root.getChildCount() > 1) root.getChildAt(1).setVisibility(View.GONE);
        if (root.getChildCount() > 2) root.getChildAt(2).setVisibility(View.GONE);
        if (root.getChildCount() > 3) root.getChildAt(3).setVisibility(View.GONE);

        TextView previewBanner = makePillTv("LIVE VOXEL PREVIEW  •  4 TERRAIN CHUNKS", 11, Color.WHITE);
        previewBanner.setBackgroundColor(Color.argb(176, 12, 16, 12));
        debugPanel.addView(previewBanner, new LinearLayout.LayoutParams(-1, dp(38)));

        View previewSpace = new View(this);
        previewSpace.setBackgroundColor(Color.TRANSPARENT);
        previewSpace.setOnTouchListener(new View.OnTouchListener() {
            private float lastX, lastY, lastPinchDistance;
            private boolean multiTouch;

            private float densityScale() {
                return getResources().getDisplayMetrics().density;
            }

            private float pointerDistance(MotionEvent event) {
                if (event.getPointerCount() < 2) return 0f;
                float dx = event.getX(0) - event.getX(1);
                float dy = event.getY(0) - event.getY(1);
                return (float) Math.sqrt(dx * dx + dy * dy) / densityScale();
            }

            @Override public boolean onTouch(View view, MotionEvent event) {
                if (selectedDebugLab != 0) return false;
                int action = event.getActionMasked();
                if (action == MotionEvent.ACTION_DOWN) {
                    lastX = event.getX();
                    lastY = event.getY();
                    lastPinchDistance = 0f;
                    multiTouch = false;
                    return true;
                }
                if (action == MotionEvent.ACTION_POINTER_DOWN) {
                    multiTouch = true;
                    lastPinchDistance = pointerDistance(event);
                    return true;
                }
                if (action == MotionEvent.ACTION_MOVE) {
                    if (event.getPointerCount() >= 2) {
                        float distance = pointerDistance(event);
                        if (lastPinchDistance > 0f && distance > 0f) {
                            float zoomDelta = (lastPinchDistance - distance) * 0.002f;
                            adjustDebugCamera(0f, 0f, zoomDelta);
                        }
                        lastPinchDistance = distance;
                        multiTouch = true;
                    } else if (!multiTouch) {
                        float x = event.getX();
                        float y = event.getY();
                        float dx = (x - lastX) / densityScale();
                        float dy = (y - lastY) / densityScale();
                        adjustDebugCamera(dx * 0.008f, -dy * 0.006f, 0f);
                        lastX = x;
                        lastY = y;
                    }
                    return true;
                }
                if (action == MotionEvent.ACTION_POINTER_UP) {
                    lastPinchDistance = 0f;
                    multiTouch = true;
                    return true;
                }
                if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL) {
                    multiTouch = false;
                    lastPinchDistance = 0f;
                    return true;
                }
                return true;
            }
        });
        debugPanel.addView(previewSpace, new LinearLayout.LayoutParams(-1, 0, 1f));

        LinearLayout controlsCard = new LinearLayout(this);
        controlsCard.setOrientation(LinearLayout.VERTICAL);
        controlsCard.setPadding(dp(12), dp(10), dp(12), dp(10));
        controlsCard.setGravity(Gravity.CENTER_HORIZONTAL);
        controlsCard.setBackgroundColor(Color.argb(232, 12, 16, 12));

        TextView title = makePillTv("CRAFTSPRINT // DEBUG LAB", 14, Color.YELLOW);
        controlsCard.addView(title, new LinearLayout.LayoutParams(-1, -2));
        debugInfoTv = makePillTv("FPS: --   Frame: -- ms\nChunks: --   Faces: --\nBatches: --   Mesh: -- KB", 11, Color.WHITE);
        controlsCard.addView(debugInfoTv, new LinearLayout.LayoutParams(-1, -2));
        debugSelectionTv = makePillTv("Selected: Voxel Lab  [PARTIAL]", 11, Color.YELLOW);
        controlsCard.addView(debugSelectionTv, new LinearLayout.LayoutParams(-1, -2));
        debugHintTv = makePillTv("Checking Voxel Lab renderer...", 10, Color.WHITE);
        controlsCard.addView(debugHintTv, new LinearLayout.LayoutParams(-1, -2));

        debugHintTv.setText("Drag on preview to rotate. Pinch with two fingers to zoom.");

        String[] names = {"Voxel Lab", "World Lab", "Nature Lab", "Render Lab",
            "Player Lab", "UI Lab", "Performance Lab", "Feature Sandbox"};
        String[] states = {"PARTIAL", "PARTIAL", "NOT READY", "PARTIAL",
            "PARTIAL", "PARTIAL", "PARTIAL", "NOT READY"};
        Button[] labButtons = new Button[names.length];

        ScrollView list = new ScrollView(this);
        LinearLayout items = new LinearLayout(this);
        items.setOrientation(LinearLayout.VERTICAL);
        for (int i = 0; i < names.length; i++) {
            final int lab = i;
            Button item = new Button(this);
            labButtons[i] = item;
            item.setAllCaps(false);
            item.setTextSize(11);
            item.setTextColor(Color.WHITE);
            item.setText((i == 0 ? "✓ " : "") + names[i] + "  [" + states[i] + "]");
            item.setOnClickListener(v -> {
                if (selectDebugLab(lab)) {
                    selectedDebugLab = lab;
                    for (int j = 0; j < labButtons.length; j++)
                        labButtons[j].setText((j == lab ? "✓ " : "") + names[j] + "  [" + states[j] + "]");
                    debugSelectionTv.setText("Selected: " + names[lab] + "  [" + states[lab] + "]");
                    if (lab == 0) refreshDebugHint();
                    else debugHintTv.setText("Placeholder only: this lab has no visual test scene yet.");
                }
            });
            items.addView(item, new LinearLayout.LayoutParams(-1, dp(40)));
        }
        list.addView(items);
        controlsCard.addView(list, new LinearLayout.LayoutParams(-1, dp(144)));

        Button close = new Button(this);
        close.setText("Close Debug Lab");
        close.setAllCaps(false);
        close.setOnClickListener(v -> {
            setDebugLabEnabled(false);
            debugPanel.setVisibility(View.GONE);
            debugLaunch = false;
            if (root.getChildCount() > 1) root.getChildAt(1).setVisibility(View.VISIBLE);
            if (root.getChildCount() > 2) root.getChildAt(2).setVisibility(View.VISIBLE);
        });
        controlsCard.addView(close, new LinearLayout.LayoutParams(-1, dp(42)));

        debugPanel.addView(controlsCard, new LinearLayout.LayoutParams(-1, -2));
        root.addView(debugPanel, new FrameLayout.LayoutParams(-1, -1));
    }

    private void refreshDebugHint() {
        if (debugHintTv == null) return;
        boolean ready = isVoxelDebugSceneReady();
        lastDebugSceneReady = ready;
        debugSceneStatusInitialized = true;
        debugHintTv.setText(ready
            ? "SCENE READY: 4 chunks rendered. Drag to rotate; pinch to zoom."
            : "SCENE NOT READY: GPU renderer or mesh upload failed. Check Android log.");
    }

    // Load the bundled GLB on the GL thread after the context is ready.
    private void loadBundledPlayerModel() {
        try (InputStream input = getAssets().open("player/steve.glb");
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[8192];
            int count;
            while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
            if (!loadPlayerModel(output.toByteArray())) {
                android.util.Log.w("CraftSprint", "Bundled Steve model was rejected; cube fallback remains active.");
            }
        } catch (Exception error) {
            android.util.Log.w("CraftSprint", "Unable to read bundled Steve model; cube fallback remains active.", error);
        }
    }

    // ── syncUI ────────────────────────────────────────────────────
    private void syncUI() {
        if (debugLaunch && debugInfoTv != null) {
            debugInfoTv.setText(String.format(java.util.Locale.US, "FPS: %.1f   Frame: %.2f ms\nChunks: %d   Faces: %d\nBatches: %d   Mesh: %d KB", getDebugFps(), getDebugFrameTimeMs(), getDebugActiveChunks(), getDebugVisibleFaces(), getDebugDrawCalls(), getDebugMemoryKb()));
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
                        handleSwipe(0.0f, 0.0f);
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
