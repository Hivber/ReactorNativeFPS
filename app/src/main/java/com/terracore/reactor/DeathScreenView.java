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
                && y >= h * 0.59f && y <= h * 0.66f;
    }

    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (!dead) return;

        float w = getWidth();
        float h = getHeight();
        float panelW = w * 0.72f;
        float panelH = h * 0.42f;
        float left = (w - panelW) * 0.5f;
        float top = (h - panelH) * 0.5f;
        float right = left + panelW;
        float bottom = top + panelH;

        paint.setShader(null);
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(GameUiTheme.SCREEN_DIM);
        canvas.drawRect(0, 0, w, h, paint);

        paint.setColor(GameUiTheme.PANEL);
        canvas.drawRect(left, top, right, bottom, paint);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(Math.max(2f, h * 0.0025f));
        paint.setColor(GameUiTheme.DANGER_BORDER);
        canvas.drawRect(left, top, right, bottom, paint);

        paint.setStyle(Paint.Style.FILL);
        paint.setTextAlign(Paint.Align.LEFT);
        paint.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        paint.setTextSize(h * 0.018f);
        paint.setColor(GameUiTheme.DANGER_TEXT);
        canvas.drawText("SURVIVAL  /  CRITICAL", left + w * 0.035f,
                top + panelH * 0.16f, paint);

        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTextSize(h * 0.060f);
        paint.setColor(GameUiTheme.TEXT_PRIMARY);
        canvas.drawText("你已阵亡", w * 0.5f, top + panelH * 0.39f, paint);

        paint.setTypeface(Typeface.create("sans-serif", Typeface.NORMAL));
        paint.setTextSize(h * 0.022f);
        paint.setColor(GameUiTheme.TEXT_SECONDARY);
        canvas.drawText("在出生区域重新进入世界", w * 0.5f,
                top + panelH * 0.54f, paint);

        float buttonL = w * 0.38f;
        float buttonT = h * 0.59f;
        float buttonR = w * 0.62f;
        float buttonB = h * 0.66f;
        paint.setColor(requestPending ? GameUiTheme.BORDER_MUTED
                : pressed ? GameUiTheme.ACCENT_PANEL : GameUiTheme.ACCENT);
        canvas.drawRect(buttonL, buttonT, buttonR, buttonB, paint);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(Math.max(1.5f, h * 0.002f));
        paint.setColor(GameUiTheme.ACCENT_TEXT);
        canvas.drawRect(buttonL, buttonT, buttonR, buttonB, paint);

        paint.setStyle(Paint.Style.FILL);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        paint.setTextSize(h * 0.026f);
        paint.setColor(GameUiTheme.TEXT_ON_ACCENT);
        canvas.drawText(requestPending ? "正在返回世界..." : "重生  /  RESPAWN",
                w * 0.5f, buttonT + (buttonB - buttonT) * 0.64f, paint);

        paint.setTextSize(h * 0.016f);
        paint.setColor(GameUiTheme.TEXT_MUTED);
        canvas.drawText("背包物资保留 · 饥饿与口渴状态继续",
                w * 0.5f, top + panelH * 0.91f, paint);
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
