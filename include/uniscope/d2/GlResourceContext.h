#ifndef UNISCOPE_D2_GL_RESOURCE_CONTEXT_H
#define UNISCOPE_D2_GL_RESOURCE_CONTEXT_H

#include <cstdint>

namespace uniscope::d2 {

#if defined(__ANDROID__)
// GL work and Android EGL lifecycle events run on the same render thread.
extern thread_local std::uint64_t glContextGeneration;
bool hasCurrentGlContext();
#else
inline constexpr bool hasCurrentGlContext() { return true; }
#endif

class GlResourceContext {
public:
#if defined(__ANDROID__)
    bool matches() const { return generation_ == glContextGeneration; }
    bool canDelete() const { return matches() && hasCurrentGlContext(); }

private:
    std::uint64_t generation_ = glContextGeneration;
#else
    constexpr bool matches() const { return true; }
    constexpr bool canDelete() const { return true; }
#endif
};

} // namespace uniscope::d2

#endif
