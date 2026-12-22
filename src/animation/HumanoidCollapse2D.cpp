/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */

#include "uniscope/d2/HumanoidCollapse2D.h"

#include "uniscope/d2/AnimationClip.h"
#include "uniscope/d2/Skeleton.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace uniscope::d2 {
namespace {

constexpr float kPi = 3.14159265359f;
constexpr float kDegrees = kPi / 180.0f;
constexpr float kDuration = 1.45f;

// Pelvis, lumbar spine through head, right then left arm, right then left leg.
// Every angle is a world direction in degrees. Elbows and knees are authored
// together with their parents so that a bend reads the same on each body size.
constexpr std::array<const char*, 18> kJoints{{
    "pelvis", "spine_low", "spine_mid", "chest", "neck", "head",
    "upper_arm_r", "forearm_r", "hand_r", "upper_arm_l", "forearm_l", "hand_l",
    "thigh_r", "shin_r", "foot_r", "thigh_l", "shin_l", "foot_l",
}};

struct Pose {
    float time;
    float travel; // fraction of the bind pelvis-to-floor distance
    std::array<float, kJoints.size()> angle;
};

constexpr Pose kSide[] = {
    {0.00f, 0.00f, {0, 89, 89, 88, 88, 88,  -86,-82,-78, -86,-82,-80,   -90,-92,-3, -89,-93,-2}},
    {0.13f, 0.01f, {-5, 84, 88, 92, 93, 92, -92,-87,-81, -87,-72,-68,  -69,-113,-4,-77,-105,-3}},
    {0.29f, 0.12f, {-13,72, 69, 66, 80, 91, -69,-51,-57, -99,-71,-62,  -38,-141,-22,-54,-122,-7}},
    {0.46f, 0.32f, {-27,50, 44, 37, 46, 63, -48,-38,-40, -117,-85,-82,-26,-159,-147,-51,-142,-125}},
    {0.62f, 0.56f, {-53,26, 21, 13, 19, 33, -55,-10,-26, -136,-103,-110,-75,-161,-155,-105,-151,-150}},
    {0.80f, 0.86f, {-81,5,  0, -5,-11, 6, -37, 22,  2, -153,-142,-142,-163,-176,-172,-151,-169,-167}},
    {0.94f, 0.91f, {-85,1, -4, -7,-12,-1, -29, 35, 14, -161,-150,-157,-173,-180,-177,-157,-174,-171}},
    {1.10f, 0.94f, {-77,8,  5,  1, -1, 8, -32, 26,  8, -154,-145,-151,-169,-177,-176,-155,-172,-170}},
    {kDuration,0.94f,{-79,6,  3,  0, -2, 5, -31, 25,  6, -155,-145,-152,-170,-178,-176,-155,-173,-170}},
};

// Head-on, forward depth does not project onto the screen. The weight gives
// way on the right knee, then travels over the right hip and shoulder.
constexpr Pose kFront[] = {
    {0.00f, 0.00f, {0, 89, 89, 88, 88, 88, -94,-93,-92, -86,-87,-88, -91,-91,-55,-89,-89,-125}},
    {0.13f,-0.01f, {4, 96, 94, 91, 90, 89, -99,-96,-96, -84,-72,-79,-103,-81,-57,-83,-98,-120}},
    {0.29f,-0.13f, {14,109,113,112,101, 95, -119,-109,-100,-65,-48,-66,-118,-79,-72,-76,-105,-98}},
    {0.46f,-0.31f, {29,132,138,146,133,116, -137,-127,-120,-35,-37,-57,-97,-62,-53,-71,-82,-95}},
    {0.62f,-0.53f, {55,157,164,169,156,143, -149,-169,-149,-29,-13,-27,-34,-41,-40,-46,-59,-49}},
    {0.80f,-0.78f, {79,175,181,185,193,178, -145, 149, 172, -36,-4,-10,-9,-5,-7,-23,-14,-17}},
    {0.94f,-0.84f, {85,179,184,187,195,183, -151,137,159, -29, 6, 2, -5,-1,-4,-19,-8,-10}},
    {1.10f,-0.87f, {78,172,177,181,185,173, -151,148,166, -35,-2,-6, -8,-4,-7,-22,-12,-14}},
    {kDuration,-0.87f,{80,174,177,182,187,177,-151,147,164, -34,-1,-6, -8,-4,-7,-22,-12,-14}},
};

float tipY(const Skeleton2D& rig, int index) {
    float x, y;
    rig.worldPoint(index, 1.0f, x, y);
    return y;
}

float interpolateAngle(float from, float to, float weight) {
    return from + std::remainder(to - from, 360.0f) * weight;
}

} // namespace

void buildHumanoidCollapse2D(AnimationClip2D& clip, const Skeleton2D& skeleton, CollapseView2D view) {
    clip = {};
    clip.setName(view == CollapseView2D::Side ? "death"
        : view == CollapseView2D::Front ? "death_front" : "death_back");
    clip.setLooping(false);
    clip.setDuration(kDuration);

    Skeleton2D rig = skeleton;
    rig.resetToRestPose();
    rig.solve();
    std::array<int, kJoints.size()> joints{};
    std::transform(kJoints.begin(), kJoints.end(), joints.begin(),
        [&](const char* name) { return rig.findBone(name); });
    const int pelvis = joints[0];
    const int leftFoot = joints[17];
    if (pelvis < 0 || leftFoot < 0) {
        return;
    }
    const float floor = tipY(rig, leftFoot);
    const float legHeight = std::max(0.001f, rig.worldTransform(pelvis).y - floor);
    const bool headOn = view != CollapseView2D::Side;
    const float mirror = view == CollapseView2D::Back ? -1.0f : 1.0f;
    const Pose* poses = headOn ? kFront : kSide;
    const int clavicleL = rig.findBone("clavicle_l");
    const int clavicleR = rig.findBone("clavicle_r");
    std::vector<float> worldAngles(rig.boneCount());
    // Lower shell extents keep the bracing hand, shoulder and head above the
    // floor as the lowest contact transfers from soles through knee to flank.
    constexpr std::array<float, kJoints.size()> contactRadius{{
        .08f,.08f,.09f,.10f,.06f,.09f, .06f,.04f,.03f,.06f,.04f,.03f,
        .06f,.045f,0.0f,.06f,.045f,0.0f,
    }};
    const int samples = static_cast<int>(std::ceil(kDuration * 60.0f));
    int stage = 0;
    for (int sample = 0; sample <= samples; ++sample) {
        const float time = kDuration * static_cast<float>(sample) / static_cast<float>(samples);
        while (time > poses[stage + 1].time && stage + 2 < static_cast<int>(std::size(kSide))) {
            ++stage;
        }
        const Pose& a = poses[stage];
        const Pose& b = poses[stage + 1];
        const float phase = std::clamp((time - a.time) / (b.time - a.time), 0.0f, 1.0f);
        // Blend the first buckle and final compression; the fall itself
        // moves through its authored marks without stopping at each key.
        const float weight = stage < 2 || stage >= 5 ? phase * phase * (3.0f - 2.0f * phase) : phase;
        for (std::size_t i = 0; i < worldAngles.size(); ++i) {
            const int parent = rig.bone(i).parent;
            worldAngles[i] = rig.bindPose(static_cast<int>(i)).rotation
                + (parent >= 0 ? worldAngles[parent] : 0.0f);
            const auto joint = std::find(joints.begin(), joints.end(), static_cast<int>(i));
            if (joint != joints.end()) {
                const auto slot = static_cast<std::size_t>(joint - joints.begin());
                const float degrees = interpolateAngle(a.angle[slot], b.angle[slot], weight);
                worldAngles[i] = (mirror < 0.0f && slot != 0 ? 180.0f - degrees : mirror * degrees) * kDegrees;
            } else if (static_cast<int>(i) == clavicleL || static_cast<int>(i) == clavicleR) {
                // Clavicles ride the chest so the arms rotate with the rib cage.
                worldAngles[i] = worldAngles[parent] - kPi;
            }
            const auto& bind = rig.bindPose(static_cast<int>(i));
            float x = bind.x;
            float y = bind.y;
            if (static_cast<int>(i) == pelvis) {
                x += mirror * legHeight * (a.travel + (b.travel - a.travel) * weight);
            } else if (headOn && (static_cast<int>(i) == clavicleL || static_cast<int>(i) == clavicleR)) {
                x = legHeight * 0.10f;
                y = (static_cast<int>(i) == clavicleL ? -mirror : mirror) * legHeight * 0.21f;
            } else if (headOn && (static_cast<int>(i) == joints[12] || static_cast<int>(i) == joints[15])) {
                x = (static_cast<int>(i) == joints[12] ? -mirror : mirror) * legHeight * 0.09f;
            }
            rig.setLocalTransform(static_cast<int>(i), x, y,
                worldAngles[i] - (parent >= 0 ? worldAngles[parent] : 0.0f));
        }
        rig.solve();
        float contact = std::numeric_limits<float>::max();
        for (std::size_t slot = 0; slot < joints.size(); ++slot) {
            const int joint = joints[slot];
            if (joint >= 0) {
                const auto& world = rig.worldTransform(joint);
                const float radius = contactRadius[slot] * legHeight * std::abs(world.cosAngle);
                contact = std::min(contact, std::min(world.y, tipY(rig, joint)) - radius);
            }
        }
        // Keep the anatomical floor; the changing support point provides
        // the root drop and the small rebound as weight shifts on contact.
        for (std::size_t i = 0; i < rig.boneCount(); ++i) {
            const int index = static_cast<int>(i);
            if (index != clavicleL && index != clavicleR
                && std::find(joints.begin(), joints.end(), index) == joints.end()) {
                continue;
            }
            const auto& bone = rig.bone(i);
            const float y = bone.localY + (index == pelvis ? floor - contact : 0.0f);
            clip.addKeyframe({time, index, bone.localX, y, bone.rotation,
                bone.scaleX, bone.scaleY, KeyframeCurve::Linear});
        }
    }
    clip.setDuration(kDuration);
    clip.sort();
}

} // namespace uniscope::d2
