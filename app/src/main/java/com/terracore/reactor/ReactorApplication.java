package com.terracore.reactor;

import android.app.Application;
import android.os.Process;
import android.util.Log;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

/**
 * Captures this app process's Android logcat stream for field diagnostics.
 * Files are stored in Android/data/<package>/files/logs without storage permissions.
 */
public final class ReactorApplication extends Application {
    private static final String TAG = "ReactorFPS-LogCapture";
    private static final long MAX_LOG_BYTES = 12L * 1024L * 1024L;
    private static final int KEEP_LOG_FILES = 8;

    private final Object writerLock = new Object();
    private volatile boolean capturing;
    private volatile java.lang.Process logcatProcess;
    private BufferedWriter writer;
    private File currentLogFile;
    private Thread readerThread;
    private Thread.UncaughtExceptionHandler previousCrashHandler;

    @Override
    public void onCreate() {
        super.onCreate();
        startAutomaticLogCapture();
        installCrashHandler();
    }

    private void startAutomaticLogCapture() {
        File root = getExternalFilesDir(null);
        if (root == null) root = getFilesDir();
        File directory = new File(root, "logs");
        if (!directory.exists() && !directory.mkdirs()) {
            Log.e(TAG, "Cannot create log directory: " + directory.getAbsolutePath());
            return;
        }

        String stamp = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
        currentLogFile = new File(directory, "reactor_" + stamp + "_" + Process.myPid() + ".log");
        pruneOldLogs(directory);
        try {
            writer = new BufferedWriter(new OutputStreamWriter(
                    new FileOutputStream(currentLogFile, true), StandardCharsets.UTF_8));
            writer.write("=== ReactorNativeFPS automatic diagnostic log ===");
            writer.newLine();
            writer.write("Started: " + new Date());
            writer.newLine();
            writer.write("PID: " + Process.myPid());
            writer.newLine();
            writer.write("Log path: " + currentLogFile.getAbsolutePath());
            writer.newLine();
            writer.write("Capture scope: logcat entries readable by this app process; no root required.");
            writer.newLine();
            writer.flush();
        } catch (IOException error) {
            Log.e(TAG, "Cannot open diagnostic log", error);
            return;
        }

        capturing = true;
        readerThread = new Thread(this::readLogcat, "ReactorLogcatCapture");
        readerThread.setDaemon(true);
        readerThread.start();
        Log.i(TAG, "Automatic log capture started: " + currentLogFile.getAbsolutePath());
    }

    private void readLogcat() {
        int linesSinceFlush = 0;
        try {
            java.lang.Process process = new ProcessBuilder("logcat", "-v", "threadtime")
                    .redirectErrorStream(true).start();
            logcatProcess = process;
            try (BufferedReader input = new BufferedReader(new InputStreamReader(
                    process.getInputStream(), StandardCharsets.UTF_8))) {
                String line;
                while (capturing && (line = input.readLine()) != null) {
                    synchronized (writerLock) {
                        if (!capturing || writer == null) break;
                        writer.write(line);
                        writer.newLine();
                        if (++linesSinceFlush >= 16) {
                            writer.flush();
                            linesSinceFlush = 0;
                            if (currentLogFile.length() >= MAX_LOG_BYTES) {
                                writer.write("[Log capture stopped: 12 MiB session limit reached]");
                                writer.newLine();
                                writer.flush();
                                capturing = false;
                                break;
                            }
                        }
                    }
                }
            }
            int exitCode = process.waitFor();
            if (capturing) appendDiagnostic("logcat exited unexpectedly; exitCode=" + exitCode);
        } catch (Exception error) {
            appendDiagnostic("Unable to read logcat: " + Log.getStackTraceString(error));
            Log.e(TAG, "Automatic log capture failed", error);
        } finally {
            logcatProcess = null;
            synchronized (writerLock) {
                if (writer != null) {
                    try {
                        writer.flush();
                    } catch (IOException ignored) { }
                }
            }
        }
    }

    private void installCrashHandler() {
        previousCrashHandler = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((thread, error) -> {
            appendDiagnostic("=== UNCAUGHT JAVA EXCEPTION ===");
            appendDiagnostic("Thread: " + thread.getName());
            appendDiagnostic(Log.getStackTraceString(error));
            Log.e(TAG, "Uncaught application exception", error);
            if (previousCrashHandler != null) {
                previousCrashHandler.uncaughtException(thread, error);
            }
        });
    }

    private void appendDiagnostic(String message) {
        synchronized (writerLock) {
            if (writer == null) return;
            try {
                writer.write(message == null ? "null" : message);
                writer.newLine();
                writer.flush();
            } catch (IOException error) {
                Log.e(TAG, "Failed writing diagnostic entry", error);
            }
        }
    }

    private void pruneOldLogs(File directory) {
        File[] files = directory.listFiles((dir, name) -> name.startsWith("reactor_") && name.endsWith(".log"));
        if (files == null || files.length <= KEEP_LOG_FILES) return;
        java.util.Arrays.sort(files, (a, b) -> Long.compare(a.lastModified(), b.lastModified()));
        int removeCount = files.length - KEEP_LOG_FILES + 1;
        for (int i = 0; i < removeCount; i++) {
            if (!files[i].equals(currentLogFile)) files[i].delete();
        }
    }

    @Override
    public void onTerminate() {
        capturing = false;
        java.lang.Process process = logcatProcess;
        if (process != null) process.destroy();
        synchronized (writerLock) {
            if (writer != null) {
                try {
                    writer.flush();
                    writer.close();
                } catch (IOException ignored) { }
                writer = null;
            }
        }
        super.onTerminate();
    }
}
