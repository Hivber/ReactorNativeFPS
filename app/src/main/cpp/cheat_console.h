#pragma once

// Native OpenGL ES overlay and hit testing for the single-player cheat console.
void cheatConsoleDraw(int width, int height, bool open, int flags);
int cheatConsoleHit(float x, float y, int width, int height);
