package com.terracore.reactor;

/**
 * Pure state gate for the loading screen. Completion requires both real resource
 * completion (progress >= 100) and a submitted first-frame notification.
 * A watchdog failure is diagnostic only and never synthesizes first-frame readiness.
 */
final class StartupGate {
    private boolean firstFrameReady;
    private boolean failed;

    void markFirstFrameReady() {
        firstFrameReady = true;
    }

    void markFailed() {
        failed = true;
    }

    boolean shouldWaitForFirstFrame() {
        return !firstFrameReady && !failed;
    }

    boolean isFirstFrameReady() {
        return firstFrameReady;
    }

    boolean isFailed() {
        return failed;
    }

    boolean isComplete(int progress) {
        return progress >= 100 && firstFrameReady && !failed;
    }
}
