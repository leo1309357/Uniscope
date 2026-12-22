/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_VIDEO_VIDEO_PLAYER_H
#define UNISCOPE_VIDEO_VIDEO_PLAYER_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace uniscope::d2 {
class Renderer2D;
}

namespace uniscope::video {

// What the opened file offers. Filled in by open(); all values are zero / false
// when no file is open.
struct VideoInfo {
    int width = 0;
    int height = 0;
    // Container duration in seconds; 0 when the container does not report one.
    double durationSeconds = 0.0;
    // Average frame rate guessed from the stream; 0 when unknown.
    double frameRate = 0.0;
    // True when an audio stream was found and its decoder opened.
    bool hasAudio = false;
    // The audio PCM handed out by readAudioPcm() is always interleaved signed
    // 16-bit little-endian at this rate and channel count (stereo), regardless
    // of the file's native layout.
    int pcmSampleRate = 48000;
    int pcmChannels = 2;
};

// The most recently displayed video frame, decoded to RGBA8 (tightly packed,
// 4 bytes per pixel, top-down row order). The pointer stays valid until the
// next update(), seek() or close() replaces or drops the frame.
struct VideoFrame {
    const std::uint8_t* rgba = nullptr;
    int width = 0;
    int height = 0;
    double ptsSeconds = 0.0;
};

// Software video / audio decoder for local media files, backed by FFmpeg
// shared libraries (LGPL, dynamically linked; see 3rdParty/ffmpeg/README.md).
//
// The player is single-threaded and has no clock of its own: the host calls
// update(deltaSeconds) once per frame with its frame delta, then either draws
// the current frame or pulls decoded audio with readAudioPcm(). No decoding
// happens in draw() or readAudioPcm().
//
// Typical per-frame use:
//
//     player.update(frameDelta);                 // advances clock + decodes
//     player.draw(renderer, x, y, hw, hh, aspect);
//     while (player.bufferedAudioFrames() > 0)
//         frames = player.readAudioPcm(pcm, capacity);   // feed audio device
//
// When built without UNISCOPE2D_HAS_VIDEO (or when the FFmpeg libraries were
// not found at configure time) supported() returns false and open() fails with
// a descriptive error; the class otherwise behaves as an empty player.
class VideoPlayer {
public:
    VideoPlayer();
    ~VideoPlayer();

    VideoPlayer(VideoPlayer&& other) noexcept;
    VideoPlayer& operator=(VideoPlayer&& other) noexcept;
    VideoPlayer(const VideoPlayer&) = delete;
    VideoPlayer& operator=(const VideoPlayer&) = delete;

    // True when this build linked the FFmpeg video backend.
    static bool supported();
    // e.g. "FFmpeg 8.1" (backend built in) or "unavailable".
    static const char* backendVersion();

    // Opens a local file (UTF-8 path; on Android a filesystem path, not an APK
    // asset). Closes any previously opened file first. On failure returns false
    // and, when given, fills `error` with the reason; the player is left closed.
    // The player starts paused on the first frame; call play() to start it.
    bool open(const std::string& path, std::string* error = nullptr);
    void close();
    bool isOpen() const;

    const VideoInfo& info() const;

    void play();
    void pause();
    void setPaused(bool paused);
    bool paused() const;
    // True while playing and not at the end.
    bool playing() const;
    // True once playback reached the end without looping (play() restarts).
    bool finished() const;

    void setLooping(bool looping);
    bool looping() const;

    // Advances playback by deltaSeconds of host time and decodes as needed.
    // A non-positive delta does not advance the clock but still decodes the
    // frame at the current position (which is what makes a seek while paused
    // show the new frame). Call after open(), seek() and play() changes.
    void update(double deltaSeconds);

    // Jumps to `seconds` (clamped to [0, duration]); a seek while paused keeps
    // the player paused. Fails silently on a closed player or seek error, in
    // which case the old position and frame are kept.
    void seek(double seconds);
    void seekRelative(double deltaSeconds);

    // Playback clock in seconds.
    double position() const;
    double duration() const;

    // Pulls up to maxFrames stereo S16 frames from the decoded audio buffer
    // into `out` (interleaved left/right, so 2 * maxFrames samples). Returns the
    // number of frames written. Audio decoded ahead of the playback clock is
    // buffered up to roughly one second; if the host does not drain it, newer
    // audio is dropped rather than growing without bound.
    std::size_t readAudioPcm(std::int16_t* out, std::size_t maxFrames);
    std::size_t bufferedAudioFrames() const;
    // Discards buffered audio (for example after stopping the audio device).
    void clearAudioBuffer();

    // The currently displayed frame, or nullptr before the first frame.
    const VideoFrame* currentFrame() const;

    // Uploads the current frame to a GPU texture if it changed and draws it as
    // a textured rectangle (same coordinate convention as drawTexturedRect).
    // Requires a current GL context on the calling thread. Does not advance the
    // clock and does not decode.
    bool draw(
        d2::Renderer2D& renderer,
        float x,
        float y,
        float halfWidth,
        float halfHeight,
        float framebufferAspect,
        float alpha = 1.0f) const;

    // GL texture id / dimensions of the last frame drawn, 0 when no texture has
    // been uploaded yet (or the GL context was lost on Android).
    unsigned int textureId() const;
    int textureWidth() const;
    int textureHeight() const;

    // Last error reported by open() or decoding; empty after a clean close.
    const std::string& lastError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace uniscope::video

#endif
