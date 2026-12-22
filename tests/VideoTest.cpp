/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

// VideoPlayer self-check.
//
// Builds a tiny AVI (5 solid-colour MPEG-4 frames at 10 fps plus a mono
// 44.1 kHz PCM tone) with the FFmpeg encoding API, then drives VideoPlayer
// through open / play / pause / seek / loop / finish and audio draining. No GL
// context is needed: only decoding, timing and PCM conversion are checked.

#include "uniscope/video/VideoPlayer.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libavutil/frame.h>
#include <libavutil/samplefmt.h>
}

namespace {

int gFailures = 0;

bool check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "video check failed: %s\n", message);
        ++gFailures;
    }
    return condition;
}

void writeEncoderPackets(AVFormatContext* out, AVCodecContext* context, AVStream* stream) {
    AVPacket* packet = av_packet_alloc();
    if (packet == nullptr) {
        return;
    }
    for (;;) {
        const int result = avcodec_receive_packet(context, packet);
        if (result < 0) {
            break;
        }
        packet->stream_index = stream->index;
        av_packet_rescale_ts(packet, context->time_base, stream->time_base);
        av_interleaved_write_frame(out, packet);
        av_packet_unref(packet);
    }
    av_packet_free(&packet);
}

bool writeTestVideo(const std::string& path) {
    AVFormatContext* out = nullptr;
    if (avformat_alloc_output_context2(&out, nullptr, "avi", path.c_str()) < 0 || out == nullptr) {
        return false;
    }

    const AVCodec* videoEncoder = avcodec_find_encoder_by_name("mpeg4");
    const AVCodec* audioEncoder = avcodec_find_encoder_by_name("pcm_s16le");
    if (videoEncoder == nullptr || audioEncoder == nullptr) {
        avformat_free_context(out);
        return false;
    }

    constexpr int kWidth = 64;
    constexpr int kHeight = 48;
    constexpr int kFrameCount = 5;
    constexpr int kAudioRate = 44100;
    constexpr int kAudioFramesPerVideoFrame = kAudioRate / 10;

    AVCodecContext* videoContext = avcodec_alloc_context3(videoEncoder);
    AVCodecContext* audioContext = avcodec_alloc_context3(audioEncoder);
    AVStream* videoStream = avformat_new_stream(out, nullptr);
    AVStream* audioStream = avformat_new_stream(out, nullptr);
    bool ok = videoContext != nullptr && audioContext != nullptr
        && videoStream != nullptr && audioStream != nullptr;
    int headerWritten = 0;
    if (ok) {
        videoContext->width = kWidth;
        videoContext->height = kHeight;
        videoContext->pix_fmt = AV_PIX_FMT_YUV420P;
        videoContext->time_base = {1, 10};
        videoContext->framerate = {10, 1};
        videoContext->gop_size = 1;
        videoContext->max_b_frames = 0;
        videoContext->bit_rate = 400000;
        ok = avcodec_open2(videoContext, videoEncoder, nullptr) >= 0
            && avcodec_parameters_from_context(videoStream->codecpar, videoContext) >= 0;
        videoStream->time_base = videoContext->time_base;

        audioContext->sample_rate = kAudioRate;
        audioContext->sample_fmt = AV_SAMPLE_FMT_S16;
        av_channel_layout_default(&audioContext->ch_layout, 1);
        audioContext->time_base = {1, kAudioRate};
        ok = ok && avcodec_open2(audioContext, audioEncoder, nullptr) >= 0
            && avcodec_parameters_from_context(audioStream->codecpar, audioContext) >= 0;
        audioStream->time_base = audioContext->time_base;
    }
    if (ok && !(out->oformat->flags & AVFMT_NOFILE)) {
        ok = avio_open(&out->pb, path.c_str(), AVIO_FLAG_WRITE) >= 0;
    }
    if (ok) {
        headerWritten = avformat_write_header(out, nullptr) >= 0;
        ok = headerWritten != 0;
    }

    AVFrame* videoFrame = av_frame_alloc();
    AVFrame* audioFrame = av_frame_alloc();
    ok = ok && videoFrame != nullptr && audioFrame != nullptr;
    if (ok) {
        videoFrame->format = AV_PIX_FMT_YUV420P;
        videoFrame->width = kWidth;
        videoFrame->height = kHeight;
        ok = av_frame_get_buffer(videoFrame, 0) >= 0;
    }
    if (ok) {
        audioFrame->format = AV_SAMPLE_FMT_S16;
        audioFrame->sample_rate = kAudioRate;
        av_channel_layout_default(&audioFrame->ch_layout, 1);
        audioFrame->nb_samples = kAudioFramesPerVideoFrame;
        ok = av_frame_get_buffer(audioFrame, 0) >= 0;
    }

    for (int frameIndex = 0; ok && frameIndex < kFrameCount; ++frameIndex) {
        if (av_frame_make_writable(videoFrame) < 0) {
            ok = false;
            break;
        }
        const int luma = 50 + frameIndex * 40;
        for (int y = 0; y < kHeight; ++y) {
            std::memset(videoFrame->data[0] + y * videoFrame->linesize[0], luma, kWidth);
        }
        for (int y = 0; y < kHeight / 2; ++y) {
            std::memset(videoFrame->data[1] + y * videoFrame->linesize[1], 128, kWidth / 2);
            std::memset(videoFrame->data[2] + y * videoFrame->linesize[2], 128, kWidth / 2);
        }
        videoFrame->pts = frameIndex;
        ok = avcodec_send_frame(videoContext, videoFrame) >= 0;
        if (ok) {
            writeEncoderPackets(out, videoContext, videoStream);
        }

        if (!ok) {
            break;
        }
        if (av_frame_make_writable(audioFrame) < 0) {
            ok = false;
            break;
        }
        auto* samples = reinterpret_cast<std::int16_t*>(audioFrame->data[0]);
        for (int i = 0; i < kAudioFramesPerVideoFrame; ++i) {
            const double t = static_cast<double>(i) / static_cast<double>(kAudioRate);
            samples[i] = static_cast<std::int16_t>(
                8000.0 * std::sin(2.0 * 3.14159265358979323846 * 440.0 * t));
        }
        audioFrame->pts = frameIndex * kAudioFramesPerVideoFrame;
        ok = avcodec_send_frame(audioContext, audioFrame) >= 0;
        if (ok) {
            writeEncoderPackets(out, audioContext, audioStream);
        }
    }

    if (ok) {
        if (avcodec_send_frame(videoContext, nullptr) >= 0) {
            writeEncoderPackets(out, videoContext, videoStream);
        }
        if (avcodec_send_frame(audioContext, nullptr) >= 0) {
            writeEncoderPackets(out, audioContext, audioStream);
        }
        av_write_trailer(out);
    }

    av_frame_free(&videoFrame);
    av_frame_free(&audioFrame);
    avcodec_free_context(&videoContext);
    avcodec_free_context(&audioContext);
    if (out->pb != nullptr) {
        avio_closep(&out->pb);
    }
    avformat_free_context(out);
    return ok;
}

int grayAt(const uniscope::video::VideoFrame* frame, int x, int y) {
    const std::uint8_t* pixel = frame->rgba
        + (static_cast<std::size_t>(y) * static_cast<std::size_t>(frame->width)
           + static_cast<std::size_t>(x))
            * 4u;
    return (static_cast<int>(pixel[0]) + pixel[1] + pixel[2]) / 3;
}

void runChecks(const std::string& directory) {
    using uniscope::video::VideoPlayer;

    check(VideoPlayer::supported(), "video backend should be compiled in for this test");
    check(VideoPlayer::backendVersion() != nullptr
              && std::strncmp(VideoPlayer::backendVersion(), "FFmpeg", 6) == 0,
        "backendVersion should report the FFmpeg version");

    const std::string mediaPath = directory + "/uniscope_video_test.avi";
    const std::string corruptPath = directory + "/uniscope_video_corrupt.bin";

    {
        VideoPlayer player;
        std::string error;
        check(!player.open(directory + "/does_not_exist_12345.avi", &error),
            "opening a missing file should fail");
        check(!error.empty(), "missing file should report an error");
        check(!player.isOpen(), "failed open must leave the player closed");
    }
    {
        std::FILE* corrupt = std::fopen(corruptPath.c_str(), "wb");
        if (corrupt != nullptr) {
            std::fputs("this is not a video file", corrupt);
            std::fclose(corrupt);
        }
        VideoPlayer player;
        std::string error;
        check(!player.open(corruptPath, &error), "opening a corrupt file should fail");
        check(!error.empty(), "corrupt file should report an error");
    }

    check(writeTestVideo(mediaPath), "could synthesize the test AVI");

    VideoPlayer player;
    std::string error;
    if (!check(player.open(mediaPath, &error), "open should succeed")) {
        std::fprintf(stderr, "open error: %s\n", error.c_str());
        return;
    }
    check(error.empty(), "successful open should clear the error string");
    check(player.isOpen(), "player should be open");
    check(player.info().width == 64 && player.info().height == 48,
        "video dimensions should match the fixture");
    check(player.info().durationSeconds > 0.4 && player.info().durationSeconds < 0.8,
        "duration should be about half a second");
    check(player.info().hasAudio, "fixture has an audio stream");
    check(player.info().pcmSampleRate == 48000 && player.info().pcmChannels == 2,
        "decoded audio format should be 48 kHz stereo");
    check(player.paused() && !player.playing() && !player.finished(),
        "a freshly opened player starts paused");

    const uniscope::video::VideoFrame* first = player.currentFrame();
    check(first != nullptr, "open should decode the first frame");
    if (first == nullptr) {
        return;
    }
    check(first->width == 64 && first->height == 48 && first->rgba != nullptr,
        "first frame should be RGBA at video size");
    check(first->rgba[3] == 255, "decoded RGBA should be opaque");
    const int darkGray = grayAt(first, 32, 24);

    player.play();
    check(player.playing(), "play should start playback");
    player.update(0.25);
    const uniscope::video::VideoFrame* mid = player.currentFrame();
    check(mid != nullptr, "update should keep a current frame");
    const int midGray = mid != nullptr ? grayAt(mid, 32, 24) : 0;
    check(midGray > darkGray + 30, "playback should advance to a brighter frame");
    check(std::fabs(player.position() - 0.25) < 1e-6, "position should follow update deltas");

    player.pause();
    const double pausedPosition = player.position();
    player.update(0.2);
    check(std::fabs(player.position() - pausedPosition) < 1e-9,
        "update must not advance a paused player");

    player.seek(0.3);
    player.update(0.0);
    check(std::fabs(player.position() - 0.3) < 0.02, "seek should update the position");
    const uniscope::video::VideoFrame* seeked = player.currentFrame();
    check(seeked != nullptr, "seek while paused should decode a frame");
    if (seeked != nullptr) {
        check(seeked->ptsSeconds > 0.2 && seeked->ptsSeconds < 0.35,
            "seeked frame should be the one shown around 0.3 s");
    }

    player.seek(-5.0);
    check(player.position() == 0.0, "negative seek should clamp to zero");
    player.seek(100.0);
    check(player.position() < player.info().durationSeconds,
        "seek past the end should clamp inside the file");

    // Audio is emitted while playing and can be drained in chunks.
    player.setLooping(false);
    player.clearAudioBuffer();
    player.seek(0.0);
    player.play();
    player.update(0.1);
    const std::size_t buffered = player.bufferedAudioFrames();
    check(buffered > 4000, "playing should decode audio ahead of the clock");
    std::vector<std::int16_t> pcm(4096 * 2, 0);
    const std::size_t readFrames = player.readAudioPcm(pcm.data(), 4096);
    check(readFrames > 0 && readFrames <= 4096, "readAudioPcm should return requested frames");
    bool nonZero = false;
    for (std::size_t i = 0; i < readFrames * 2; ++i) {
        if (pcm[i] != 0) {
            nonZero = true;
            break;
        }
    }
    check(nonZero, "audio PCM should contain the synthesized tone");
    check(player.bufferedAudioFrames() < buffered, "reading audio should drain the buffer");

    // Play to the end without looping.
    player.seek(0.2);
    player.play();
    player.update(0.5);
    check(player.finished(), "playing past the end should finish");
    check(!player.playing() && player.paused(), "a finished player is neither playing nor unpaused");

    // play() restarts a finished player from the beginning.
    player.play();
    check(!player.finished() && player.playing(), "play should restart a finished player");
    check(player.position() < 0.05, "restart should rewind near zero");

    // Looping wraps around instead of finishing.
    player.setLooping(true);
    check(player.looping(), "looping flag should be readable");
    player.play();
    player.update(0.6);
    check(!player.finished() && player.playing(), "looping playback should not finish");
    check(player.position() < player.info().durationSeconds,
        "looping playback should wrap the position back into the file");
    check(player.currentFrame() != nullptr, "looping playback should keep decoding frames");

    player.close();
    check(!player.isOpen(), "close should mark the player closed");
    check(player.currentFrame() == nullptr, "close should drop the current frame");
    check(player.info().width == 0 && player.info().height == 0,
        "close should reset info");
    check(player.lastError().empty(), "a clean close clears the last error");

    std::error_code removeError;
    std::filesystem::remove(mediaPath, removeError);
    std::filesystem::remove(corruptPath, removeError);
    std::filesystem::remove(directory, removeError); // only removes an empty dir
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path directory = std::filesystem::current_path();
    if (argc > 0 && argv[0] != nullptr) {
        std::error_code error;
        const std::filesystem::path temp =
            std::filesystem::path(argv[0]).parent_path() / "video-selftest";
        if (std::filesystem::create_directories(temp, error) || !error) {
            directory = temp;
        }
    }
    runChecks(directory.generic_string());
    if (gFailures != 0) {
        std::fprintf(stderr, "Uniscope2D-Video: %d check(s) failed\n", gFailures);
        return 1;
    }
    std::printf("video checks passed\n");
    return 0;
}
