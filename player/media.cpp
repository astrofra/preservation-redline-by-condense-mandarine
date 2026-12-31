// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from Flower's WIC, Media Foundation and waveOut host.
#include "redline.h"

#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <mmsystem.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <vector>

using Microsoft::WRL::ComPtr;

const void *resource(int id, DWORD *size) {
    auto entry = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
    if (!entry) return nullptr;
    *size = SizeofResource(nullptr, entry);
    return LockResource(LoadResource(nullptr, entry));
}

static IStream *stream(int id) {
    DWORD size = 0;
    auto bytes = static_cast<const BYTE *>(resource(id, &size));
    return bytes ? SHCreateMemStream(bytes, size) : nullptr;
}

unsigned int texture(int id, int *width, int *height) {
    ComPtr<IStream> input;
    input.Attach(stream(id));
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICBitmapSource> rgb;
    UINT w, h;
    if (!input || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
            CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateDecoderFromStream(input.Get(), nullptr,
            WICDecodeMetadataCacheOnLoad, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) ||
        FAILED(WICConvertBitmapSource(GUID_WICPixelFormat24bppRGB, frame.Get(), &rgb)) ||
        FAILED(rgb->GetSize(&w, &h))) return 0;

    std::vector<BYTE> pixels(w * h * 3);
    if (FAILED(rgb->CopyPixels(nullptr, w * 3, w * h * 3, pixels.data()))) return 0;
    // WIC starts at the top. LightWave's V origin is at the bottom.
    for (UINT y = 0; y < h / 2; ++y) {
        BYTE *row = pixels.data() + y * w * 3;
        std::swap_ranges(row, row + w * 3, pixels.data() + (h - 1 - y) * w * 3);
    }
    GLuint name = 0;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data())) {
        glDeleteTextures(1, &name);
        return 0;
    }
    *width = w;
    *height = h;
    return name;
}

// Decode once, before starting the show. No temporary file or external player.
static std::vector<BYTE> pcm;
static HWAVEOUT device;
static WAVEHDR buffer;
static WAVEFORMATEX format = {WAVE_FORMAT_PCM, 2, 44100, 176400, 4, 16, 0};

static bool read_mp3() {
    ComPtr<IStream> input;
    input.Attach(stream(2));
    ComPtr<IMFByteStream> bytes;
    ComPtr<IMFSourceReader> reader;
    ComPtr<IMFMediaType> type;
    const DWORD audio = static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM);
    if (!input || FAILED(MFCreateMFByteStreamOnStream(input.Get(), &bytes)) ||
        FAILED(MFCreateSourceReaderFromByteStream(bytes.Get(), nullptr, &reader)) ||
        FAILED(MFCreateMediaType(&type)) ||
        FAILED(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio)) ||
        FAILED(type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM)) ||
        FAILED(type->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16)) ||
        FAILED(reader->SetCurrentMediaType(audio, nullptr, type.Get()))) return false;
    ComPtr<IMFMediaType> output;
    UINT32 channels, rate, bits;
    if (FAILED(reader->GetCurrentMediaType(audio, &output)) ||
        FAILED(output->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels)) || channels != format.nChannels ||
        FAILED(output->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate)) || rate != format.nSamplesPerSec ||
        FAILED(output->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bits)) || bits != format.wBitsPerSample)
        return false;
    pcm.reserve(118 * format.nAvgBytesPerSec);
    for (;;) {
        DWORD flags = 0;
        ComPtr<IMFSample> sample;
        if (FAILED(reader->ReadSample(audio, 0, nullptr, &flags, nullptr, &sample)) ||
            (flags & MF_SOURCE_READERF_ERROR)) return false;
        if (sample) {
            BYTE *data = nullptr;
            DWORD length = 0;
            ComPtr<IMFMediaBuffer> block;
            if (FAILED(sample->ConvertToContiguousBuffer(&block)) ||
                FAILED(block->Lock(&data, nullptr, &length))) return false;
            pcm.insert(pcm.end(), data, data + length);
            block->Unlock();
        }
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
    }
    return pcm.size() > 117 * format.nAvgBytesPerSec && pcm.size() < 118 * format.nAvgBytesPerSec;
}

bool decode_music() {
    if (FAILED(MFStartup(MF_VERSION))) return false;
    bool ok = read_mp3();
    MFShutdown();
    return ok;
}

bool start_music() {
    if (waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL)) return false;
    buffer.lpData = reinterpret_cast<char *>(pcm.data());
    buffer.dwBufferLength = static_cast<DWORD>(pcm.size());
    return !waveOutPrepareHeader(device, &buffer, sizeof buffer) &&
           !waveOutWrite(device, &buffer, sizeof buffer);
}

void pause_music(bool paused) {
    if (!device) return;
    if (paused) waveOutPause(device);
    else waveOutRestart(device);
}

void close_music() {
    if (device) {
        waveOutReset(device);
        waveOutUnprepareHeader(device, &buffer, sizeof buffer);
        waveOutClose(device);
        device = nullptr;
    }
}
