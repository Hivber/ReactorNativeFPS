package com.terracore.reactor;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Point;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;

import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;

import static org.junit.Assert.*;

@RunWith(AndroidJUnit4.class)
public final class UiRegressionTest {
    private final Instrumentation instrumentation =
            InstrumentationRegistry.getInstrumentation();

    @Test public void lobbyNavigationOpensRealInventory() throws Exception {
        StartMenuActivity menu = launch(StartMenuActivity.class);
        assertNotNull(findText(menu.getWindow().getDecorView(), "森林边境"));

        clickText(menu, "角色");
        assertNotNull(findText(menu.getWindow().getDecorView(), "角色档案"));

        clickText(menu, "仓库");
        assertNotNull(findText(menu.getWindow().getDecorView(), "物资仓库"));

        Instrumentation.ActivityMonitor monitor =
                instrumentation.addMonitor(MainActivity.class.getName(), null, false);
        clickText(menu, "进入世界并打开背包");
        MainActivity game = (MainActivity) instrumentation.waitForMonitorWithTimeout(
                monitor, 45000);
        instrumentation.removeMonitor(monitor);
        assertNotNull("Warehouse entry did not launch MainActivity", game);
        assertTrue("Inventory overlay did not open from the lobby",
                waitUntil(() -> game.isInventoryVisibleForTest(), 15000));
        assertNotNull(findText(game.getWindow().getDecorView(), "物资与装备"));

        clickText(game, "关闭 ×");
        assertTrue(waitUntil(() -> !game.isInventoryVisibleForTest(), 3000));
        game.finish();
    }

    @Test public void lobbySettingsOpensAndPersistsFrameRateChoice() throws Exception {
        StartMenuActivity menu = launch(StartMenuActivity.class);
        clickText(menu, "设置");
        assertNotNull(findText(menu.getWindow().getDecorView(), "系统设置"));

        Instrumentation.ActivityMonitor monitor =
                instrumentation.addMonitor(MainActivity.class.getName(), null, false);
        clickText(menu, "进入图形与操作设置");
        MainActivity game = (MainActivity) instrumentation.waitForMonitorWithTimeout(
                monitor, 45000);
        instrumentation.removeMonitor(monitor);
        assertNotNull("Settings entry did not launch MainActivity", game);
        assertTrue("Graphics settings panel did not open",
                waitUntil(() -> game.isSettingsVisibleForTest(), 15000));
        clickText(game, "120 FPS");

        Context target = instrumentation.getTargetContext();
        assertEquals(120, target.getSharedPreferences(
                "reactor_graphics_settings", Context.MODE_PRIVATE).getInt("target_fps", -1));
        clickText(game, "关闭 ×");
        assertTrue(waitUntil(() -> !game.isSettingsVisibleForTest(), 3000));
        game.finish();
    }

    @Test public void hudKeepsMovementAndFirePointersActiveTogetherAndReleasesThem() throws Exception {
        MainActivity game = launch(MainActivity.class);
        assertTrue("HUD view was not initialized",
                waitUntil(() -> game.getWindow().getDecorView().getWidth() > 0, 10000));
        View decor = game.getWindow().getDecorView();
        final int width = decor.getWidth();
        final int height = decor.getHeight();
        assertTrue(width > 0 && height > 0);

        long downTime = SystemClock.uptimeMillis();
        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_DOWN,
                new int[]{41}, new float[]{width * .15f}, new float[]{height * .77f}));

        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_POINTER_DOWN
                        | (1 << MotionEvent.ACTION_POINTER_INDEX_SHIFT),
                new int[]{41, 42},
                new float[]{width * .15f, width * .90f},
                new float[]{height * .77f, height * .70f}));
        assertEquals("Movement and fire should own separate active pointers",
                2, game.activeHudPointerCountForTest());

        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_MOVE,
                new int[]{41, 42},
                new float[]{width * .18f, width * .90f},
                new float[]{height * .75f, height * .70f}));
        assertEquals(2, game.activeHudPointerCountForTest());

        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_POINTER_UP
                        | (1 << MotionEvent.ACTION_POINTER_INDEX_SHIFT),
                new int[]{41, 42},
                new float[]{width * .18f, width * .90f},
                new float[]{height * .75f, height * .70f}));
        assertEquals("Releasing fire must not cancel movement", 1,
                game.activeHudPointerCountForTest());

        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_CANCEL,
                new int[]{41}, new float[]{width * .18f}, new float[]{height * .75f}));
        assertEquals("ACTION_CANCEL must release every held control", 0,
                game.activeHudPointerCountForTest());

        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_DOWN,
                new int[]{43}, new float[]{width * .29f}, new float[]{height * .075f}));
        assertTrue("HUD backpack control did not open inventory",
                game.isInventoryVisibleForTest());
        dispatch(game, pointerEvent(downTime, MotionEvent.ACTION_UP,
                new int[]{43}, new float[]{width * .29f}, new float[]{height * .075f}));
        clickText(game, "关闭 ×");
        assertFalse("Closing inventory left the overlay visible",
                game.isInventoryVisibleForTest());
        game.finish();
    }

    private <T extends Activity> T launch(Class<T> activityClass) throws Exception {
        Context target = instrumentation.getTargetContext();
        Intent intent = new Intent(target, activityClass);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        Activity activity = instrumentation.startActivitySync(intent);
        instrumentation.waitForIdleSync();
        return activityClass.cast(activity);
    }

    private void clickText(Activity activity, String text) throws Exception {
        final View[] found = new View[1];
        instrumentation.runOnMainSync(() ->
                found[0] = findText(activity.getWindow().getDecorView(), text));
        assertNotNull("Missing UI text: " + text, found[0]);
        final boolean[] clicked = new boolean[1];
        instrumentation.runOnMainSync(() -> clicked[0] = found[0].performClick());
        assertTrue("UI control did not accept click: " + text, clicked[0]);
        instrumentation.waitForIdleSync();
    }

    private static TextView findText(View root, String text) {
        if (root instanceof TextView && text.contentEquals(((TextView) root).getText())) {
            return (TextView) root;
        }
        if (root instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) root;
            for (int i = 0; i < group.getChildCount(); i++) {
                TextView found = findText(group.getChildAt(i), text);
                if (found != null) return found;
            }
        }
        return null;
    }

    private boolean waitUntil(Check check, long timeoutMs) throws Exception {
        long end = SystemClock.uptimeMillis() + timeoutMs;
        while (SystemClock.uptimeMillis() < end) {
            final boolean[] result = new boolean[1];
            instrumentation.runOnMainSync(() -> result[0] = check.get());
            if (result[0]) return true;
            Thread.sleep(100);
        }
        return false;
    }

    private void dispatch(MainActivity activity, MotionEvent event) throws Exception {
        try {
            instrumentation.runOnMainSync(() -> activity.dispatchHudTouchForTest(event));
        } finally {
            event.recycle();
        }
    }

    private static MotionEvent pointerEvent(long downTime, int action,
            int[] ids, float[] xs, float[] ys) {
        MotionEvent.PointerProperties[] properties =
                new MotionEvent.PointerProperties[ids.length];
        MotionEvent.PointerCoords[] coordinates = new MotionEvent.PointerCoords[ids.length];
        for (int i = 0; i < ids.length; i++) {
            properties[i] = new MotionEvent.PointerProperties();
            properties[i].id = ids[i];
            properties[i].toolType = MotionEvent.TOOL_TYPE_FINGER;
            coordinates[i] = new MotionEvent.PointerCoords();
            coordinates[i].x = xs[i];
            coordinates[i].y = ys[i];
            coordinates[i].pressure = 1f;
            coordinates[i].size = 1f;
        }
        long now = SystemClock.uptimeMillis();
        return MotionEvent.obtain(downTime, now, action, ids.length, properties,
                coordinates, 0, 0, 1f, 1f, 0, 0,
                InputDevice.SOURCE_TOUCHSCREEN, 0);
    }

    private interface Check { boolean get(); }
}
