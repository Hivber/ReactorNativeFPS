package com.terracore.reactor;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.view.View;

/**
 * Shared hard-edged visual language for all game UI surfaces.
 * Geometry is deliberately rectangular; round shapes are reserved for functional touch controls.
 */
final class GameUiTheme {
    static final int SCREEN_DIM = 0xa9000000;
    static final int PANEL = 0xf00d1516;
    static final int PANEL_HEADER = 0xff202c29;
    static final int PANEL_SUBTLE = 0xff202c2a;
    static final int BORDER = 0xff64756d;
    static final int BORDER_MUTED = 0xff8b9b91;
    static final int TEXT_PRIMARY = 0xfff0f2ed;
    static final int TEXT_SECONDARY = 0xffc5d0c8;
    static final int TEXT_MUTED = 0xff8e9d94;
    static final int ACCENT = 0xffe2b66c;
    static final int ACCENT_TEXT = 0xffffd58d;
    static final int ACCENT_PANEL = 0xff66502e;
    static final int SUCCESS = 0xff79b98d;
    static final int DANGER = 0xffd96a5f;
    static final int DANGER_BORDER = 0xffa9433d;
    static final int DANGER_TEXT = 0xffffa39a;
    static final int TEXT_ON_ACCENT = 0xff171d1b;
    static final int WATER = 0xff65b8d2;
    static final int DANGER_BORDER = 0xffa85b52;
    static final int DANGER_TEXT = 0xffff9a78;
    static final int TEXT_ON_ACCENT = 0xff17201d;

    private GameUiTheme() {}

    static float unit(View view) {
        return Math.min(view.getWidth(), view.getHeight());
    }

    static void rect(Canvas canvas, Paint paint, float left, float top, float right, float bottom,
                     int color, boolean stroke, float strokeWidth) {
        paint.setStyle(stroke ? Paint.Style.STROKE : Paint.Style.FILL);
        paint.setStrokeWidth(Math.max(1f, strokeWidth));
        paint.setColor(color);
        canvas.drawRect(left, top, right, bottom, paint);
        paint.setStyle(Paint.Style.FILL);
    }

    static void text(Canvas canvas, Paint paint, String value, float x, float y, float size,
                     int color, boolean bold, Paint.Align align) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        paint.setTextAlign(align);
        paint.setTypeface(Typeface.create("sans-serif", bold ? Typeface.BOLD : Typeface.NORMAL));
        paint.setTextSize(size);
        canvas.drawText(value, x, y, paint);
    }

    static void condensedText(Canvas canvas, Paint paint, String value, float x, float y,
                               float size, int color, boolean bold, Paint.Align align) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        paint.setTextAlign(align);
        paint.setTypeface(Typeface.create("sans-serif-condensed",
                bold ? Typeface.BOLD : Typeface.NORMAL));
        paint.setTextSize(size);
        canvas.drawText(value, x, y, paint);
    }

    static void button(Canvas canvas, Paint paint, float left, float top, float right, float bottom,
                       float height, String label, boolean selected) {
        rect(canvas, paint, left, top, right, bottom,
                selected ? ACCENT_PANEL : PANEL_SUBTLE, false, 1f);
        rect(canvas, paint, left, top, right, bottom,
                selected ? ACCENT : BORDER, true, Math.max(1.5f, height * 0.0022f));
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        paint.setTextSize(height * 0.021f);
        paint.setColor(selected ? ACCENT_TEXT : 0xffdce5df);
        canvas.drawText(label, (left + right) * 0.5f,
                (top + bottom) * 0.5f + height * 0.007f, paint);
        paint.setTextAlign(Paint.Align.LEFT);
        paint.setStyle(Paint.Style.FILL);
    }
}
