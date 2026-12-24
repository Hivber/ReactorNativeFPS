package com.terracore.reactor;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.terracore.reactor.ui.ReactorUiKit;

/**
 * Component-based lobby shell. The 2D placeholder backdrop is deliberately
 * separate from the UI; a Filament lobby scene can replace it without
 * rebuilding the navigation and screen components.
 */
public final class StartMenuActivity extends Activity {
    private FrameLayout root;
    private LinearLayout content;
    private LobbySceneView lobbyScene;
    private boolean settingsOpen;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(Color.BLACK);
        getWindow().setNavigationBarColor(Color.BLACK);
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        buildScreen();
    }

    private void buildScreen() {
        root = new FrameLayout(this);
        root.setBackground(makeBackdrop());
        lobbyScene = new LobbySceneView(this);
        root.addView(lobbyScene, new FrameLayout.LayoutParams(-1, -1));
        setContentView(root);

        LinearLayout page = ReactorUiKit.column(this);
        page.setPadding(ReactorUiKit.dp(this, 18), ReactorUiKit.dp(this, 12),
                ReactorUiKit.dp(this, 18), ReactorUiKit.dp(this, 12));
        root.addView(page, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        page.addView(buildTopBar(), new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.17f));

        LinearLayout body = ReactorUiKit.row(this, Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams bodyParams = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.68f);
        bodyParams.topMargin = ReactorUiKit.dp(this, 8);
        bodyParams.bottomMargin = ReactorUiKit.dp(this, 8);
        page.addView(body, bodyParams);

        body.addView(buildNavigation(), new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.MATCH_PARENT, 0.20f));

        content = ReactorUiKit.column(this);
        content.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams contentParams = new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.MATCH_PARENT, 0.80f);
        contentParams.leftMargin = ReactorUiKit.dp(this, 14);
        body.addView(content, contentParams);
        showLobby();

        page.addView(buildFooter(), new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.15f));
    }

    private GradientDrawable makeBackdrop() {
        GradientDrawable d = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{0xff263d42, 0xff52645b, 0xff26362f, 0xff101a19});
        d.setGradientType(GradientDrawable.LINEAR_GRADIENT);
        return d;
    }

    private View buildTopBar() {
        LinearLayout bar = ReactorUiKit.row(this, Gravity.CENTER_VERTICAL);
        bar.setBackgroundColor(0xd90c1416);
        bar.setPadding(ReactorUiKit.dp(this, 14), ReactorUiKit.dp(this, 6),
                ReactorUiKit.dp(this, 14), ReactorUiKit.dp(this, 6));

        LinearLayout brand = ReactorUiKit.column(this);
        TextView title = ReactorUiKit.label(this, "REACTOR", 23, ReactorUiKit.COLOR_TEXT, true);
        TextView subtitle = ReactorUiKit.label(this, "NATIVE SURVIVAL", 10,
                ReactorUiKit.COLOR_MUTED, false);
        brand.addView(title);
        brand.addView(subtitle);
        bar.addView(brand, new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.WRAP_CONTENT, 1f));

        FrameLayout profile = ReactorUiKit.panel(this, ReactorUiKit.COLOR_PANEL,
                ReactorUiKit.COLOR_STROKE, 0, 1);
        LinearLayout profileText = ReactorUiKit.column(this);
        profileText.setPadding(ReactorUiKit.dp(this, 12), ReactorUiKit.dp(this, 5),
                ReactorUiKit.dp(this, 12), ReactorUiKit.dp(this, 5));
        profileText.addView(ReactorUiKit.label(this, "LOCAL PROFILE", 12,
                ReactorUiKit.COLOR_TEXT, true));
        profileText.addView(ReactorUiKit.label(this, "OFFLINE  /  GUEST", 10,
                ReactorUiKit.COLOR_MUTED, false));
        profile.addView(profileText);
        LinearLayout.LayoutParams profileParams = new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 150), LinearLayout.LayoutParams.WRAP_CONTENT);
        profileParams.rightMargin = ReactorUiKit.dp(this, 10);
        bar.addView(profile, profileParams);

        TextView settings = ReactorUiKit.button(this, "设置", false);
        settings.setOnClickListener(v -> showSettings());
        bar.addView(settings, new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 90), ReactorUiKit.dp(this, 46)));
        return bar;
    }

    private View buildNavigation() {
        LinearLayout nav = ReactorUiKit.column(this);
        nav.setGravity(Gravity.CENTER_VERTICAL);
        String[] entries = {"大厅", "角色", "仓库", "制作", "设置"};
        for (int i = 0; i < entries.length; i++) {
            final int index = i;
            TextView item = ReactorUiKit.button(this, entries[i], i == 0);
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f);
            lp.bottomMargin = ReactorUiKit.dp(this, 7);
            nav.addView(item, lp);
            item.setOnClickListener(v -> {
                if (index == 0) showLobby();
                else if (index == 1) showCharacter();
                else if (index == 2) showWarehouse();
                else if (index == 3) showCrafting();
                else showSettings();
            });
        }
        return nav;
    }

    private View buildFooter() {
        LinearLayout footer = ReactorUiKit.row(this, Gravity.CENTER_VERTICAL);
        footer.setBackgroundColor(0xe10d1718);
        footer.setPadding(ReactorUiKit.dp(this, 14), ReactorUiKit.dp(this, 8),
                ReactorUiKit.dp(this, 14), ReactorUiKit.dp(this, 8));

        LinearLayout mode = ReactorUiKit.column(this);
        mode.addView(ReactorUiKit.label(this, "游戏模式", 11,
                ReactorUiKit.COLOR_MUTED, true));
        mode.addView(ReactorUiKit.label(this, "单人世界  ·  本地存档", 16,
                ReactorUiKit.COLOR_TEXT, true));
        footer.addView(mode, new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.WRAP_CONTENT, 1f));

        TextView start = ReactorUiKit.button(this, "开始游戏", true);
        footer.addView(start, new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 190), ReactorUiKit.dp(this, 52)));
        start.setOnClickListener(v -> enterGame());
        return footer;
    }

    private void showLobby() {
        settingsOpen = false;
        content.removeAllViews();
        FrameLayout info = ReactorUiKit.panel(this, ReactorUiKit.COLOR_PANEL,
                ReactorUiKit.COLOR_STROKE, 0, 1);
        LinearLayout details = ReactorUiKit.column(this);
        details.setPadding(ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18),
                ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18));
        details.addView(ReactorUiKit.label(this, "生存区域", 14,
                ReactorUiKit.COLOR_ACCENT, true));
        details.addView(ReactorUiKit.label(this, "森林边境", 28,
                ReactorUiKit.COLOR_TEXT, true));
        details.addView(ReactorUiKit.label(this, "开放世界  /  本地单人", 13,
                ReactorUiKit.COLOR_MUTED, false));
        View divider = ReactorUiKit.divider(this, ReactorUiKit.COLOR_STROKE, 1);
        LinearLayout.LayoutParams dividerParams = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, ReactorUiKit.dp(this, 1));
        dividerParams.topMargin = ReactorUiKit.dp(this, 12);
        dividerParams.bottomMargin = ReactorUiKit.dp(this, 12);
        details.addView(divider, dividerParams);
        details.addView(ReactorUiKit.label(this, "探索  ·  采集  ·  建造  ·  生存",
                13, ReactorUiKit.COLOR_TEXT, false));
        info.addView(details);
        FrameLayout.LayoutParams infoParams = new FrameLayout.LayoutParams(
                ReactorUiKit.dp(this, 290), FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.RIGHT | Gravity.CENTER_VERTICAL);
        content.addView(info, infoParams);
    }

    private void showCharacter() {
        settingsOpen = false;
        content.removeAllViews();
        FrameLayout panel = ReactorUiKit.panel(this, 0xd90c1416,
                ReactorUiKit.COLOR_STROKE, 0, 1);
        LinearLayout box = ReactorUiKit.column(this);
        box.setPadding(ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18),
                ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18));
        box.addView(ReactorUiKit.label(this, "角色档案", 25,
                ReactorUiKit.COLOR_TEXT, true));
        box.addView(ReactorUiKit.label(this, "战术行动员  /  本地角色模型", 14,
                ReactorUiKit.COLOR_ACCENT, true));
        box.addView(ReactorUiKit.label(this,
                "当前展示为 Filament 实时渲染的 3D 角色模型。装备栏与外观保存系统仍需后续接入。",
                12, ReactorUiKit.COLOR_MUTED, false));
        TextView preview = ReactorUiKit.button(this, "打开模型检查器", false);
        LinearLayout.LayoutParams previewParams = new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 190), ReactorUiKit.dp(this, 44));
        previewParams.topMargin = ReactorUiKit.dp(this, 14);
        box.addView(preview, previewParams);
        preview.setOnClickListener(v -> startActivity(new Intent(this, FilamentPreviewActivity.class)));
        panel.addView(box);
        content.addView(panel, new FrameLayout.LayoutParams(
                ReactorUiKit.dp(this, 360), FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.RIGHT | Gravity.CENTER_VERTICAL));
    }

    private void showWarehouse() {
        showWorldEntry("物资仓库", "进入本地世界后打开真实背包、装备栏和物品堆叠。当前仓库数据由游戏存档管理，不在启动器中复制一份。", "进入世界并打开背包");
    }

    private void showCrafting() {
        showWorldEntry("制作", "当前制作功能位于游戏内背包的制作操作栏：可提交绳索、绷带、急救包和弹药配方。该入口会打开真实背包，不会伪装成独立制作台。", "进入世界并打开背包");
    }

    private void showWorldEntry(String heading, String description, String actionLabel) {
        settingsOpen = false;
        content.removeAllViews();
        FrameLayout panel = ReactorUiKit.panel(this, 0xd90c1416,
                ReactorUiKit.COLOR_STROKE, 0, 1);
        LinearLayout box = ReactorUiKit.column(this);
        box.setPadding(ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18),
                ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18));
        box.addView(ReactorUiKit.label(this, heading, 25,
                ReactorUiKit.COLOR_TEXT, true));
        box.addView(ReactorUiKit.label(this, description, 13,
                ReactorUiKit.COLOR_MUTED, false));
        TextView enter = ReactorUiKit.button(this, actionLabel, true);
        LinearLayout.LayoutParams enterParams = new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 220), ReactorUiKit.dp(this, 48));
        enterParams.topMargin = ReactorUiKit.dp(this, 16);
        box.addView(enter, enterParams);
        enter.setOnClickListener(v -> enterGame(true));
        panel.addView(box);
        content.addView(panel, new FrameLayout.LayoutParams(
                ReactorUiKit.dp(this, 430), FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.RIGHT | Gravity.CENTER_VERTICAL));
    }

    private void showSettings() {
        settingsOpen = true;
        content.removeAllViews();
        FrameLayout panel = ReactorUiKit.panel(this, ReactorUiKit.COLOR_PANEL,
                ReactorUiKit.COLOR_STROKE, 0, 1);
        LinearLayout box = ReactorUiKit.column(this);
        box.setPadding(ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18),
                ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18));
        box.addView(ReactorUiKit.label(this, "系统设置", 26,
                ReactorUiKit.COLOR_TEXT, true));
        box.addView(ReactorUiKit.label(this,
                "启动器设置入口。图形、音频和灵敏度选项仍由游戏内设置模块管理。",
                13, ReactorUiKit.COLOR_MUTED, false));
        TextView open = ReactorUiKit.button(this, "进入图形与操作设置", true);
        LinearLayout.LayoutParams openParams = new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 220), ReactorUiKit.dp(this, 46));
        openParams.topMargin = ReactorUiKit.dp(this, 18);
        box.addView(open, openParams);
        open.setOnClickListener(v -> enterGame(false, true));
        TextView back = ReactorUiKit.button(this, "返回大厅", false);
        LinearLayout.LayoutParams backParams = new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 150), ReactorUiKit.dp(this, 42));
        backParams.topMargin = ReactorUiKit.dp(this, 8);
        box.addView(back, backParams);
        back.setOnClickListener(v -> showLobby());
        panel.addView(box);
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ReactorUiKit.dp(this, 440), FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER);
        content.addView(panel, lp);
    }

    private void showUnavailable(String name) {
        content.removeAllViews();
        LinearLayout panel = ReactorUiKit.column(this);
        panel.setBackgroundColor(ReactorUiKit.COLOR_PANEL);
        panel.setPadding(ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18),
                ReactorUiKit.dp(this, 22), ReactorUiKit.dp(this, 18));
        panel.addView(ReactorUiKit.label(this, name, 24, ReactorUiKit.COLOR_TEXT, true));
        panel.addView(ReactorUiKit.label(this, "该页面尚未接入实际游戏功能。",
                13, ReactorUiKit.COLOR_MUTED, false));
        TextView back = ReactorUiKit.button(this, "返回大厅", false);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ReactorUiKit.dp(this, 140), ReactorUiKit.dp(this, 44));
        lp.topMargin = ReactorUiKit.dp(this, 16);
        panel.addView(back, lp);
        back.setOnClickListener(v -> showLobby());
        content.addView(panel, new FrameLayout.LayoutParams(
                ReactorUiKit.dp(this, 360), FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER));
    }

    private void enterGame() { enterGame(false, false); }

    private void enterGame(boolean openInventory) { enterGame(openInventory, false); }

    private void enterGame(boolean openInventory, boolean openSettings) {
        Intent intent = new Intent(this, MainActivity.class);
        intent.putExtra("open_inventory", openInventory);
        intent.putExtra("open_settings", openSettings);
        startActivity(intent);
        finish();
    }

    @Override protected void onResume() {
        super.onResume();
        if (lobbyScene != null) lobbyScene.onHostResume();
    }

    @Override protected void onPause() {
        if (lobbyScene != null) lobbyScene.onHostPause();
        super.onPause();
    }

    @Override protected void onDestroy() {
        if (lobbyScene != null) lobbyScene.release();
        super.onDestroy();
    }
}
