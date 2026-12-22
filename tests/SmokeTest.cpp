/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/d2/Device.h"
#include "uniscope/d2/DeviceConfig.h"

#include <cstdio>
#include <filesystem>
#include <vector>

namespace {

// The build copies shaders/ next to the executable, while a source checkout
// keeps them at the repository root. Find the directory that actually holds
// shaders/rect2d.vert instead of hard-coding the old in-tree "libs" layout:
// searching from the executable's own directory also works when the test is
// launched from a different working directory.
std::string findAssetRoot(const char* argv0) {
    namespace fs = std::filesystem;

    const auto hasShaders = [](const fs::path& dir) {
        std::error_code error;
        return fs::exists(dir / "shaders" / "rect2d.vert", error);
    };

    std::vector<fs::path> starts;
    starts.push_back(fs::current_path());
    if (argv0 != nullptr) {
        std::error_code error;
        const fs::path exe = fs::absolute(fs::u8path(argv0), error);
        if (!error && exe.has_parent_path()) {
            starts.push_back(exe.parent_path());
        }
    }

    for (const fs::path& start : starts) {
        fs::path cursor = start;
        for (int depth = 0; depth < 8; ++depth) {
            if (hasShaders(cursor)) {
                return cursor.u8string();
            }
            if (!cursor.has_parent_path()) {
                break;
            }
            cursor = cursor.parent_path();
        }
    }
    return fs::current_path().u8string();
}

} // namespace

int main(int argc, char** argv) {
    uniscope::d2::DeviceConfig config;
    config.title = "Uniscope2D-Smoke";
    config.width = 960;
    config.height = 540;
    config.visible = false;
    config.assetRoot = findAssetRoot(argc > 0 ? argv[0] : nullptr);

    uniscope::d2::Device device(config);
    if (!device.valid()) {
        std::fprintf(stderr, "Uniscope2D-Smoke: device init failed\n");
        return 1;
    }

    const float aspect = device.framebufferAspect();
    device.beginFrame();
    device.context().beginRectBatch(aspect);
    device.context().drawRect(0.0f, 0.0f, 0.4f, 0.25f, aspect, 0.2f, 0.6f, 0.9f);
    device.context().drawRectAlpha(0.3f, -0.2f, 0.2f, 0.1f, aspect, 0.9f, 0.4f, 0.2f, 0.7f);
    device.context().flushRectBatch();
    device.endFrame();
    device.present();

    if (device.shouldClose()) {
        return 0;
    }
    std::fprintf(stdout, "Uniscope2D-Smoke: ok\n");
    return 0;
}
