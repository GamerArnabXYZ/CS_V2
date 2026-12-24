package io.craftsprint;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.BitmapShader;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.IOException;
import java.io.InputStream;

public class MainActivity extends Activity {

    private Typeface mcFont;
    private Bitmap   btnBmp;
    private Handler  handler = new Handler(Looper.getMainLooper());

    // Panorama scroll state
    private float    panoOffset = 0f;
    private Bitmap   panoBmp    = null;
    private Bitmap   panoBmp1   = null;
    private PanoView panoView   = null;
    private SharedPreferences prefs;
    private Runnable panoramaLoop;
    private Runnable splashLoop;
    private int debugTapCount = 0;
    private long lastDebugTapMs = 0L;

    private static final String[] SPLASHES = {
        "Swipe to Survive!", "Creeper? Aw man!", "Never dig down!",
        "Steve approves!", "Dodge like a pro!", "100% Blocky!",
        "No Herobrine inside", "TNT incoming!", "Parkour time!",
        "Built different!", "One more run!", "Run. Survive. Repeat."
    };

    // ── Custom View for scrolling panorama ──────────────────────
    class PanoView extends View {
        private Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        private Matrix matrix = new Matrix();

        PanoView(Activity ctx) { super(ctx); }

        @Override protected void onDraw(Canvas canvas) {
            if (panoBmp == null || panoBmp1 == null) {
                canvas.drawColor(Color.parseColor("#222222"));
                return;
            }
            int vw = getWidth();
            int vh = getHeight();

            float h1 = panoBmp.getHeight();
            float h2 = panoBmp1.getHeight();
            float scale1 = (float) vh / h1;
            float scale2 = (float) vh / h2;

            float w1 = panoBmp.getWidth() * scale1;
            float w2 = panoBmp1.getWidth() * scale2;
            float totalW = w1 + w2;

            float scrollX = (panoOffset * totalW) % totalW;

            float x = -scrollX;
            while (x < vw) {
                if (x + w1 > 0) {
                    matrix.reset();
                    matrix.postScale(scale1, scale1);
                    matrix.postTranslate(x, 0);
                    canvas.drawBitmap(panoBmp, matrix, paint);
                }
                x += w1;
                if (x < vw && x + w2 > 0) {
                    matrix.reset();
                    matrix.postScale(scale2, scale2);
                    matrix.postTranslate(x, 0);
                    canvas.drawBitmap(panoBmp1, matrix, paint);
                }
                x += w2;
            }

            int darkVal = Math.max(0, Math.min(100, prefs.getInt("bg-darkness", 45)));
            int alpha = Math.round(darkVal * 2.55f);
            canvas.drawColor(Color.argb(alpha, 0, 0, 0));
        }
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // Keep the menu screen eligible for normal device screen-timeout behavior.
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);

        prefs = getSharedPreferences("craftsprint", Context.MODE_PRIVATE);

        try {
            mcFont = Typeface.createFromAsset(getAssets(), "fonts/Minecraft.ttf");
        } catch (RuntimeException e) {
            mcFont = Typeface.DEFAULT_BOLD;
        }
        btnBmp = decodeAssetBitmap("button_bg.png", 900, 250);
        panoBmp = decodeAssetBitmap("panorama_bg.jpg");
        panoBmp1 = decodeAssetBitmap("panorama_bg1.jpg");

        FrameLayout root = new FrameLayout(this);
        root.setLayoutParams(new ViewGroup.LayoutParams(-1, -1));

        panoView = new PanoView(this);
        root.addView(panoView, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setGravity(Gravity.CENTER_HORIZONTAL | Gravity.CENTER_VERTICAL);

        Bitmap logoBmp = decodeAssetBitmap("header_logo.png");

        if (logoBmp != null) {
            ImageView logo = new ImageView(this);
            logo.setImageBitmap(logoBmp);
            logo.setContentDescription("CraftSprint.IO");
            logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                (int)(getResources().getDisplayMetrics().widthPixels * 0.78f), dp(90));
            lp.bottomMargin = dp(10);
            lp.gravity = Gravity.CENTER_HORIZONTAL;
            col.addView(logo, lp);
        }

        TextView splashTv = new TextView(this);
        splashTv.setText(SPLASHES[(int)(Math.random() * SPLASHES.length)]);
        splashTv.setTextSize(15); splashTv.setTextColor(Color.YELLOW);
        splashTv.setTypeface(mcFont); splashTv.setGravity(Gravity.CENTER);
        splashTv.setShadowLayer(3, 2, 2, Color.parseColor("#555500"));
        LinearLayout.LayoutParams sP = new LinearLayout.LayoutParams(-1, -2);
        sP.bottomMargin = dp(28);
        col.addView(splashTv, sP);

        final float[] sc = {1.0f};
        final boolean[] grow = {true};
        splashLoop = new Runnable() {
            @Override public void run() {
                sc[0] += grow[0] ? 0.012f : -0.012f;
                if (sc[0] >= 1.1f) grow[0] = false;
                if (sc[0] <= 1.0f) grow[0] = true;
                splashTv.setScaleX(sc[0]); splashTv.setScaleY(sc[0]);
                handler.postDelayed(this, 33);
            }
        };

        col.addView(makeMcBtn("▶  Play Game", () -> startActivity(new Intent(this, GameActivity.class))));
        col.addView(makeMcBtn("⚙  Settings",  () -> startActivity(new Intent(this, SettingsActivity.class))));
        col.addView(makeMcBtn("★  About",     () -> startActivity(new Intent(this, AboutActivity.class))));

        TextView verTv = new TextView(this);
        verTv.setText("v3.1.0 · ArnabLabZ Studio");
        verTv.setTextSize(10); verTv.setTextColor(Color.DKGRAY);
        verTv.setTypeface(mcFont); verTv.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams vP = new LinearLayout.LayoutParams(-1, -2);
        vP.topMargin = dp(22);
        col.addView(verTv, vP);
        verTv.setContentDescription("Version information");
        if (BuildConfig.DEBUG) {
        verTv.setOnClickListener(v -> {
            long now = android.os.SystemClock.uptimeMillis();
            if (now - lastDebugTapMs > 1800L) debugTapCount = 0;
            lastDebugTapMs = now;
            debugTapCount++;
            if (debugTapCount >= 7) {
                debugTapCount = 0;
                Intent debugIntent = new Intent(this, GameActivity.class);
                debugIntent.putExtra("craftsprint_debug_lab", true);
                startActivity(debugIntent);
            }
        });
        }

        // Scroll the menu on short displays instead of clipping the lower actions.
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        FrameLayout content = new FrameLayout(this);
        content.setMinimumHeight(getResources().getDisplayMetrics().heightPixels);
        FrameLayout.LayoutParams colParams = new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER);
        content.addView(col, colParams);
        scroll.addView(content, new ScrollView.LayoutParams(-1, -2));
        root.addView(scroll, new FrameLayout.LayoutParams(-1, -1));
        setContentView(root);

        panoramaLoop = new Runnable() {
            @Override public void run() {
                panoOffset += 0.0004f;
                if (panoOffset >= 1.0f) panoOffset = 0.0f;
                if (panoView != null) panoView.invalidate();
                handler.postDelayed(this, 16);
            }
        };
    }

    @Override protected void onResume() {
        super.onResume();
        if (splashLoop != null) handler.post(splashLoop);
        if (panoramaLoop != null) handler.post(panoramaLoop);
    }

    @Override protected void onPause() {
        handler.removeCallbacks(splashLoop);
        handler.removeCallbacks(panoramaLoop);
        super.onPause();
    }

    @Override protected void onDestroy() {
        handler.removeCallbacksAndMessages(null);
        super.onDestroy();
    }

    private Button makeMcBtn(String label, Runnable action) {
        Button b = new Button(this);
        b.setText(label); b.setAllCaps(false);
        b.setTypeface(mcFont);
        b.setTextColor(Color.WHITE); b.setTextSize(17);
        b.setShadowLayer(3, 2, 2, Color.BLACK);
        b.setOnClickListener(v -> action.run());
        if (btnBmp != null) b.setBackground(new BitmapDrawable(getResources(), btnBmp));
        int availableWidth = getResources().getDisplayMetrics().widthPixels - dp(32);
        int buttonWidth = Math.max(dp(1), Math.min(dp(270), availableWidth));
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(buttonWidth, dp(52));
        p.setMargins(0, dp(6), 0, dp(6));
        p.gravity = Gravity.CENTER_HORIZONTAL;
        b.setLayoutParams(p);
        return b;
    }

    private Bitmap decodeAssetBitmap(String assetName) {
        try (InputStream input = getAssets().open(assetName)) {
            return BitmapFactory.decodeStream(input);
        } catch (IOException e) {
            return null;
        }
    }

    // Decode oversized menu textures near their maximum on-screen size to reduce heap use.
    private Bitmap decodeAssetBitmap(String assetName, int reqWidth, int reqHeight) {
        BitmapFactory.Options bounds = new BitmapFactory.Options();
        bounds.inJustDecodeBounds = true;
        try (InputStream input = getAssets().open(assetName)) {
            BitmapFactory.decodeStream(input, null, bounds);
        } catch (IOException e) {
            return null;
        }

        int sampleSize = 1;
        while (bounds.outWidth / (sampleSize * 2) >= reqWidth
                && bounds.outHeight / (sampleSize * 2) >= reqHeight) {
            sampleSize *= 2;
        }

        BitmapFactory.Options options = new BitmapFactory.Options();
        options.inSampleSize = sampleSize;
        try (InputStream input = getAssets().open(assetName)) {
            return BitmapFactory.decodeStream(input, null, options);
        } catch (IOException e) {
            return null;
        }
    }

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }
}
