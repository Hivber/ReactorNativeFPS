#include "shadow_map.h"
#include <GLES3/gl3.h>
#include <android/log.h>

namespace {
constexpr GLsizei kShadowSize = 2048;
GLuint gFramebuffer = 0;
GLuint gDepthTexture = 0;
bool gReady = false;
}

bool shadowMapInit() {
    if (gReady) return true;
    glGenTextures(1, &gDepthTexture);
    glBindTexture(GL_TEXTURE_2D, gDepthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, kShadowSize, kShadowSize,
                 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

    glGenFramebuffers(1, &gFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                           gDepthTexture, 0);
    const GLenum noColor = GL_NONE;
    glDrawBuffers(1, &noColor);
    glReadBuffer(GL_NONE);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        __android_log_print(ANDROID_LOG_ERROR, "ReactorFPS-Shadow",
                            "shadow framebuffer incomplete: 0x%x", status);
        glDeleteFramebuffers(1, &gFramebuffer);
        glDeleteTextures(1, &gDepthTexture);
        gFramebuffer = 0;
        gDepthTexture = 0;
        return false;
    }
    gReady = true;
    return true;
}

void shadowMapBegin(int screenWidth, int screenHeight) {
    if (!gReady) return;
    glBindFramebuffer(GL_FRAMEBUFFER, gFramebuffer);
    glViewport(0, 0, kShadowSize, kShadowSize);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
    (void)screenWidth;
    (void)screenHeight;
}

void shadowMapEnd(int screenWidth, int screenHeight) {
    if (!gReady) return;
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);
}

unsigned int shadowMapTexture() { return gReady ? gDepthTexture : 0; }
