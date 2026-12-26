package com.terracore.reactor;

import org.junit.Test;
import static org.junit.Assert.*;

public final class StartupGateTest {
    @Test public void progressAloneCannotCompleteLoading() {
        StartupGate gate = new StartupGate();
        assertFalse(gate.isComplete(100));
        assertTrue(gate.shouldWaitForFirstFrame());
    }

    @Test public void firstFrameAloneCannotCompleteLoading() {
        StartupGate gate = new StartupGate();
        gate.markFirstFrameReady();
        assertFalse(gate.isComplete(99));
        assertFalse(gate.shouldWaitForFirstFrame());
    }

    @Test public void completionRequiresProgressAndFirstFrame() {
        StartupGate gate = new StartupGate();
        gate.markFirstFrameReady();
        assertTrue(gate.isComplete(100));
    }

    @Test public void watchdogFailureNeverFakesFirstFrameOrCompletion() {
        StartupGate gate = new StartupGate();
        gate.markFailed();
        assertFalse(gate.isFirstFrameReady());
        assertFalse(gate.shouldWaitForFirstFrame());
        assertFalse(gate.isComplete(100));
    }

    @Test public void lateFirstFrameCannotOverrideLatchedFailure() {
        StartupGate gate = new StartupGate();
        gate.markFailed();
        gate.markFirstFrameReady();
        assertTrue(gate.isFirstFrameReady());
        assertFalse(gate.isComplete(100));
    }
}
