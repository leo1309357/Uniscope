#ifndef UNISCOPE_D2_HUMANOID_COLLAPSE_2D_H
#define UNISCOPE_D2_HUMANOID_COLLAPSE_2D_H

namespace uniscope::d2 {

class AnimationClip2D;
class Skeleton2D;

enum class CollapseView2D { Side, Front, Back };

// One-shot asset for humanoid rigs with pelvis, spine, arm and leg chains.
// The keys are baked against the target rig's bind lengths and foot line.
void buildHumanoidCollapse2D(AnimationClip2D& clip, const Skeleton2D& skeleton, CollapseView2D view);

inline constexpr float kHumanoidCollapseAirborneHold = 0.27f;

} // namespace uniscope::d2

#endif
