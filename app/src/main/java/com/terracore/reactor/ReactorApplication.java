package com.terracore.reactor;

import android.app.Application;
import android.util.Log;

public final class ReactorApplication extends Application {
    @Override public void onCreate() {
        super.onCreate();
        AnalyticsBridge.initialize(this, BuildConfig.POSTHOG_PROJECT_TOKEN);
        Log.i("ReactorAnalytics", AnalyticsBridge.isEnabled()
                ? "PostHog analytics initialized"
                : "PostHog analytics disabled (project token unavailable)");
    }
}
