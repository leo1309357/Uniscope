/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/video/VideoPlayer.h"

#include "uniscope/d2/Context2D.h"

#include "Renderer2D.h"
#include "Texture2D.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <deque>
#include <vector>

#if defined(UNISCOPE2D_HAS_VIDEO)
// FFmpeg headers do not wrap themselves in extern "C".
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libavutil/frame.h>
#include <libavutil/rational.h>
#include <libavutil/samplefmt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}
#endif

namespace uniscope::video {

#if defined(UNISCOPE2D_HAS_VIDEO)

namespace {

std::string avErrorText(int code) {
    char buffer[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, buffer, sizeof(buffer));
    return std::string(buffer);
}

struct DecodedVideoFrame {
    std::vector<std::uint8_t> rgba;
    int width = 0;
    int height = 0;
    double pts = 0.0;
};

} // namespace

struct VideoPlayer::Impl {
    static constexpr int kPcmSampleRate = 48000;
    static constexpr int kPcmChannels = 2;
    // Decode this far ahead of the playback clock, and buffer at most this far.
    static constexpr std::size_t kAudioTargetFrames = 24000; // 0.5 s
    static constexpr std::size_t kAudioMaxFrames = 48000;    // 1.0 s
    static constexpr std::size_t kMaxQueuedVideoFrames = 8;
    static constexpr int kMaxPumpIterations = 2048;
    static constexpr double kAudioLateTolerance = 0.10;
    static constexpr double kStaleAudioMargin = 0.05;
    static constexpr int kMaxVideoDimension = 16384;

    bool open_ = false;
    bool paused_ = true;
    bool finished_ = false;
    bool looping_ = false;
    double position_ = 0.0;
    double duration_ = 0.0;
    VideoInfo info_;
    std::string lastError_;

    // ---- FFmpeg state ----
    AVFormatContext* format_ = nullptr;
    AVCodecContext* videoCodec_ = nullptr;
    AVCodecContext* audioCodec_ = nullptr;
    int videoStream_ = -1;
    int audioStream_ = -1;
    AVRational videoTimeBase_{1, 1000};
    AVRational audioTimeBase_{1, 1000};
    double frameFallbackDuration_ = 1.0 / 30.0;

    AVPacket* packet_ = nullptr;
    AVFrame* decodeFrame_ = nullptr;

    SwsContext* sws_ = nullptr;
    int swsWidth_ = 0;
    int swsHeight_ = 0;
    int swsFormat_ = -1;
    SwrContext* swr_ = nullptr;

    bool eofReached_ = false;
    bool videoFlushed_ = false;
    bool audioFlushed_ = false;
    bool endOfStream_ = false;
    double nextVideoPts_ = 0.0;
    double nextAudioPts_ = 0.0;

    std::deque<DecodedVideoFrame> pendingFrames_;
    bool hasCurrent_ = false;
    DecodedVideoFrame current_;
    VideoFrame frameView_;
    double lastVideoPts_ = 0.0;

    std::deque<std::int16_t> audioQueue_;
    std::size_t audioQueueFrames_ = 0;
    double audioQueueStartPts_ = 0.0;
    std::vector<std::int16_t> pcmScratch_;

    // ---- GPU state ----
    mutable d2::Texture2D texture_;
    mutable bool frameDirty_ = false;

    static bool backendSupported() { return true; }
    static const char* backendVersion() {
        static const std::string version = std::string("FFmpeg ") + av_version_info();
        return version.c_str();
    }

    bool isOpen() const { return open_; }
    const VideoInfo& info() const { return info_; }
    bool paused() const { return paused_; }
    bool playing() const { return open_ && !paused_ && !finished_; }
    bool finished() const { return finished_; }
    bool looping() const { return looping_; }
    void setLooping(bool looping) { looping_ = looping; }
    double position() const { return position_; }
    double duration() const { return duration_; }
    const std::string& lastError() const { return lastError_; }
    std::size_t bufferedAudioFrames() const { return audioQueueFrames_; }

    void close() {
        if (sws_ != nullptr) {
            sws_freeContext(sws_);
            sws_ = nullptr;
        }
        if (swr_ != nullptr) {
            swr_free(&swr_);
        }
        if (audioCodec_ != nullptr) {
            avcodec_free_context(&audioCodec_);
        }
        if (videoCodec_ != nullptr) {
            avcodec_free_context(&videoCodec_);
        }
        if (format_ != nullptr) {
            avformat_close_input(&format_);
        }
        if (packet_ != nullptr) {
            av_packet_free(&packet_);
        }
        if (decodeFrame_ != nullptr) {
            av_frame_free(&decodeFrame_);
        }

        videoStream_ = -1;
        audioStream_ = -1;
        videoTimeBase_ = {1, 1000};
        audioTimeBase_ = {1, 1000};
        frameFallbackDuration_ = 1.0 / 30.0;
        swsWidth_ = 0;
        swsHeight_ = 0;
        swsFormat_ = -1;
        eofReached_ = false;
        videoFlushed_ = false;
        audioFlushed_ = false;
        endOfStream_ = false;
        nextVideoPts_ = 0.0;
        nextAudioPts_ = 0.0;

        open_ = false;
        paused_ = true;
        finished_ = false;
        looping_ = false;
        position_ = 0.0;
        duration_ = 0.0;
        info_ = VideoInfo{};
        lastError_.clear();

        pendingFrames_.clear();
        hasCurrent_ = false;
        current_ = DecodedVideoFrame{};
        frameView_ = VideoFrame{};
        lastVideoPts_ = 0.0;
        audioQueue_.clear();
        audioQueueFrames_ = 0;
        audioQueueStartPts_ = 0.0;
        pcmScratch_.clear();

        texture_ = d2::Texture2D();
        frameDirty_ = false;
    }

    bool openFile(const std::string& path, std::string* error) {
        close();
        if (error != nullptr) {
            error->clear();
        }
        // `message` is taken by value so close() clearing lastError_ cannot
        // invalidate a message the caller built from lastError_.
        const auto fail = [&](std::string message) {
            close();
            lastError_ = message;
            if (error != nullptr) {
                *error = message;
            }
            return false;
        };

        if (path.empty()) {
            return fail("video path is empty");
        }

        int result = avformat_open_input(&format_, path.c_str(), nullptr, nullptr);
        if (result < 0) {
            return fail("could not open '" + path + "': " + avErrorText(result));
        }
        result = avformat_find_stream_info(format_, nullptr);
        if (result < 0) {
            return fail("could not read stream info for '" + path + "': " + avErrorText(result));
        }

        videoStream_ = av_find_best_stream(format_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        if (videoStream_ < 0) {
            return fail("no video stream in '" + path + "'");
        }
        AVStream* videoStream = format_->streams[videoStream_];
        const AVCodec* videoDecoder = avcodec_find_decoder(videoStream->codecpar->codec_id);
        if (videoDecoder == nullptr) {
            return fail("no decoder is available for the video stream");
        }
        videoCodec_ = avcodec_alloc_context3(videoDecoder);
        if (videoCodec_ == nullptr) {
            return fail("could not allocate the video decoder");
        }
        result = avcodec_parameters_to_context(videoCodec_, videoStream->codecpar);
        if (result < 0) {
            return fail("could not copy video parameters: " + avErrorText(result));
        }
        result = avcodec_open2(videoCodec_, videoDecoder, nullptr);
        if (result < 0) {
            return fail("could not open the video decoder: " + avErrorText(result));
        }

        if (videoStream->time_base.num > 0 && videoStream->time_base.den > 0) {
            videoTimeBase_ = videoStream->time_base;
        }
        const AVRational frameRate = av_guess_frame_rate(format_, videoStream, nullptr);
        if (frameRate.num > 0 && frameRate.den > 0) {
            info_.frameRate = av_q2d(frameRate);
            if (info_.frameRate > 0.0) {
                frameFallbackDuration_ = 1.0 / info_.frameRate;
            }
        }
        info_.width = videoCodec_->width > 0 ? videoCodec_->width : videoStream->codecpar->width;
        info_.height = videoCodec_->height > 0 ? videoCodec_->height : videoStream->codecpar->height;
        if (info_.width <= 0 || info_.height <= 0 || info_.width > kMaxVideoDimension
            || info_.height > kMaxVideoDimension) {
            return fail("video stream reports invalid dimensions");
        }

        // Audio is optional: a file whose audio codec cannot be opened still
        // plays as a silent video.
        const int audioStream = av_find_best_stream(format_, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
        if (audioStream >= 0) {
            AVStream* stream = format_->streams[audioStream];
            const AVCodec* audioDecoder = avcodec_find_decoder(stream->codecpar->codec_id);
            if (audioDecoder != nullptr) {
                AVCodecContext* context = avcodec_alloc_context3(audioDecoder);
                if (context != nullptr
                    && avcodec_parameters_to_context(context, stream->codecpar) >= 0
                    && context->sample_rate > 0
                    && context->sample_fmt != AV_SAMPLE_FMT_NONE) {
                    if (avcodec_open2(context, audioDecoder, nullptr) >= 0) {
                        audioCodec_ = context;
                        audioStream_ = audioStream;
                        if (stream->time_base.num > 0 && stream->time_base.den > 0) {
                            audioTimeBase_ = stream->time_base;
                        }
                    } else {
                        avcodec_free_context(&context);
                    }
                } else if (context != nullptr) {
                    avcodec_free_context(&context);
                }
            }
        }
        if (audioCodec_ != nullptr) {
            AVChannelLayout inputLayout{};
            if (audioCodec_->ch_layout.nb_channels > 0) {
                if (av_channel_layout_copy(&inputLayout, &audioCodec_->ch_layout) < 0) {
                    av_channel_layout_uninit(&inputLayout);
                    avcodec_free_context(&audioCodec_);
                    audioStream_ = -1;
                }
            } else {
                av_channel_layout_default(&inputLayout, 2);
            }
            if (audioCodec_ != nullptr) {
                AVChannelLayout outputLayout{};
                av_channel_layout_default(&outputLayout, kPcmChannels);
                const int setResult = swr_alloc_set_opts2(
                    &swr_,
                    &outputLayout,
                    AV_SAMPLE_FMT_S16,
                    kPcmSampleRate,
                    &inputLayout,
                    audioCodec_->sample_fmt,
                    audioCodec_->sample_rate,
                    0,
                    nullptr);
                av_channel_layout_uninit(&outputLayout);
                av_channel_layout_uninit(&inputLayout);
                if (setResult < 0 || swr_ == nullptr || swr_init(swr_) < 0) {
                    if (swr_ != nullptr) {
                        swr_free(&swr_);
                    }
                    avcodec_free_context(&audioCodec_);
                    audioStream_ = -1;
                }
            }
        }
        info_.hasAudio = swr_ != nullptr;
        info_.pcmSampleRate = kPcmSampleRate;
        info_.pcmChannels = kPcmChannels;

        double duration = 0.0;
        if (format_->duration != AV_NOPTS_VALUE && format_->duration > 0) {
            duration = static_cast<double>(format_->duration) / static_cast<double>(AV_TIME_BASE);
        } else if (videoStream->duration != AV_NOPTS_VALUE && videoStream->duration > 0) {
            duration = static_cast<double>(videoStream->duration) * av_q2d(videoTimeBase_);
        }
        if (!(duration > 0.0) || !std::isfinite(duration)) {
            duration = 0.0;
        }
        duration_ = duration;
        info_.durationSeconds = duration;

        packet_ = av_packet_alloc();
        decodeFrame_ = av_frame_alloc();
        if (packet_ == nullptr || decodeFrame_ == nullptr) {
            return fail("could not allocate FFmpeg buffers");
        }

        open_ = true;
        paused_ = true;
        finished_ = false;
        position_ = 0.0;
        // Decode the opening frame so the player is immediately drawable.
        update(0.0);
        if (!hasCurrent_) {
            return fail(lastError_.empty() ? std::string("no decodable video frames")
                                           : lastError_);
        }
        lastError_.clear();
        return true;
    }

    void pause() {
        if (!open_) {
            return;
        }
        paused_ = true;
    }

    void play() {
        if (!open_) {
            return;
        }
        if (finished_) {
            if (!seekTo(0.0)) {
                return;
            }
            pumpToPosition();
        }
        paused_ = false;
    }

    void setPaused(bool paused) {
        if (paused) {
            pause();
        } else {
            play();
        }
    }

    void seek(double seconds) {
        if (!open_) {
            return;
        }
        if (seekTo(seconds)) {
            pumpToPosition();
        }
    }

    void seekRelative(double deltaSeconds) {
        if (!open_ || !std::isfinite(deltaSeconds)) {
            return;
        }
        seek(position_ + deltaSeconds);
    }

    std::size_t readAudioPcm(std::int16_t* out, std::size_t maxFrames) {
        if (out == nullptr || maxFrames == 0 || audioQueueFrames_ == 0) {
            return 0;
        }
        const std::size_t frames = std::min(maxFrames, audioQueueFrames_);
        const std::size_t samples = frames * static_cast<std::size_t>(kPcmChannels);
        std::copy(audioQueue_.begin(), audioQueue_.begin() + static_cast<std::ptrdiff_t>(samples), out);
        audioQueue_.erase(
            audioQueue_.begin(),
            audioQueue_.begin() + static_cast<std::ptrdiff_t>(samples));
        audioQueueFrames_ -= frames;
        audioQueueStartPts_ += static_cast<double>(frames) / static_cast<double>(kPcmSampleRate);
        return frames;
    }

    void clearAudioBuffer() {
        audioQueue_.clear();
        audioQueueFrames_ = 0;
        audioQueueStartPts_ = 0.0;
    }

    const VideoFrame* currentFrame() const {
        return hasCurrent_ ? &frameView_ : nullptr;
    }

    unsigned int textureId() const {
        return texture_.valid() ? static_cast<unsigned int>(texture_.id()) : 0u;
    }

    int textureWidth() const {
        return texture_.valid() ? texture_.width() : 0;
    }

    int textureHeight() const {
        return texture_.valid() ? texture_.height() : 0;
    }

    bool draw(
        d2::Renderer2D& renderer,
        float x,
        float y,
        float halfWidth,
        float halfHeight,
        float framebufferAspect,
        float alpha) const {
        if (!hasCurrent_ || current_.rgba.empty() || current_.width <= 0 || current_.height <= 0) {
            return false;
        }
        const bool needsNewTexture = texture_.id() == 0
            || texture_.width() != current_.width
            || texture_.height() != current_.height;
        if (needsNewTexture) {
            texture_ = d2::Texture2D::createStreaming(
                current_.rgba.data(), current_.width, current_.height);
            frameDirty_ = false;
        } else if (frameDirty_) {
            if (texture_.updateStreamingPixels(
                    current_.rgba.data(), current_.width, current_.height)) {
                frameDirty_ = false;
            }
        }
        if (!texture_.valid()) {
            return false;
        }
        renderer.drawTexturedRect(
            x, y, halfWidth, halfHeight, framebufferAspect, texture_, 1.0f, 1.0f, 1.0f, alpha);
        return true;
    }

    void update(double deltaSeconds) {
        if (!open_) {
            return;
        }
        if (finished_) {
            return;
        }
        if (playing()) {
            const double delta = (deltaSeconds > 0.0 && std::isfinite(deltaSeconds)) ? deltaSeconds : 0.0;
            position_ += delta;
            if (duration_ > 0.0 && position_ >= duration_) {
                if (looping_ && seekTo(0.0)) {
                    pumpToPosition();
                    return;
                }
                position_ = duration_;
                pumpToPosition();
                finished_ = true;
                paused_ = true;
                return;
            }
        }

        dropStaleAudio();
        pumpToPosition();

        if (playing() && duration_ <= 0.0 && endOfStream_ && pendingFrames_.empty()
            && hasCurrent_ && position_ >= lastVideoPts_) {
            if (looping_ && seekTo(0.0)) {
                pumpToPosition();
                return;
            }
            finished_ = true;
            paused_ = true;
        }
    }

    // ---- decoding internals ----

    bool seekTo(double seconds) {
        if (!open_ || format_ == nullptr) {
            return false;
        }
        double target = std::isfinite(seconds) ? seconds : 0.0;
        if (target < 0.0) {
            target = 0.0;
        }
        if (duration_ > 0.0) {
            if (target >= duration_) {
                target = std::max(0.0, duration_ - 0.001);
            }
        }
        const std::int64_t timestamp =
            static_cast<std::int64_t>(target * static_cast<double>(AV_TIME_BASE));
        if (av_seek_frame(format_, -1, timestamp, AVSEEK_FLAG_BACKWARD) < 0) {
            return false;
        }
        if (videoCodec_ != nullptr) {
            avcodec_flush_buffers(videoCodec_);
        }
        if (audioCodec_ != nullptr) {
            avcodec_flush_buffers(audioCodec_);
        }
        if (packet_ != nullptr) {
            av_packet_unref(packet_);
        }
        if (decodeFrame_ != nullptr) {
            av_frame_unref(decodeFrame_);
        }
        pendingFrames_.clear();
        audioQueue_.clear();
        audioQueueFrames_ = 0;
        audioQueueStartPts_ = 0.0;
        eofReached_ = false;
        videoFlushed_ = false;
        audioFlushed_ = false;
        endOfStream_ = false;
        nextVideoPts_ = target;
        nextAudioPts_ = target;
        position_ = target;
        finished_ = false;
        hasCurrent_ = false;
        current_ = DecodedVideoFrame{};
        frameView_ = VideoFrame{};
        frameDirty_ = false;
        if (swr_ != nullptr) {
            swr_close(swr_);
            swr_init(swr_);
        }
        return true;
    }

    void dropStaleAudio() {
        if (audioQueueFrames_ == 0) {
            return;
        }
        const double cutoff = position_ - kStaleAudioMargin;
        const double queueStart = audioQueueStartPts_;
        const double queueEnd =
            queueStart + static_cast<double>(audioQueueFrames_) / static_cast<double>(kPcmSampleRate);
        if (queueEnd <= cutoff || cutoff <= queueStart) {
            if (queueEnd <= cutoff) {
                clearAudioBuffer();
            }
            return;
        }
        std::size_t dropFrames = static_cast<std::size_t>(
            std::llround((cutoff - queueStart) * static_cast<double>(kPcmSampleRate)));
        dropFrames = std::min(dropFrames, audioQueueFrames_);
        if (dropFrames == 0) {
            return;
        }
        const std::size_t samples = dropFrames * static_cast<std::size_t>(kPcmChannels);
        audioQueue_.erase(
            audioQueue_.begin(),
            audioQueue_.begin() + static_cast<std::ptrdiff_t>(samples));
        audioQueueFrames_ -= dropFrames;
        audioQueueStartPts_ += static_cast<double>(dropFrames) / static_cast<double>(kPcmSampleRate);
    }

    void drainVideoDecoder() {
        for (;;) {
            const int result = avcodec_receive_frame(videoCodec_, decodeFrame_);
            if (result < 0) {
                break;
            }
            consumeVideoFrame(decodeFrame_);
            av_frame_unref(decodeFrame_);
        }
    }

    void drainAudioDecoder() {
        if (audioCodec_ == nullptr) {
            return;
        }
        for (;;) {
            const int result = avcodec_receive_frame(audioCodec_, decodeFrame_);
            if (result < 0) {
                break;
            }
            consumeAudioFrame(decodeFrame_);
            av_frame_unref(decodeFrame_);
        }
    }

    void decodeVideoPacket(const AVPacket* packet) {
        int result = avcodec_send_packet(videoCodec_, packet);
        if (result == AVERROR(EAGAIN)) {
            drainVideoDecoder();
            result = avcodec_send_packet(videoCodec_, packet);
        }
        if (result < 0 && result != AVERROR_EOF) {
            if (lastError_.empty()) {
                lastError_ = "video decode: " + avErrorText(result);
            }
            return;
        }
        drainVideoDecoder();
    }

    void decodeAudioPacket(const AVPacket* packet) {
        if (audioCodec_ == nullptr) {
            return;
        }
        int result = avcodec_send_packet(audioCodec_, packet);
        if (result == AVERROR(EAGAIN)) {
            drainAudioDecoder();
            result = avcodec_send_packet(audioCodec_, packet);
        }
        if (result < 0 && result != AVERROR_EOF) {
            return;
        }
        drainAudioDecoder();
    }

    void consumeVideoFrame(AVFrame* frame) {
        const int width = frame->width;
        const int height = frame->height;
        if (width <= 0 || height <= 0 || width > kMaxVideoDimension || height > kMaxVideoDimension
            || static_cast<long long>(width) * height > 64000000LL) {
            return;
        }
        const std::int64_t timestamp =
            frame->best_effort_timestamp != AV_NOPTS_VALUE ? frame->best_effort_timestamp : frame->pts;
        double pts = nextVideoPts_;
        if (timestamp != AV_NOPTS_VALUE) {
            pts = static_cast<double>(timestamp) * av_q2d(videoTimeBase_);
        }
        const double frameDuration = frame->duration > 0
            ? static_cast<double>(frame->duration) * av_q2d(videoTimeBase_)
            : frameFallbackDuration_;
        nextVideoPts_ = pts + (frameDuration > 0.0 ? frameDuration : 1.0 / 30.0);

        if (sws_ == nullptr || swsWidth_ != width || swsHeight_ != height
            || swsFormat_ != frame->format) {
            if (sws_ != nullptr) {
                sws_freeContext(sws_);
            }
            sws_ = sws_getContext(
                width,
                height,
                static_cast<AVPixelFormat>(frame->format),
                width,
                height,
                AV_PIX_FMT_RGBA,
                SWS_BILINEAR,
                nullptr,
                nullptr,
                nullptr);
            swsWidth_ = width;
            swsHeight_ = height;
            swsFormat_ = frame->format;
            if (sws_ == nullptr) {
                if (lastError_.empty()) {
                    lastError_ = "unsupported video pixel format";
                }
                return;
            }
        }

        DecodedVideoFrame decoded;
        decoded.width = width;
        decoded.height = height;
        decoded.pts = pts;
        decoded.rgba.resize(
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
        std::uint8_t* destination[4] = {decoded.rgba.data(), nullptr, nullptr, nullptr};
        const int destinationStride[4] = {width * 4, 0, 0, 0};
        const int scaled = sws_scale(
            sws_,
            frame->data,
            frame->linesize,
            0,
            height,
            destination,
            destinationStride);
        if (scaled <= 0) {
            return;
        }
        if (pendingFrames_.size() >= kMaxQueuedVideoFrames) {
            pendingFrames_.pop_front();
        }
        pendingFrames_.push_back(std::move(decoded));
    }

    void consumeAudioFrame(AVFrame* frame) {
        // Bound the scratch buffer a corrupt packet could ask for.
        if (swr_ == nullptr || frame->nb_samples <= 0 || frame->nb_samples > 1000000) {
            return;
        }
        const std::int64_t timestamp =
            frame->best_effort_timestamp != AV_NOPTS_VALUE ? frame->best_effort_timestamp : frame->pts;
        double pts = nextAudioPts_;
        if (timestamp != AV_NOPTS_VALUE) {
            pts = static_cast<double>(timestamp) * av_q2d(audioTimeBase_);
        }
        const int inputRate = frame->sample_rate > 0 ? frame->sample_rate : audioCodec_->sample_rate;
        if (inputRate <= 0) {
            return;
        }
        nextAudioPts_ = pts + static_cast<double>(frame->nb_samples) / static_cast<double>(inputRate);

        const int capacity = swr_get_out_samples(swr_, frame->nb_samples);
        if (capacity <= 0 || capacity > kPcmSampleRate * 10) {
            return;
        }
        pcmScratch_.resize(
            static_cast<std::size_t>(capacity) * static_cast<std::size_t>(kPcmChannels));
        std::uint8_t* output[1] = {reinterpret_cast<std::uint8_t*>(pcmScratch_.data())};
        const int converted = swr_convert(
            swr_,
            output,
            capacity,
            const_cast<const std::uint8_t**>(frame->extended_data),
            frame->nb_samples);
        if (converted <= 0) {
            return;
        }
        const double chunkDuration =
            static_cast<double>(converted) / static_cast<double>(kPcmSampleRate);
        if (pts + chunkDuration < position_ - kAudioLateTolerance) {
            return;
        }
        if (audioQueueFrames_ == 0) {
            audioQueueStartPts_ = pts;
        }
        if (audioQueueFrames_ + static_cast<std::size_t>(converted) > kAudioMaxFrames) {
            return;
        }
        audioQueue_.insert(
            audioQueue_.end(),
            pcmScratch_.begin(),
            pcmScratch_.begin()
                + static_cast<std::ptrdiff_t>(static_cast<std::size_t>(converted) * kPcmChannels));
        audioQueueFrames_ += static_cast<std::size_t>(converted);
    }

    // Reads and routes one packet, or flushes the decoders once the container
    // reaches EOF. Returns false when there is nothing left to read or flush.
    bool pumpOnce() {
        if (!eofReached_) {
            const int result = av_read_frame(format_, packet_);
            if (result >= 0) {
                if (packet_->stream_index == videoStream_) {
                    decodeVideoPacket(packet_);
                } else if (audioCodec_ != nullptr && packet_->stream_index == audioStream_) {
                    decodeAudioPacket(packet_);
                }
                av_packet_unref(packet_);
                return true;
            }
            eofReached_ = true;
            return true;
        }
        if (!videoFlushed_) {
            videoFlushed_ = true;
            decodeVideoPacket(nullptr);
            return true;
        }
        if (audioCodec_ != nullptr && !audioFlushed_) {
            audioFlushed_ = true;
            decodeAudioPacket(nullptr);
            return true;
        }
        return false;
    }

    void takePendingFront() {
        current_ = std::move(pendingFrames_.front());
        pendingFrames_.pop_front();
        hasCurrent_ = true;
        lastVideoPts_ = current_.pts;
        frameView_.rgba = current_.rgba.data();
        frameView_.width = current_.width;
        frameView_.height = current_.height;
        frameView_.ptsSeconds = current_.pts;
        frameDirty_ = true;
    }

    void pumpToPosition() {
        const double target = position_;
        for (int i = 0; i < kMaxPumpIterations && !endOfStream_; ++i) {
            const bool videoNeeded =
                pendingFrames_.empty() || pendingFrames_.back().pts <= target + 1e-9;
            const bool audioNeeded = audioCodec_ != nullptr
                && audioQueueFrames_ < kAudioTargetFrames
                && pendingFrames_.size() < kMaxQueuedVideoFrames;
            if (!videoNeeded && !audioNeeded) {
                break;
            }
            if (!pumpOnce()) {
                endOfStream_ = true;
                break;
            }
        }

        // First frame may start after 0; show it rather than an empty screen.
        while (!pendingFrames_.empty()
               && (pendingFrames_.front().pts <= target + 1e-9 || !hasCurrent_)) {
            takePendingFront();
        }
    }
};

#else // !UNISCOPE2D_HAS_VIDEO

struct VideoPlayer::Impl {
    VideoInfo info_;
    std::string lastError_;
    bool open_ = false;
    bool paused_ = true;
    bool finished_ = false;
    bool looping_ = false;
    double position_ = 0.0;

    static bool backendSupported() { return false; }
    static const char* backendVersion() { return "unavailable"; }

    bool openFile(const std::string&, std::string* error) {
        close();
        const std::string message = "video support is not enabled in this build";
        lastError_ = message;
        if (error != nullptr) {
            *error = message;
        }
        return false;
    }
    void close() {
        open_ = false;
        paused_ = true;
        finished_ = false;
        looping_ = false;
        position_ = 0.0;
        info_ = VideoInfo{};
        lastError_.clear();
    }
    bool isOpen() const { return open_; }
    const VideoInfo& info() const { return info_; }
    void play() {}
    void pause() {}
    void setPaused(bool paused) { paused_ = paused; }
    bool paused() const { return paused_; }
    bool playing() const { return false; }
    bool finished() const { return finished_; }
    void setLooping(bool looping) { looping_ = looping; }
    bool looping() const { return looping_; }
    void update(double) {}
    void seek(double) {}
    void seekRelative(double) {}
    double position() const { return position_; }
    double duration() const { return 0.0; }
    std::size_t readAudioPcm(std::int16_t*, std::size_t) { return 0; }
    std::size_t bufferedAudioFrames() const { return 0; }
    void clearAudioBuffer() {}
    const VideoFrame* currentFrame() const { return nullptr; }
    bool draw(d2::Renderer2D&, float, float, float, float, float, float) const { return false; }
    unsigned int textureId() const { return 0; }
    int textureWidth() const { return 0; }
    int textureHeight() const { return 0; }
    const std::string& lastError() const { return lastError_; }
};

#endif // UNISCOPE2D_HAS_VIDEO

VideoPlayer::VideoPlayer()
    : impl_(std::make_unique<Impl>()) {}

VideoPlayer::~VideoPlayer() = default;
VideoPlayer::VideoPlayer(VideoPlayer&& other) noexcept = default;
VideoPlayer& VideoPlayer::operator=(VideoPlayer&& other) noexcept = default;

bool VideoPlayer::supported() {
    return Impl::backendSupported();
}

const char* VideoPlayer::backendVersion() {
    return Impl::backendVersion();
}

bool VideoPlayer::open(const std::string& path, std::string* error) {
    return impl_->openFile(path, error);
}

void VideoPlayer::close() {
    impl_->close();
}

bool VideoPlayer::isOpen() const {
    return impl_->isOpen();
}

const VideoInfo& VideoPlayer::info() const {
    return impl_->info();
}

void VideoPlayer::play() {
    impl_->play();
}

void VideoPlayer::pause() {
    impl_->pause();
}

void VideoPlayer::setPaused(bool paused) {
    impl_->setPaused(paused);
}

bool VideoPlayer::paused() const {
    return impl_->paused();
}

bool VideoPlayer::playing() const {
    return impl_->playing();
}

bool VideoPlayer::finished() const {
    return impl_->finished();
}

void VideoPlayer::setLooping(bool looping) {
    impl_->setLooping(looping);
}

bool VideoPlayer::looping() const {
    return impl_->looping();
}

void VideoPlayer::update(double deltaSeconds) {
    impl_->update(deltaSeconds);
}

void VideoPlayer::seek(double seconds) {
    impl_->seek(seconds);
}

void VideoPlayer::seekRelative(double deltaSeconds) {
    impl_->seekRelative(deltaSeconds);
}

double VideoPlayer::position() const {
    return impl_->position();
}

double VideoPlayer::duration() const {
    return impl_->duration();
}

std::size_t VideoPlayer::readAudioPcm(std::int16_t* out, std::size_t maxFrames) {
    return impl_->readAudioPcm(out, maxFrames);
}

std::size_t VideoPlayer::bufferedAudioFrames() const {
    return impl_->bufferedAudioFrames();
}

void VideoPlayer::clearAudioBuffer() {
    impl_->clearAudioBuffer();
}

const VideoFrame* VideoPlayer::currentFrame() const {
    return impl_->currentFrame();
}

bool VideoPlayer::draw(
    d2::Renderer2D& renderer,
    float x,
    float y,
    float halfWidth,
    float halfHeight,
    float framebufferAspect,
    float alpha) const {
    return impl_->draw(renderer, x, y, halfWidth, halfHeight, framebufferAspect, alpha);
}

unsigned int VideoPlayer::textureId() const {
    return impl_->textureId();
}

int VideoPlayer::textureWidth() const {
    return impl_->textureWidth();
}

int VideoPlayer::textureHeight() const {
    return impl_->textureHeight();
}

const std::string& VideoPlayer::lastError() const {
    return impl_->lastError();
}

} // namespace uniscope::video

namespace uniscope::d2 {

// Defined here rather than in Context2D.cpp so a host that never touches the
// video module does not pull VideoPlayer.cpp (and thereby FFmpeg) out of the
// static archive.
bool Context2D::drawVideo(
    const video::VideoPlayer& player,
    float x,
    float y,
    float halfWidth,
    float halfHeight,
    float aspect,
    float alpha) const {
    return player.draw(renderer_, x, y, halfWidth, halfHeight, aspect, alpha);
}

} // namespace uniscope::d2
