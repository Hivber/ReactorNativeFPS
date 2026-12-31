package com.terracore.reactor;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.view.View;

/**
 * Shared natural-survival visual language for all game UI surfaces.
 * Geometry is deliberately rectangular; round shapes are reserved for functional touch controls.
 */
final class GameUiTheme {
    static final int SCREEN_DIM = 0x99080604;
    static final int PANEL = 0xed171511;
    static final int PANEL_HEADER = 0xff30291f;
    static final int PANEL_SUBTLE = 0xff29251e;
    static final int BORDER = 0xff88775f;
    static final int BORDER_MUTED = 0xffa99a80;
    static final int TEXT_PRIMARY = 0xfff2ecdf;
    static final int TEXT_SECONDARY = 0xffd4c9b4;
    static final int TEXT_MUTED = 0xffa79b87;
    static final int ACCENT = 0xffc88c4e;
    static final int ACCENT_TEXT = 0xffffd6a3;
    static final int ACCENT_PANEL = 0xff503b27;
    static final int SUCCESS = 0xff91ad72;
    static final int DANGER = 0xffd66b50;
    static final int DANGER_BORDER = 0xffa94b3b;
    static final int DANGER_TEXT = 0xffffb09a;
    static final int TEXT_ON_ACCENT = 0xff21180f;
    static final int WATER = 0xff70b7ca;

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
