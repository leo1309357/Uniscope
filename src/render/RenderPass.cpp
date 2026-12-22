/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/d2/RenderPass.h"

#include "uniscope/d2/Context2D.h"
#include "Renderer2D.h"

#include <optional>

namespace uniscope::d2 {

namespace {

class FramebufferScope {
public:
    FramebufferScope() {
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_);
        glGetIntegerv(GL_VIEWPORT, viewport_);
        glGetIntegerv(GL_SCISSOR_BOX, scissor_);
        clipped_ = glIsEnabled(GL_SCISSOR_TEST) == GL_TRUE;
    }

    ~FramebufferScope() {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(draw_));
        glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(read_));
        glViewport(viewport_[0], viewport_[1], viewport_[2], viewport_[3]);
        glScissor(scissor_[0], scissor_[1], scissor_[2], scissor_[3]);
        if (clipped_) {
            glEnable(GL_SCISSOR_TEST);
        } else {
            glDisable(GL_SCISSOR_TEST);
        }
    }

    FramebufferScope(const FramebufferScope&) = delete;
    FramebufferScope& operator=(const FramebufferScope&) = delete;

private:
    GLint draw_ = 0;
    GLint read_ = 0;
    GLint viewport_[4]{};
    GLint scissor_[4]{};
    bool clipped_ = false;
};

} // namespace

void RenderPass::executeToScreen(Context2D& context, const DrawFn& draw) {
    execute(context, nullptr, draw);
}

void RenderPass::executeToTarget(RenderTarget& target, Context2D& context, const DrawFn& draw) {
    stats_.drawCalls = 0;
    if (target.valid()) {
        execute(context, &target, draw);
    }
}

void RenderPass::execute(Context2D& context, RenderTarget* target, const DrawFn& draw) {
    Renderer2D& renderer = context.renderer();
    const bool nested = renderer.renderPassDepth_ != 0;
    std::optional<FramebufferScope> framebuffer;
    if (target != nullptr || nested) {
        framebuffer.emplace();
    }
    const bool resumeSprites = renderer.batchActive_;
    const bool resumeRects = renderer.rectBatchActive_;
    const bool suspendTextFlush = renderer.sdfFlushSuspended_;
    const bool additive = renderer.spriteAdditive_;
    const float spriteAspect = renderer.batchAspect_;
    const float rectAspect = renderer.rectBatchAspect_;
    const auto* shadowCasters = renderer.shadowCasters_;
    const auto* contactCasters = renderer.contactShadowCasters_;
    const float contactAlpha = renderer.contactShadowAlpha_;
    if (framebuffer) {
        renderer.flushPendingBatches(BatchBreak::Target);
        renderer.noteRenderTargetChanged();
    }
    if (target != nullptr) {
        target->bind();
    }

    ++renderer.renderPassDepth_;
    if (nested) {
        renderer.sdfFlushSuspended_ = false;
        renderer.shadowCasters_ = nullptr;
        renderer.contactShadowCasters_ = nullptr;
        renderer.contactShadowAlpha_ = 0.0f;
        renderer.cachedShadowWidth_ = 0;
        Renderer2D::clearFrameColor();
    } else {
        context.beginFrame();
    }
    const std::uint64_t before = renderer.renderMetrics().drawCalls;
    const auto finish = [&] {
        --renderer.renderPassDepth_;
        if (nested) {
            renderer.flushPendingBatches(BatchBreak::Target);
            renderer.batchActive_ = resumeSprites;
            renderer.rectBatchActive_ = resumeRects;
            renderer.sdfFlushSuspended_ = suspendTextFlush;
            renderer.spriteAdditive_ = additive;
            renderer.batchAspect_ = spriteAspect;
            renderer.rectBatchAspect_ = rectAspect;
            renderer.shadowCasters_ = shadowCasters;
            renderer.contactShadowCasters_ = contactCasters;
            renderer.contactShadowAlpha_ = contactAlpha;
            renderer.cachedShadowWidth_ = 0;
        } else {
            context.endFrame();
        }
        stats_.drawCalls = static_cast<int>(renderer.renderMetrics().drawCalls - before);
        if (framebuffer) {
            renderer.noteRenderTargetChanged();
        }
    };
    try {
        if (draw) {
            draw(context);
        }
    } catch (...) {
        finish();
        throw;
    }
    finish();
}

} // namespace uniscope::d2
