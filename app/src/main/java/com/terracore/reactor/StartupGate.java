package com.terracore.reactor;

/** Pure state gate: loading completes only after real progress and first-frame readiness. */
final class StartupGate {
    private boolean firstFrameReady;
    private boolean failed;

    void markFirstFrameReady() { firstFrameReady = true; }
    void markFailed() { failed = true; }
    boolean shouldWaitForFirstFrame() { return !firstFrameReady && !failed; }
    boolean isFirstFrameReady() { return firstFrameReady; }
    boolean isFailed() { return failed; }
    boolean isComplete(int progress) { return progress >= 100 && firstFrameReady && !failed; }
}
