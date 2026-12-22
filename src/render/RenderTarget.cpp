/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/d2/RenderTarget.h"

#include "GlCompat.h"

#include <algorithm>

namespace uniscope::d2 {

namespace {

class FramebufferBindings {
public:
    FramebufferBindings() {
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_);
    }

    ~FramebufferBindings() {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(draw_));
        glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(read_));
    }

    FramebufferBindings(const FramebufferBindings&) = delete;
    FramebufferBindings& operator=(const FramebufferBindings&) = delete;

private:
    GLint draw_ = 0;
    GLint read_ = 0;
};

GLenum glInternalFormat(RenderTargetFormat format) {
    switch (format) {
        case RenderTargetFormat::Rgba8: return GL_RGBA8;
        case RenderTargetFormat::R8:    return GL_R8;
    }
    return GL_RGBA8;
}

GLenum glFormat(RenderTargetFormat format) {
    switch (format) {
        case RenderTargetFormat::Rgba8: return GL_RGBA;
        case RenderTargetFormat::R8:    return GL_RED;
    }
    return GL_RGBA;
}

} // namespace

RenderTarget::~RenderTarget() {
    destroy();
}

bool RenderTarget::create(int width, int height, RenderTargetFormat format, int samples) {
    destroy();
    if (width <= 0 || height <= 0) {
        return false;
    }

    // Clamp samples to a sane range; 0 or 1 means single-sampled.
    const int requestedSamples = std::max(0, samples);
    const bool useMultisample = requestedSamples > 1;
    if (useMultisample) {
        GLint maxSamples = 0;
        glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
        if (requestedSamples > maxSamples) {
            return false;
        }
    }

    const FramebufferBindings previous;
    resourceContext_ = GlResourceContext{};
    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);

    // Colour texture: always created, serves as the resolve target when MSAA is used,
    // or as the draw surface itself when single-sampled.
    glGenTextures(1, &colorTexture_);
    glBindTexture(GL_TEXTURE_2D, colorTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, glInternalFormat(format), width, height, 0, glFormat(format), GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (useMultisample) {
        // Multisampled renderbuffer is the actual draw surface.
        glGenRenderbuffers(1, &multisampleRbo_);
        glBindRenderbuffer(GL_RENDERBUFFER, multisampleRbo_);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, requestedSamples, glInternalFormat(format), width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, multisampleRbo_);
    } else {
        // Single-sampled: the texture *is* the draw surface.
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture_, 0);
    }

    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (complete && useMultisample) {
        // Attach and validate the resolve destination once, at allocation.
        glGenFramebuffers(1, &resolveFbo_);
        glBindFramebuffer(GL_FRAMEBUFFER, resolveFbo_);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture_, 0);
        complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (!complete) {
        destroy();
        return false;
    }

    width_ = width;
    height_ = height;
    samples_ = useMultisample ? requestedSamples : 0;
    format_ = format;
    return true;
}

void RenderTarget::destroy() {
    if ((multisampleRbo_ != 0 || resolveFbo_ != 0 || colorTexture_ != 0 || fbo_ != 0)
        && resourceContext_.canDelete()) {
        if (multisampleRbo_ != 0) {
            glDeleteRenderbuffers(1, &multisampleRbo_);
        }
        if (resolveFbo_ != 0) {
            glDeleteFramebuffers(1, &resolveFbo_);
        }
        if (colorTexture_ != 0) {
            glDeleteTextures(1, &colorTexture_);
        }
        if (fbo_ != 0) {
            glDeleteFramebuffers(1, &fbo_);
        }
    }
    multisampleRbo_ = 0;
    resolveFbo_ = 0;
    colorTexture_ = 0;
    fbo_ = 0;
    width_ = 0;
    height_ = 0;
    samples_ = 0;
    format_ = RenderTargetFormat::Rgba8;
}

void RenderTarget::bind() const {
    if (!resourceContext_.matches()) {
        return;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, width_, height_);
}

void RenderTarget::bindForDrawing() const {
    if (!resourceContext_.matches()) {
        return;
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo_);
    glViewport(0, 0, width_, height_);
}

void RenderTarget::unbind(int screenWidth, int screenHeight) const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);
}

void RenderTarget::resolve() const {
    // No-op for single-sampled targets.
    if (!valid() || samples_ <= 1 || resolveFbo_ == 0 || multisampleRbo_ == 0) {
        return;
    }

    const FramebufferBindings previous;
    // The destination texture was attached when the target was created.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo_);       // source: multisample RBO
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolveFbo_); // dest: colour texture

    glReadBuffer(GL_COLOR_ATTACHMENT0);
    GlDrawBufferColorAttachment0();

    const bool clipped = glIsEnabled(GL_SCISSOR_TEST) == GL_TRUE;
    if (clipped) {
        glDisable(GL_SCISSOR_TEST);
    }
    glBlitFramebuffer(
        0, 0, width_, height_,
        0, 0, width_, height_,
        GL_COLOR_BUFFER_BIT,
        GL_NEAREST // Resolve uses nearest; the texture's own filter handles magnification.
    );

    if (clipped) {
        glEnable(GL_SCISSOR_TEST);
    }
}

} // namespace uniscope::d2
