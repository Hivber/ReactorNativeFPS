package com.terracore.reactor;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.view.MotionEvent;
import android.view.View;

/** Lightweight in-game settings overlay. The overlay stays idle when closed. */
final class GameSettingsView extends View {
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final FilamentGameView game;
    private final SharedPreferences preferences;
    private boolean open;
    private int qualityPreset;
    private boolean shadows, ambientOcclusion, bloom, fxaa;
    private int targetFps;
    private float downX, downY;

    GameSettingsView(Context context, FilamentGameView game) {
        super(context);
        this.game = game;
        preferences = context.getSharedPreferences("reactor_graphics_settings", Context.MODE_PRIVATE);
        qualityPreset = preferences.getInt("quality_preset", 3);
        shadows = preferences.getBoolean("shadows", true);
        ambientOcclusion = preferences.getBoolean("ambient_occlusion", true);
        bloom = preferences.getBoolean("bloom", true);
        fxaa = preferences.getBoolean("fxaa", true);
        targetFps = preferences.getInt("target_fps", 0);
        apply();
        setClickable(true);
    }

    private void apply() {
        preferences.edit().putInt("quality_preset", qualityPreset)
                .putBoolean("shadows", shadows).putBoolean("ambient_occlusion", ambientOcclusion)
                .putBoolean("bloom", bloom).putBoolean("fxaa", fxaa)
                .putInt("target_fps", targetFps).apply();
        game.applyGraphicsSettings(shadows, ambientOcclusion, bloom, fxaa, targetFps);
    }

    private void text(Canvas canvas, String value, float x, float y, float size, int color, boolean bold) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        paint.setTextSize(size);
        paint.setTypeface(Typeface.create("sans-serif", bold ? Typeface.BOLD : Typeface.NORMAL));
        paint.setTextAlign(Paint.Align.LEFT);
        canvas.drawText(value, x, y, paint);
    }

    private void rect(Canvas canvas, float l, float t, float r, float b, int color, boolean stroke) {
        paint.setStyle(stroke ? Paint.Style.STROKE : Paint.Style.FILL);
        paint.setStrokeWidth(Math.max(1.5f, getHeight() * 0.0022f));
        paint.setColor(color);
        canvas.drawRect(l, t, r, b, paint);
        paint.setStyle(Paint.Style.FILL);
    }

    private void button(Canvas canvas, float l, float t, float r, float b, String label, boolean selected) {
        rect(canvas, l, t, r, b, selected ? 0xff66502e : 0xff202c2a, false);
        rect(canvas, l, t, r, b, selected ? 0xffe2b66c : 0xff64756d, true);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        paint.setTextSize(getHeight() * 0.021f);
        paint.setColor(selected ? 0xffffd58d : 0xffdce5df);
        canvas.drawText(label, (l + r) * 0.5f, (t + b) * 0.5f + getHeight() * 0.007f, paint);
        paint.setTextAlign(Paint.Align.LEFT);
    }

    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        float w = getWidth(), h = getHeight();
        float gx = w * 0.965f, gy = h * 0.052f, gr = Math.min(w, h) * 0.030f;
        rect(canvas, gx - gr * 1.25f, gy - gr * 1.25f, gx + gr * 1.25f,
                gy + gr * 1.25f, 0x99202a30, false);
        rect(canvas, gx - gr * 1.25f, gy - gr * 1.25f, gx + gr * 1.25f,
                gy + gr * 1.25f, 0x99a8b6ad, true);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(Math.max(2.2f, gr * 0.15f));
        paint.setColor(0xffe7ece8);
        for (int i = 0; i < 8; i++) {
            double a = Math.PI * i / 4.0;
            float x1 = gx + (float) Math.cos(a) * gr * 0.55f;
            float y1 = gy + (float) Math.sin(a) * gr * 0.55f;
            float x2 = gx + (float) Math.cos(a) * gr * 0.92f;
            float y2 = gy + (float) Math.sin(a) * gr * 0.92f;
            canvas.drawLine(x1, y1, x2, y2, paint);
        }
        canvas.drawCircle(gx, gy, gr * 0.43f, paint);
        paint.setStyle(Paint.Style.FILL);
        if (!open) return;

        rect(canvas, 0, 0, w, h, 0xa9000000, false);
        float l = w * 0.205f, t = h * 0.105f, r = w * 0.795f, b = h * 0.895f;
        rect(canvas, l, t, r, b, 0xf00d1516, false);
        rect(canvas, l, t, r, b, 0xff8b9b91, true);
        rect(canvas, l, t, r, t + h * 0.105f, 0xff202c29, false);
        text(canvas, "游戏设置", l + w * 0.025f, t + h * 0.070f, h * 0.040f, 0xfff0f2ed, true);
        button(canvas, r - w * 0.105f, t + h * 0.025f, r - w * 0.020f,
                t + h * 0.090f, "关闭  ×", false);

        text(canvas, "画质预设", l + w * 0.030f, t + h * 0.165f, h * 0.025f, 0xffc5d0c8, true);
        String[] presets = {"流畅", "均衡", "高清", "极致"};
        float gap = w * 0.012f, left = l + w * 0.030f, width = (r - l - w * 0.060f - gap * 3) / 4f;
        for (int i = 0; i < presets.length; i++) {
            float x = left + i * (width + gap);
            button(canvas, x, t + h * 0.190f, x + width, t + h * 0.285f, presets[i], qualityPreset == i);
        }

        text(canvas, "画面效果", l + w * 0.030f, t + h * 0.350f, h * 0.025f, 0xffc5d0c8, true);
        String[] names = {"动态阴影", "环境光遮蔽", "泛光效果", "抗锯齿"};
        boolean[] enabled = {shadows, ambientOcclusion, bloom, fxaa};
        for (int i = 0; i < names.length; i++) {
            float y = t + h * (0.390f + i * 0.095f);
            text(canvas, names[i], l + w * 0.035f, y + h * 0.038f, h * 0.024f, 0xffe1e8e2, false);
            button(canvas, r - w * 0.145f, y, r - w * 0.035f, y + h * 0.065f,
                    enabled[i] ? "开启" : "关闭", enabled[i]);
        }

        text(canvas, "帧率上限", l + w * 0.030f, t + h * 0.690f, h * 0.024f, 0xffc5d0c8, true);
        String[] rates = {"跟随屏幕", "60", "90", "120"};
        int[] values = {0, 60, 90, 120};
        for (int i = 0; i < rates.length; i++) {
            float x = l + w * (0.030f + i * 0.135f);
            button(canvas, x, t + h * 0.720f, x + w * 0.120f, t + h * 0.795f,
                    rates[i], targetFps == values[i]);
        }
        text(canvas, "渲染分辨率固定为 100%    设置自动保存", l + w * 0.360f,
                b - h * 0.035f, h * 0.017f, 0xff8e9d94, false);
    }

    private boolean inside(float x, float y, float l, float t, float r, float b) {
        return x >= l && x <= r && y >= t && y <= b;
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        float w = getWidth(), h = getHeight();
        float gx = w * 0.965f, gy = h * 0.052f, gr = Math.min(w, h) * 0.040f;
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) {
            downX = event.getX(); downY = event.getY();
            if (open || inside(downX, downY, gx - gr, gy - gr, gx + gr, gy + gr)) return true;
            return false;
        }
        if (action != MotionEvent.ACTION_UP) return open;
        float x = event.getX(), y = event.getY();
        if (!open) {
            if (inside(x, y, gx - gr, gy - gr, gx + gr, gy + gr)) {
                open = true; invalidate(); return true;
            }
            return false;
        }
        float l = w * 0.205f, t = h * 0.105f, r = w * 0.795f;
        if (inside(x, y, r - w * 0.115f, t + h * 0.015f, r, t + h * 0.100f)
                || !inside(x, y, l, t, r, h * 0.895f)) {
            open = false; invalidate(); return true;
        }
        if (inside(x, y, l + w * 0.020f, t + h * 0.175f, r - w * 0.020f, t + h * 0.300f)) {
            float start = l + w * 0.030f, gap = w * 0.012f;
            float width = (r - l - w * 0.060f - gap * 3) / 4f;
            int index = Math.max(0, Math.min(3, (int) ((x - start) / (width + gap))));
            qualityPreset = index;
            shadows = index >= 1;
            ambientOcclusion = index >= 2;
            bloom = index >= 3;
            fxaa = index >= 1;
        } else if (inside(x, y, l + w * 0.020f, t + h * 0.375f, r - w * 0.020f, t + h * 0.770f)) {
            int index = Math.max(0, Math.min(3, (int) ((y - (t + h * 0.390f)) / (h * 0.095f))));
            if (index == 0) shadows = !shadows;
            else if (index == 1) ambientOcclusion = !ambientOcclusion;
            else if (index == 2) bloom = !bloom;
            else fxaa = !fxaa;
            qualityPreset = -1;
        } else if (inside(x, y, l + w * 0.020f, t + h * 0.700f, r - w * 0.020f, t + h * 0.805f)) {
            int index = Math.max(0, Math.min(3, (int) ((x - (l + w * 0.030f)) / (w * 0.135f))));
            targetFps = new int[]{0, 60, 90, 120}[index];
        } else {
            return true;
        }
        apply();
        invalidate();
        return true;
    }
}
