package com.terracore.reactor;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Gravity;
import android.graphics.drawable.GradientDrawable;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.terracore.reactor.ui.ReactorUiKit;

/** Component-based in-game graphics settings overlay. */
final class GameSettingsView extends FrameLayout {
    private final FilamentGameView game;
    private final SharedPreferences preferences;
    private final LinearLayout panel;
    private final TextView[] presetButtons = new TextView[4];
    private final TextView[] effectButtons = new TextView[4];
    private final TextView[] fpsButtons = new TextView[4];
    private int qualityPreset;
    private boolean shadows, ambientOcclusion, bloom, fxaa;
    private int targetFps;

    GameSettingsView(Context context, FilamentGameView game) {
        super(context);
        this.game = game;
        preferences = context.getSharedPreferences(
                "reactor_graphics_settings", Context.MODE_PRIVATE);
        qualityPreset = preferences.getInt("quality_preset", 3);
        shadows = preferences.getBoolean("shadows", true);
        ambientOcclusion = preferences.getBoolean("ambient_occlusion", true);
        bloom = preferences.getBoolean("bloom", true);
        fxaa = preferences.getBoolean("fxaa", true);
        targetFps = preferences.getInt("target_fps", 0);
        setClipChildren(false);
        setClipToPadding(false);

        TextView gear = ReactorUiKit.button(context, "⚙", false);
        FrameLayout.LayoutParams gearParams = new FrameLayout.LayoutParams(
                ReactorUiKit.dp(context, 42), ReactorUiKit.dp(context, 24),
                Gravity.TOP | Gravity.RIGHT);
        gearParams.topMargin = ReactorUiKit.dp(context, 0);
        gearParams.rightMargin = ReactorUiKit.dp(context, 8);
        addView(gear, gearParams);

        View dim = new View(context);
        dim.setBackgroundColor(0xa9000000);
        dim.setVisibility(GONE);
        addView(dim, new FrameLayout.LayoutParams(-1, -1));

        panel = ReactorUiKit.column(context);
        panel.setBackground(background(0xf00d1516, 0xff8b9b91));
        panel.setPadding(ReactorUiKit.dp(context, 22), ReactorUiKit.dp(context, 16),
                ReactorUiKit.dp(context, 22), ReactorUiKit.dp(context, 16));
        panel.setVisibility(GONE);
        FrameLayout.LayoutParams panelParams = new FrameLayout.LayoutParams(
                ReactorUiKit.dp(context, 620), LayoutParams.WRAP_CONTENT, Gravity.CENTER);
        addView(panel, panelParams);
        buildPanel(context);
        gear.setOnClickListener(v -> setOpen(panel.getVisibility() != VISIBLE, dim));
        dim.setOnClickListener(v -> setOpen(false, dim));
        apply();
    }

    private GradientDrawable background(int fill, int stroke) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(0f);
        d.setStroke(ReactorUiKit.dp(getContext(), 1), stroke);
        return d;
    }

    void showSettings(boolean open) { setOpen(open, getChildAt(1)); }
    boolean isOpenForTest() { return panel.getVisibility() == VISIBLE; }

    private void setOpen(boolean open, View dim) {
        dim.setVisibility(open ? VISIBLE : GONE);
        panel.setVisibility(open ? VISIBLE : GONE);
        if (open) panel.bringToFront();
        invalidate();
    }

    private TextView section(String value) {
        TextView label = ReactorUiKit.label(getContext(), value, 14,
                ReactorUiKit.COLOR_ACCENT, true);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LayoutParams.MATCH_PARENT, ReactorUiKit.dp(getContext(), 22));
        lp.topMargin = ReactorUiKit.dp(getContext(), 8);
        panel.addView(label, lp);
        return label;
    }

    private LinearLayout buttonRow() {
        LinearLayout row = ReactorUiKit.row(getContext(), Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LayoutParams.MATCH_PARENT, ReactorUiKit.dp(getContext(), 32));
        lp.topMargin = ReactorUiKit.dp(getContext(), 4);
        panel.addView(row, lp);
        return row;
    }

    private TextView addChoice(LinearLayout row, String title, Runnable action) {
        TextView button = ReactorUiKit.button(getContext(), title, false);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0,
                LayoutParams.MATCH_PARENT, 1f);
        lp.rightMargin = ReactorUiKit.dp(getContext(), 6);
        row.addView(button, lp);
        button.setOnClickListener(v -> action.run());
        return button;
    }

    private void buildPanel(Context context) {
        LinearLayout header = ReactorUiKit.row(context, Gravity.CENTER_VERTICAL);
        panel.addView(header, new LinearLayout.LayoutParams(
                LayoutParams.MATCH_PARENT, ReactorUiKit.dp(context, 34)));
        TextView title = ReactorUiKit.label(context, "图形设置", 22,
                ReactorUiKit.COLOR_TEXT, true);
        header.addView(title, new LinearLayout.LayoutParams(0,
                LayoutParams.MATCH_PARENT, 1f));
        TextView close = ReactorUiKit.button(context, "关闭 ×", false);
        header.addView(close, new LinearLayout.LayoutParams(
                ReactorUiKit.dp(context, 92), LayoutParams.MATCH_PARENT));
        close.setOnClickListener(v -> setOpen(false, findDim()));

        section("画质预设");
        LinearLayout presets = buttonRow();
        String[] presetNames = {"流畅", "均衡", "高清", "极致"};
        for (int i = 0; i < presetNames.length; i++) {
            final int index = i;
            presetButtons[i] = addChoice(presets, presetNames[i], () -> {
                qualityPreset = index;
                shadows = index >= 1;
                ambientOcclusion = index >= 2;
                bloom = index >= 3;
                fxaa = index >= 1;
                apply();
            });
        }

        section("画面效果");
        String[] names = {"动态阴影", "环境光遮蔽", "泛光效果", "抗锯齿"};
        for (int i = 0; i < names.length; i++) {
            final int index = i;
            LinearLayout row = buttonRow();
            TextView label = ReactorUiKit.label(context, names[i], 14,
                    ReactorUiKit.COLOR_TEXT, false);
            row.addView(label, new LinearLayout.LayoutParams(0,
                    LayoutParams.MATCH_PARENT, 1f));
            effectButtons[i] = addChoice(row, "开启", () -> {
                if (index == 0) shadows = !shadows;
                else if (index == 1) ambientOcclusion = !ambientOcclusion;
                else if (index == 2) bloom = !bloom;
                else fxaa = !fxaa;
                qualityPreset = -1;
                apply();
            });
        }

        section("帧率上限");
        LinearLayout fps = buttonRow();
        String[] rates = {"跟随屏幕", "60 FPS", "90 FPS", "120 FPS"};
        int[] values = {0, 60, 90, 120};
        for (int i = 0; i < rates.length; i++) {
            final int value = values[i];
            fpsButtons[i] = addChoice(fps, rates[i], () -> {
                targetFps = value;
                apply();
            });
        }

        TextView note = ReactorUiKit.label(context,
                "渲染分辨率固定为 100% · 设置自动保存", 11,
                ReactorUiKit.COLOR_MUTED, false);
        LinearLayout.LayoutParams noteParams = new LinearLayout.LayoutParams(
                LayoutParams.MATCH_PARENT, ReactorUiKit.dp(context, 20));
        noteParams.topMargin = ReactorUiKit.dp(context, 8);
        panel.addView(note, noteParams);
    }

    private View findDim() {
        return getChildAt(1);
    }

    private void apply() {
        preferences.edit().putInt("quality_preset", qualityPreset)
                .putBoolean("shadows", shadows)
                .putBoolean("ambient_occlusion", ambientOcclusion)
                .putBoolean("bloom", bloom).putBoolean("fxaa", fxaa)
                .putInt("target_fps", targetFps).apply();
        game.applyGraphicsSettings(shadows, ambientOcclusion, bloom, fxaa, targetFps);
        updateChoices();
    }

    private void updateChoices() {
        for (int i = 0; i < presetButtons.length; i++) {
            if (presetButtons[i] != null) {
                presetButtons[i].setBackground(background(
                        qualityPreset == i ? 0xff66502e : 0xff202c2a,
                        qualityPreset == i ? 0xffe2b66c : 0xff64756d));
            }
        }
        boolean[] enabled = {shadows, ambientOcclusion, bloom, fxaa};
        for (int i = 0; i < effectButtons.length; i++) {
            if (effectButtons[i] != null) {
                effectButtons[i].setText(enabled[i] ? "开启" : "关闭");
                effectButtons[i].setBackground(background(
                        enabled[i] ? 0xff66502e : 0xff202c2a,
                        enabled[i] ? 0xffe2b66c : 0xff64756d));
            }
        }
        int[] values = {0, 60, 90, 120};
        for (int i = 0; i < fpsButtons.length; i++) {
            if (fpsButtons[i] != null) {
                boolean selected = targetFps == values[i];
                fpsButtons[i].setBackground(background(
                        selected ? 0xff66502e : 0xff202c2a,
                        selected ? 0xffe2b66c : 0xff64756d));
            }
        }
    }
}
