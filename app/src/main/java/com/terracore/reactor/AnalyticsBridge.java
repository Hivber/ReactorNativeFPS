package com.terracore.reactor;

import android.content.Context;
import android.util.Log;

import com.posthog.PostHogInterface;
import com.posthog.android.PostHogAndroid;
import com.posthog.android.PostHogAndroidConfig;

import java.util.HashMap;
import java.util.Map;

public final class AnalyticsBridge {
    private static final String TAG = "ReactorAnalytics";
    private static volatile PostHogInterface client;
    private static long lastRenderErrorAtMs;

    private AnalyticsBridge() {}

    public static void initialize(Context context, String projectToken) {
        if (projectToken == null || projectToken.trim().isEmpty()) {
            client = null;
            return;
        }
        try {
            PostHogAndroidConfig config = new PostHogAndroidConfig(
                    projectToken.trim(), "https://us.i.posthog.com");
            config.setCaptureApplicationLifecycleEvents(true);
            config.setCaptureDeepLinks(false);
            config.setCaptureScreenViews(false);
            config.setCapturePushNotificationSubscriptions(false);
            config.setCapturePushNotificationOpened(false);
            config.setSessionReplay(false);
            client = PostHogAndroid.Companion.with(context.getApplicationContext(), config);
        } catch (Throwable error) {
            client = null;
            Log.e(TAG, "PostHog initialization failed", error);
        }
    }

    public static boolean isEnabled() {
        return client != null;
    }

    private static void capture(String event, Map<String, Object> properties) {
        PostHogInterface current = client;
        if (current == null) return;
        try {
            current.capture(event, null, properties, null, null, null, null, null);
        } catch (Throwable error) {
            Log.w(TAG, "Event enqueue failed: " + event, error);
        }
    }

    public static void captureCountEvent(String event, int count) {
        if (count <= 0) return;
        Map<String, Object> properties = new HashMap<>();
        properties.put("count", count);
        capture(event, properties);
    }

    public static void capturePerformance(double fps, double frameTimeMs, long javaHeapUsedMb) {
        Map<String, Object> properties = new HashMap<>();
        properties.put("fps", fps);
        properties.put("frame_time_ms", frameTimeMs);
        properties.put("java_heap_used_mb", javaHeapUsedMb);
        capture("game_performance_sample", properties);
    }

    public static void captureRenderError(String component, String errorType) {
        long now = android.os.SystemClock.elapsedRealtime();
        synchronized (AnalyticsBridge.class) {
            if (now - lastRenderErrorAtMs < 15000L) return;
            lastRenderErrorAtMs = now;
        }
        Map<String, Object> properties = new HashMap<>();
        properties.put("component", component);
        properties.put("error_type", errorType);
        capture("game_render_error", properties);
    }
}
