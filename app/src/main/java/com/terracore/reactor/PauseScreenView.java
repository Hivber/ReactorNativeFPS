package com.terracore.reactor;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.MotionEvent;
import android.view.View;

/** Gameplay pause overlay. It pauses the render/simulation loop without changing Activity state. */
final class PauseScreenView extends View {
    private static final int ACTION_PAUSE_ICON = 1;
    private static final int ACTION_RESUME = 2;
    private static final int ACTION_SETTINGS = 3;

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Runnable pauseAction;
    private final Runnable resumeAction;
    private final GameSettingsView settingsView;
    private boolean open;
    private int pressedAction;

    PauseScreenView(Context context, Runnable pauseAction, Runnable resumeAction,
                    GameSettingsView settingsView) {
        super(context);
        this.pauseAction = pauseAction;
        this.resumeAction = resumeAction;
        this.settingsView = settingsView;
        setClickable(true);
        setFocusable(true);
        setContentDescription("暂停菜单，点击打开；打开后可继续游戏或进入设置");
    }

    boolean isOpen() {
        return open;
    }

    void showPause() {
        if (open) return;
        open = true;
        pressedAction = 0;
        if (pauseAction != null) pauseAction.run();
        invalidate();
    }

    void resumeGame() {
        if (!open) return;
        open = false;
        pressedAction = 0;
        if (resumeAction != null) resumeAction.run();
        invalidate();
    }

    private int hit(float x, float y) {
        float w = getWidth();
        float h = getHeight();
        if (!open) {
            return x >= w * 0.875f && x <= w * 0.925f
                    && y >= h * 0.020f && y <= h * 0.105f
                    ? ACTION_PAUSE_ICON : 0;
        }
        float panelW = w * 0.54f;
        float left = (w - panelW) * 0.5f;
        float right = left + panelW;
        float resumeTop = h * 0.535f;
        float resumeBottom = h * 0.625f;
        float settingsTop = h * 0.650f;
        float settingsBottom = h * 0.740f;
        if (x < left + w * 0.055f || x > right - w * 0.055f) return 0;
        if (y >= resumeTop && y <= resumeBottom) return ACTION_RESUME;
        if (y >= settingsTop && y <= settingsBottom) return ACTION_SETTINGS;
        return 0;
    }

    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        float w = getWidth();
        float h = getHeight();
        if (!open) {
            float left = w * 0.875f;
            float top = h * 0.020f;
            float right = w * 0.925f;
            float bottom = h * 0.105f;
            boolean selected = pressedAction == ACTION_PAUSE_ICON;
            GameUiTheme.rect(canvas, paint, left, top, right, bottom,
                    selected ? GameUiTheme.ACCENT_PANEL : GameUiTheme.PANEL, false, 1f);
            GameUiTheme.rect(canvas, paint, left, top, right, bottom,
                    selected ? GameUiTheme.ACCENT : GameUiTheme.BORDER_MUTED,
                    true, Math.max(1.2f, h * 0.0018f));
            float barW = w * 0.006f;
            float barTop = top + h * 0.023f;
            float barBottom = bottom - h * 0.023f;
            GameUiTheme.rect(canvas, paint, w * 0.893f, barTop,
                    w * 0.893f + barW, barBottom, GameUiTheme.TEXT_PRIMARY, false, 1f);
            GameUiTheme.rect(canvas, paint, w * 0.907f, barTop,
                    w * 0.907f + barW, barBottom, GameUiTheme.TEXT_PRIMARY, false, 1f);
            return;
        }

        GameUiTheme.rect(canvas, paint, 0, 0, w, h, GameUiTheme.SCREEN_DIM, false, 1f);
        float panelW = w * 0.54f;
        float panelH = h * 0.64f;
        float left = (w - panelW) * 0.5f;
        float top = (h - panelH) * 0.5f;
        float right = left + panelW;
        float bottom = top + panelH;

        GameUiTheme.rect(canvas, paint, left, top, right, bottom,
                GameUiTheme.PANEL, false, 1f);
        GameUiTheme.rect(canvas, paint, left, top, right, bottom,
                GameUiTheme.BORDER, true, Math.max(2f, h * 0.0022f));
        GameUiTheme.rect(canvas, paint, left, top, right, top + h * 0.105f,
                GameUiTheme.PANEL_HEADER, false, 1f);
        GameUiTheme.rect(canvas, paint, left, top + h * 0.105f, right,
                top + h * 0.108f, GameUiTheme.ACCENT, false, 1f);

        GameUiTheme.text(canvas, paint, "SYSTEM  /  PAUSED",
                left + w * 0.035f, top + h * 0.070f, h * 0.020f,
                GameUiTheme.ACCENT_TEXT, true, Paint.Align.LEFT);
        GameUiTheme.text(canvas, paint, "游戏已暂停", w * 0.5f,
                top + h * 0.235f, h * 0.052f,
                GameUiTheme.TEXT_PRIMARY, true, Paint.Align.CENTER);
        GameUiTheme.text(canvas, paint, "世界模拟已暂停，选择操作后继续",
                w * 0.5f, top + h * 0.315f, h * 0.021f,
                GameUiTheme.TEXT_SECONDARY, false, Paint.Align.CENTER);

        float buttonLeft = left + w * 0.055f;
        float buttonRight = right - w * 0.055f;
        drawActionButton(canvas, buttonLeft, h * 0.535f, buttonRight, h * 0.625f,
                "继续游戏", ACTION_RESUME);
        drawActionButton(canvas, buttonLeft, h * 0.650f, buttonRight, h * 0.740f,
                "画面设置", ACTION_SETTINGS);
        GameUiTheme.text(canvas, paint, "RESUME  /  SETTINGS",
                w * 0.5f, bottom - h * 0.035f, h * 0.016f,
                GameUiTheme.TEXT_MUTED, false, Paint.Align.CENTER);
    }

    private void drawActionButton(Canvas canvas, float left, float top, float right,
                                  float bottom, String label, int action) {
        boolean selected = pressedAction == action;
        GameUiTheme.rect(canvas, paint, left, top, right, bottom,
                selected ? GameUiTheme.ACCENT_PANEL : GameUiTheme.PANEL_SUBTLE,
                false, 1f);
        GameUiTheme.rect(canvas, paint, left, top, right, bottom,
                selected ? GameUiTheme.ACCENT : GameUiTheme.BORDER_MUTED,
                true, Math.max(1.5f, getHeight() * 0.002f));
        GameUiTheme.text(canvas, paint, label, (left + right) * 0.5f,
                (top + bottom) * 0.5f + getHeight() * 0.009f,
                getHeight() * 0.026f,
                selected ? GameUiTheme.ACCENT_TEXT : GameUiTheme.TEXT_PRIMARY,
                true, Paint.Align.CENTER);
    }

    @Override public boolean performClick() {
        super.performClick();
        if (open) resumeGame();
        else showPause();
        return true;
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) {
            pressedAction = hit(event.getX(), event.getY());
            if (open || pressedAction == ACTION_PAUSE_ICON) {
                invalidate();
                return true;
            }
            return false;
        }
        if (!open && pressedAction != ACTION_PAUSE_ICON) return false;
        if (action == MotionEvent.ACTION_MOVE) {
            int next = hit(event.getX(), event.getY());
            if (next != pressedAction) {
                pressedAction = next;
                invalidate();
            }
            return true;
        }
        if (action == MotionEvent.ACTION_UP) {
            int selected = pressedAction;
            boolean activate = selected != 0 && selected == hit(event.getX(), event.getY());
            pressedAction = 0;
            if (activate) {
                if (selected == ACTION_PAUSE_ICON) performClick();
                else if (selected == ACTION_RESUME) resumeGame();
                else if (selected == ACTION_SETTINGS) {
                    open = false;
                    if (resumeAction != null) resumeAction.run();
                    if (settingsView != null) {
                        settingsView.show();
                        settingsView.bringToFront();
                    }
                    invalidate();
                }
            } else {
                invalidate();
            }
            return true;
        }
        if (action == MotionEvent.ACTION_CANCEL) {
            pressedAction = 0;
            invalidate();
            return true;
        }
        return open || pressedAction == ACTION_PAUSE_ICON;
    }
}
