package com.terracore.reactor.ui;

import android.content.Context;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.airbnb.lottie.LottieAnimationView;
import com.airbnb.lottie.LottieDrawable;

/** Reusable native UI primitives. Filament continues to render the 3D world. */
public final class ReactorUiKit {
    public static final int COLOR_TEXT = 0xffeff2ec;
    public static final int COLOR_MUTED = 0xffa5b1a9;
    public static final int COLOR_ACCENT = 0xffe0ae53;
    public static final int COLOR_PANEL = 0xe011191a;
    public static final int COLOR_PANEL_ALT = 0xee1f2a29;
    public static final int COLOR_STROKE = 0xbe708075;

    private ReactorUiKit() {}

    public static LinearLayout column(Context context) {
        LinearLayout layout = new LinearLayout(context);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setClipToPadding(false);
        return layout;
    }

    public static LinearLayout row(Context context, int gravity) {
        LinearLayout layout = new LinearLayout(context);
        layout.setOrientation(LinearLayout.HORIZONTAL);
        layout.setGravity(gravity);
        layout.setClipToPadding(false);
        return layout;
    }

    public static FrameLayout panel(Context context, int fill, int stroke,
                                    float radiusDp, float strokeWidthDp) {
        FrameLayout panel = new FrameLayout(context);
        GradientDrawable background = new GradientDrawable();
        background.setColor(fill);
        background.setCornerRadius(dp(context, radiusDp));
        if (strokeWidthDp > 0f) {
            background.setStroke(Math.max(1, dp(context, strokeWidthDp)), stroke);
        }
        panel.setBackground(background);
        panel.setClipToPadding(false);
        return panel;
    }

    public static TextView label(Context context, CharSequence value, float sizeSp,
                                 int color, boolean bold) {
        TextView view = new TextView(context);
        view.setText(value);
        view.setTextSize(sizeSp);
        view.setTextColor(color);
        view.setGravity(Gravity.CENTER_VERTICAL);
        view.setIncludeFontPadding(false);
        view.setTypeface(Typeface.create("sans-serif-condensed",
                bold ? Typeface.BOLD : Typeface.NORMAL));
        return view;
    }

    public static TextView button(Context context, CharSequence value, boolean primary) {
        TextView view = label(context, value, 15f, primary ? 0xff18201d : COLOR_TEXT, true);
        view.setGravity(Gravity.CENTER);
        view.setMinHeight(dp(context, 44));
        view.setMinWidth(dp(context, 76));
        view.setPadding(dp(context, 16), dp(context, 9), dp(context, 16), dp(context, 9));
        int normal = primary ? COLOR_ACCENT : COLOR_PANEL_ALT;
        int pressed = primary ? 0xffffcf78 : 0xff43534b;
        StateListDrawable states = new StateListDrawable();
        states.addState(new int[]{android.R.attr.state_pressed},
                shape(pressed, primary ? 0xffffdfa0 : COLOR_STROKE));
        states.addState(new int[]{android.R.attr.state_focused},
                shape(normal, 0xffffdfa0));
        states.addState(new int[]{}, shape(normal,
                primary ? 0xffffd58d : COLOR_STROKE));
        view.setBackground(states);
        view.setClickable(true);
        view.setFocusable(true);
        view.setAllCaps(false);
        return view;
    }

    public static View divider(Context context, int color, float heightDp) {
        View view = new View(context);
        view.setBackgroundColor(color);
        view.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(context, heightDp)));
        return view;
    }

    public static LottieAnimationView animation(Context context, int rawResource, boolean loop) {
        LottieAnimationView view = new LottieAnimationView(context);
        view.setAnimation(rawResource);
        view.setRepeatCount(loop ? LottieDrawable.INFINITE : 0);
        view.setRepeatMode(LottieDrawable.RESTART);
        view.setRenderMode(com.airbnb.lottie.RenderMode.HARDWARE);
        view.setFailureListener(error -> android.util.Log.w(
                "ReactorUiKit", "Lottie animation could not be loaded", error));
        return view;
    }

    public static void setEnabledState(TextView view, boolean enabled) {
        view.setEnabled(enabled);
        view.setAlpha(enabled ? 1f : 0.48f);
    }

    public static int dp(Context context, float value) {
        return Math.max(1, Math.round(value *
                context.getResources().getDisplayMetrics().density));
    }

    private static GradientDrawable shape(int fill, int stroke) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(fill);
        drawable.setCornerRadius(0f);
        drawable.setStroke(1, stroke);
        return drawable;
    }
}
