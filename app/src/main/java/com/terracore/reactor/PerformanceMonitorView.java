package com.terracore.reactor;

import android.content.Context;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import com.terracore.reactor.ui.ReactorUiKit;

import java.io.File;
import java.util.Locale;

/** Native component-based optional performance diagnostics overlay. */
final class PerformanceMonitorView extends FrameLayout {
    private final LinearLayout panel;
    private final TextView metrics;\n    private final TextView toggleButton;
    private boolean open;
    private final Runnable refreshTask = new Runnable() {
        @Override public void run() {
            if (!open || getVisibility() != VISIBLE) return;
            updateMetrics();
            postDelayed(this, 250);
        }
    };

    PerformanceMonitorView(Context context) {
        super(context);
        setClipChildren(false);
        toggleButton = ReactorUiKit.button(context, "性能", false);
        FrameLayout.LayoutParams toggleParams = new FrameLayout.LayoutParams(
                ReactorUiKit.dp(context, 76), ReactorUiKit.dp(context, 38),
                Gravity.TOP | Gravity.RIGHT);
        toggleParams.topMargin = ReactorUiKit.dp(context, 52);
        toggleParams.rightMargin = ReactorUiKit.dp(context, 16);
        addView(toggleButton, toggleParams);

        View dim = new View(context);
        dim.setBackgroundColor(0x99000000);
        dim.setVisibility(GONE);
        addView(dim, new FrameLayout.LayoutParams(-1, -1));

        panel = ReactorUiKit.column(context);
        panel.setBackground(ReactorUiKit.panel(context, 0xf20b1114,
                ReactorUiKit.COLOR_STROKE, 0, 1).getBackground());
        panel.setPadding(ReactorUiKit.dp(context, 18), ReactorUiKit.dp(context, 14),
                ReactorUiKit.dp(context, 18), ReactorUiKit.dp(context, 14));
        panel.setVisibility(GONE);
        FrameLayout.LayoutParams panelParams = new FrameLayout.LayoutParams(
                ReactorUiKit.dp(context, 560), ReactorUiKit.dp(context, 330), Gravity.CENTER);
        addView(panel, panelParams);

        LinearLayout header = ReactorUiKit.row(context, Gravity.CENTER_VERTICAL);
        panel.addView(header, new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 40)));
        header.addView(ReactorUiKit.label(context, "性能诊断", 20,
                ReactorUiKit.COLOR_TEXT, true), new LinearLayout.LayoutParams(0, -1, 1f));
        TextView close = ReactorUiKit.button(context, "关闭 ×", false);
        header.addView(close, new LinearLayout.LayoutParams(
                ReactorUiKit.dp(context, 88), -1));
        close.setOnClickListener(v -> setOpen(false, dim));

        ScrollView scroll = new ScrollView(context);
        panel.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1f));
        metrics = ReactorUiKit.label(context, "", 13, ReactorUiKit.COLOR_TEXT, false);
        metrics.setGravity(Gravity.TOP | Gravity.LEFT);
        scroll.addView(metrics, new ScrollView.LayoutParams(-1, -2));

        TextView export = ReactorUiKit.button(context, "保存诊断 CSV", true);
        LinearLayout.LayoutParams exportParams = new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 42));
        exportParams.topMargin = ReactorUiKit.dp(context, 8);
        panel.addView(export, exportParams);
        export.setOnClickListener(v -> {
            File file = PerformanceMonitor.export(getContext());
            Toast.makeText(getContext(), file == null ? "性能日志保存失败"
                    : "已保存：" + file.getAbsolutePath(), Toast.LENGTH_LONG).show();
        });

        toggleButton.setOnClickListener(v -> setOpen(!open, dim));
        dim.setOnClickListener(v -> setOpen(false, dim));
    }

    @Override protected void onSizeChanged(int w,int h,int oldw,int oldh) {\n        super.onSizeChanged(w,h,oldw,oldh);\n        FrameLayout.LayoutParams lp=(FrameLayout.LayoutParams)toggleButton.getLayoutParams();\n        lp.width=Math.max(1,Math.round(w*.09f));lp.height=Math.max(1,Math.round(h*.09f));\n        lp.leftMargin=Math.round(w*.715f);lp.topMargin=Math.round(h*.075f);\n        toggleButton.setLayoutParams(lp);\n    }\n\n    private void setOpen(boolean value, View dim) {
        open = value;
        dim.setVisibility(value ? VISIBLE : GONE);
        panel.setVisibility(value ? VISIBLE : GONE);
        if (value) {
            panel.bringToFront();
            updateMetrics();
            removeCallbacks(refreshTask);
            post(refreshTask);
        } else {
            removeCallbacks(refreshTask);
        }
    }

    private void updateMetrics() {
        PerformanceMonitor.Snapshot s = PerformanceMonitor.snapshot();
        String value = String.format(Locale.US,
                "回调样本：%d    已提交帧：%d\n" +
                "提交 FPS：%.1f    VSync：%.1f Hz\n" +
                "P95：%.2f ms    P99：%.2f ms\n" +
                "卡顿帧 >25ms：%d    未提交帧：%d\n" +
                "渲染线程 CPU：%.2f ms\n" +
                "模拟入口：%.2f ms\n" +
                "场景同步：%.2f ms\n" +
                "可见性剔除：%.3f ms\n" +
                "Filament 提交调用：%.2f ms\n" +
                "PSS：%s    Native Heap：%s\n" +
                "GPU 实际耗时：当前未取得硬件计时数据",
                s.samples, s.renderedFrames, s.fps, s.vsyncFps,
                s.p95FrameMs, s.p99FrameMs, s.hitches, s.renderMisses,
                s.callbackMs, s.simulationMs, s.worldSyncMs, s.cullingMs,
                s.renderSubmitMs,
                s.pssMb < 0 ? "—" : String.format(Locale.US, "%.0f MB", s.pssMb),
                s.nativeHeapMb < 0 ? "—" : String.format(Locale.US, "%.0f MB", s.nativeHeapMb));
        metrics.setText(value);
    }
}
