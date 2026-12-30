package com.terracore.reactor;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.view.MotionEvent;
import android.view.View;

/** Independent death/respawn overlay; the gameplay HUD never owns death input or presentation. */
final class DeathScreenView extends View {
    interface RespawnAction {
        boolean request();
    }

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RespawnAction respawnAction;
    private boolean dead;
    private boolean pressed;
    private boolean requestPending;

    DeathScreenView(Context context, RespawnAction respawnAction) {
        super(context);
        this.respawnAction = respawnAction;
        setClickable(true);
        setFocusable(true);
        setContentDescription("死亡界面，重生按钮");
    }

    boolean isDead() { return dead; }

    void setDead(boolean value) {
        if (dead == value) return;
        dead = value;
        pressed = false;
        requestPending = false;
        setVisibility(value ? VISIBLE : GONE);
        invalidate();
    }

    private boolean insideRespawn(float x, float y) {
        float w = getWidth();
        float h = getHeight();
        return x >= w * 0.38f && x <= w * 0.62f
                && y >= h * 0.675f && y <= h * 0.755f;
    }

    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (!dead) return;

        float w = getWidth();
        float h = getHeight();
        float panelW = w * 0.70f;
        float panelH = h * 0.60f;
        float left = (w - panelW) * 0.5f;
        float top = (h - panelH) * 0.5f;
        float right = left + panelW;
        float bottom = top + panelH;

        paint.setShader(null);
        GameUiTheme.rect(canvas, paint, 0, 0, w, h, GameUiTheme.SCREEN_DIM, false, 1f);
        GameUiTheme.rect(canvas, paint, left, top, right, bottom, GameUiTheme.PANEL,
                false, 1f);
        GameUiTheme.rect(canvas, paint, left, top, right, bottom, GameUiTheme.DANGER_BORDER,
                true, Math.max(2f, h * 0.0025f));
        GameUiTheme.rect(canvas, paint, left, top, left + w * 0.006f, bottom,
                GameUiTheme.DANGER, false, 1f);
        GameUiTheme.rect(canvas, paint, left + w * 0.006f, top + h * 0.105f,
                right, top + h * 0.108f, GameUiTheme.BORDER, false, 1f);

        GameUiTheme.text(canvas, paint, "SURVIVAL  /  CRITICAL", left + w * 0.035f,
                top + h * 0.075f, h * 0.018f, GameUiTheme.DANGER_TEXT, true, Paint.Align.LEFT);
        GameUiTheme.text(canvas, paint, "你已阵亡", w * 0.5f, top + h * 0.225f,
                h * 0.060f, GameUiTheme.TEXT_PRIMARY, true, Paint.Align.CENTER);
        GameUiTheme.text(canvas, paint, "选择重生，返回世界继续生存",
                w * 0.5f, top + h * 0.305f, h * 0.022f,
                GameUiTheme.TEXT_SECONDARY, false, Paint.Align.CENTER);

        float infoTop = top + h * 0.355f;
        float infoBottom = top + h * 0.455f;
        float infoGap = w * 0.012f;
        float infoWidth = (panelW - w * 0.070f - infoGap) * 0.5f;
        float infoLeft = left + w * 0.035f;
        float infoRight = infoLeft + infoWidth;
        GameUiTheme.rect(canvas, paint, infoLeft, infoTop, infoRight, infoBottom,
                GameUiTheme.PANEL_SUBTLE, false, 1f);
        GameUiTheme.rect(canvas, paint, infoLeft, infoTop, infoRight, infoBottom,
                GameUiTheme.BORDER_MUTED, true, 1f);
        GameUiTheme.text(canvas, paint, "重生位置", infoLeft + w * 0.012f,
                infoTop + h * 0.036f, h * 0.016f, GameUiTheme.TEXT_MUTED,
                false, Paint.Align.LEFT);
        GameUiTheme.text(canvas, paint, "世界出生点", infoLeft + w * 0.012f,
                infoTop + h * 0.075f, h * 0.021f, GameUiTheme.TEXT_PRIMARY,
                true, Paint.Align.LEFT);

        float secondLeft = infoRight + infoGap;
        float secondRight = right - w * 0.035f;
        GameUiTheme.rect(canvas, paint, secondLeft, infoTop, secondRight, infoBottom,
                GameUiTheme.PANEL_SUBTLE, false, 1f);
        GameUiTheme.rect(canvas, paint, secondLeft, infoTop, secondRight, infoBottom,
                GameUiTheme.BORDER_MUTED, true, 1f);
        GameUiTheme.text(canvas, paint, "物资状态", secondLeft + w * 0.012f,
                infoTop + h * 0.036f, h * 0.016f, GameUiTheme.TEXT_MUTED,
                false, Paint.Align.LEFT);
        GameUiTheme.text(canvas, paint, "背包完整保留", secondLeft + w * 0.012f,
                infoTop + h * 0.075f, h * 0.021f, GameUiTheme.SUCCESS,
                true, Paint.Align.LEFT);

        float buttonL = w * 0.38f;
        float buttonT = h * 0.675f;
        float buttonR = w * 0.62f;
        float buttonB = h * 0.755f;
        GameUiTheme.rect(canvas, paint, buttonL, buttonT, buttonR, buttonB,
                requestPending ? GameUiTheme.BORDER_MUTED
                        : pressed ? GameUiTheme.ACCENT_PANEL : GameUiTheme.ACCENT,
                false, 1f);
        GameUiTheme.rect(canvas, paint, buttonL, buttonT, buttonR, buttonB,
                GameUiTheme.ACCENT_TEXT, true, Math.max(1.5f, h * 0.002f));
        GameUiTheme.text(canvas, paint, requestPending ? "正在返回世界..." : "重生  /  RESPAWN",
                w * 0.5f, buttonT + (buttonB - buttonT) * 0.64f,
                h * 0.026f, GameUiTheme.TEXT_ON_ACCENT, true, Paint.Align.CENTER);

        GameUiTheme.text(canvas, paint, "饥饿与口渴状态继续保留",
                w * 0.5f, top + panelH * 0.94f, h * 0.016f,
                GameUiTheme.TEXT_MUTED, false, Paint.Align.CENTER);
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        if (!dead) return false;
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                pressed = !requestPending && insideRespawn(event.getX(), event.getY());
                invalidate();
                return true;
            case MotionEvent.ACTION_MOVE:
                pressed = !requestPending && insideRespawn(event.getX(), event.getY());
                invalidate();
                return true;
            case MotionEvent.ACTION_UP:
                boolean activate = pressed && insideRespawn(event.getX(), event.getY());
                pressed = false;
                invalidate();
                if (activate) performClick();
                return true;
            case MotionEvent.ACTION_CANCEL:
                pressed = false;
                invalidate();
                return true;
            default:
                return true;
        }
    }

    @Override public boolean performClick() {
        super.performClick();
        if (dead && !requestPending && respawnAction != null) {
            requestPending = respawnAction.request();
            invalidate();
        }
        return true;
    }
}
