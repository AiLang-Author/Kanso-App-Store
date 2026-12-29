/**
 * OpenAL cross platform audio library — Kanso audio backend
 *
 * Uses BSoundPlayer from the Kanso media kit for audio playback.
 * This is the single audio backend for Kanso OS — no ALSA/PulseAudio/
 * PipeWire enumeration needed.
 *
 * Copyright (C) 2026
 * This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public
 *  License as published by the Free Software Foundation; either
 *  version 2 of the License, or (at your option) any later version.
 */

#include "config.h"

#include "althrd_setname.h"

#include <cstring>
#include <atomic>
#include <memory>
#include <string>
#include <string_view>

#include <SoundPlayer.h>
#include <MediaDefs.h>

#include "alc/backends/base.hpp"
#include "alc/backends/exception.hpp"
#include "alc/events.hpp"
#include "core/device.h"
#include "core/devformat.hpp"
#include "core/helpers.hpp"
#include "core/logging.h"


namespace {

using namespace std::string_view_literals;

[[nodiscard]] constexpr auto GetDefaultName() noexcept
{ return "Kanso Audio"sv; }


struct HaikuPlayback final : BackendBase {
    using BackendBase::BackendBase;

    ~HaikuPlayback() override;

    static void bufferCallback(void* cookie, void* buffer, size_t size,
        const media_raw_audio_format& format);

    void open(std::string_view name) override;
    auto reset() -> bool override;
    void start() override;
    void stop() override;

    BSoundPlayer* mPlayer{nullptr};
    unsigned mFrameSize{0};
};


HaikuPlayback::~HaikuPlayback()
{
    if(mPlayer) {
        mPlayer->Stop(true, true);
        delete mPlayer;
        mPlayer = nullptr;
    }
}


void HaikuPlayback::bufferCallback(void* cookie, void* buffer, size_t size,
    const media_raw_audio_format& /*format*/)
{
    auto* self = static_cast<HaikuPlayback*>(cookie);
    if(!self->mDevice.Connected.load(std::memory_order_acquire)) {
        memset(buffer, 0, size);
        return;
    }
    auto frames = static_cast<unsigned>(size / self->mFrameSize);
    self->mDevice.renderSamples(buffer, frames, self->mFrameSize);
}


void HaikuPlayback::open(std::string_view name)
{
    if(name.empty())
        name = GetDefaultName();
    else if(name != GetDefaultName())
        throw al::backend_exception{al::backend_error::NoDevice,
            "Device name \"{}\" not found", name};

    mDeviceName = name;
}


auto HaikuPlayback::reset() -> bool
{
    if(mPlayer) {
        mPlayer->Stop(true, true);
        delete mPlayer;
        mPlayer = nullptr;
    }

    media_raw_audio_format fmt;
    memset(&fmt, 0, sizeof(fmt));

    switch(mDevice.FmtType) {
    case DevFmtType::Float:
        fmt.format = media_raw_audio_format::B_AUDIO_FLOAT;
        break;
    case DevFmtType::Short:
        fmt.format = media_raw_audio_format::B_AUDIO_SHORT;
        break;
    default:
        mDevice.FmtType = DevFmtType::Float;
        fmt.format = media_raw_audio_format::B_AUDIO_FLOAT;
        break;
    }

    unsigned channels;
    switch(mDevice.FmtChans) {
    case DevFmtChannels::Mono:   channels = 1; break;
    case DevFmtChannels::Stereo: channels = 2; break;
    default:
        mDevice.FmtChans = DevFmtChannels::Stereo;
        channels = 2;
        break;
    }

    fmt.channel_count = channels;
    fmt.frame_rate = static_cast<float>(mDevice.mSampleRate);
    fmt.byte_order = B_MEDIA_LITTLE_ENDIAN;

    unsigned frameSize = BytesFromDevFmt(mDevice.FmtType)
        * ChannelsFromDevFmt(mDevice.FmtChans, 0);
    fmt.buffer_size = mDevice.mUpdateSize * frameSize;

    mPlayer = new BSoundPlayer(&fmt, "OpenAL", bufferCallback, nullptr, this);
    if(mPlayer->InitCheck() != B_OK) {
        ERR("BSoundPlayer init failed: {}\n", mPlayer->InitCheck());
        delete mPlayer;
        mPlayer = nullptr;
        throw al::backend_exception{al::backend_error::DeviceError,
            "BSoundPlayer init failed"};
    }

    media_raw_audio_format actual = mPlayer->Format();
    mDevice.mSampleRate = static_cast<unsigned>(actual.frame_rate);

    switch(actual.format) {
    case media_raw_audio_format::B_AUDIO_FLOAT:
        mDevice.FmtType = DevFmtType::Float;
        break;
    case media_raw_audio_format::B_AUDIO_SHORT:
        mDevice.FmtType = DevFmtType::Short;
        break;
    default:
        mDevice.FmtType = DevFmtType::Float;
        break;
    }

    switch(actual.channel_count) {
    case 1: mDevice.FmtChans = DevFmtChannels::Mono;   break;
    case 2: mDevice.FmtChans = DevFmtChannels::Stereo; break;
    default:
        mDevice.FmtChans = DevFmtChannels::Stereo;
        break;
    }

    mFrameSize = BytesFromDevFmt(mDevice.FmtType)
        * ChannelsFromDevFmt(mDevice.FmtChans, 0);

    mDevice.mUpdateSize = static_cast<unsigned>(
        actual.buffer_size / mFrameSize);
    mDevice.mBufferSize = mDevice.mUpdateSize * 4;

    setDefaultChannelOrder();

    TRACE("Kanso audio: BSoundPlayer ready, {}Hz {}ch {} frames\n",
        mDevice.mSampleRate,
        ChannelsFromDevFmt(mDevice.FmtChans, 0),
        mDevice.mUpdateSize);

    return true;
}


void HaikuPlayback::start()
{
    if(!mPlayer)
        throw al::backend_exception{al::backend_error::DeviceError,
            "BSoundPlayer not initialized"};
    mPlayer->SetHasData(true);
    mPlayer->Start();
}


void HaikuPlayback::stop()
{
    if(mPlayer) {
        mPlayer->SetHasData(false);
        mPlayer->Stop(true, true);
    }
}


} // namespace


auto HaikuBackendFactory::init() -> bool
{
    TRACE("Kanso audio backend init\n");
    return true;
}

auto HaikuBackendFactory::querySupport(BackendType const type) -> bool
{
    return (type == BackendType::Playback);
}

auto HaikuBackendFactory::queryEventSupport(alc::EventType const event,
    BackendType const type) -> alc::EventSupport
{
    return BackendFactory::queryEventSupport(event, type);
}

auto HaikuBackendFactory::enumerate(BackendType const type)
    -> std::vector<std::string>
{
    switch(type)
    {
    case BackendType::Playback:
        return std::vector{std::string{GetDefaultName()}};
    case BackendType::Capture:
        break;
    }
    return {};
}

auto HaikuBackendFactory::createBackend(DeviceBase &device,
    BackendType const type) -> BackendPtr
{
    if(type == BackendType::Playback)
        return BackendPtr{new HaikuPlayback{device}};
    return nullptr;
}

auto HaikuBackendFactory::getFactory() -> BackendFactory&
{
    static HaikuBackendFactory factory{};
    return factory;
}
