#pragma once
#include <jni.h>

// Native OpenGL ES overlay and hit testing for the single-player cheat console.
bool cheatConsoleSetFontAtlas(JNIEnv* env, jobject bitmap);
void cheatConsoleDraw(int width, int height, bool open, int flags, bool spawnPage, const float* rocketVisuals, int rocketCount);
int cheatConsoleHit(float x, float y, int width, int height, bool spawnPage);
