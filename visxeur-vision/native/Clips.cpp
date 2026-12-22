#include "Clips.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <initguid.h>
#include <d3d11_4.h>
#include <dxgi1_2.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <mftransform.h>
#include <strmif.h>
#include <codecapi.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <shobjidl.h>
#include <wrl/client.h>
#include <atomic>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

using Microsoft::WRL::ComPtr;

namespace vv
{
namespace
{
int64_t now()
{
    static const int64_t f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q.QuadPart; }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return c.QuadPart / f * kSecond + c.QuadPart % f * kSecond / f;  // same clock as the sound's times
}

struct Session  // COM and Media Foundation for the current thread
{
    Session() : com(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
    {
        // Missing on the "N" editions of Windows; the DLLs are loaded on first use, so the app itself still starts there
        ok = LoadLibraryExW(L"mfplat.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) != nullptr
             && LoadLibraryExW(L"mfreadwrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) != nullptr && SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_LITE));
    }
    ~Session() { if (ok) MFShutdown(); if (com) CoUninitialize(); }
    const bool com;
    bool ok = false;
};

ComPtr<IMFMediaType> videoType(const GUID& format, int w, int h, int fps, int bitrate)
{
    ComPtr<IMFMediaType> t;
    MFCreateMediaType(&t);
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    t->SetGUID(MF_MT_SUBTYPE, format);
    t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, (UINT32) w, (UINT32) h);
    MFSetAttributeRatio(t.Get(), MF_MT_FRAME_RATE, (UINT32) fps, 1);
    MFSetAttributeRatio(t.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709);
    t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
    if (bitrate > 0)
    {
        t->SetUINT32(MF_MT_AVG_BITRATE, (UINT32) bitrate);
        t->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High);
    }
    return t;
}

// ---------------------------------------------------------------- Encoder

struct Encoder
{
    ComPtr<IMFTransform> mft;
    ComPtr<IMFMediaEventGenerator> events;  // hardware encoders work on their own and say when they want or have a picture
    juce::String name;
    int needs = 0;
    int w = 0, h = 0, fps = 60;
    std::function<void(Packet)> onPacket;

    // vendor: the encoder must be on the card the pictures are on. software: for the self-test only, it would slow a game down
    bool open(IMFDXGIDeviceManager* manager, UINT vendor, bool software, int width, int height, int rate, int bitrate)
    {
        w = width; h = height; fps = rate;
        MFT_REGISTER_TYPE_INFO in { MFMediaType_Video, MFVideoFormat_NV12 }, out { MFMediaType_Video, MFVideoFormat_H264 };
        IMFActivate** list = nullptr;
        UINT32 n = 0;
        MFTEnumEx(MFT_CATEGORY_VIDEO_ENCODER, (software ? MFT_ENUM_FLAG_SYNCMFT : MFT_ENUM_FLAG_HARDWARE) | MFT_ENUM_FLAG_SORTANDFILTER, &in, &out, &list, &n);
        bool ok = false;
        for (UINT32 i = 0; i < n; ++i)
        {
            WCHAR text[256] {};
            UINT32 len = 0;
            bool here = true;
            if (!software && SUCCEEDED(list[i]->GetString(MFT_ENUM_HARDWARE_VENDOR_ID_Attribute, text, 256, &len)))
                here = juce::String(text).fromLastOccurrenceOf("_", false, false).getHexValue32() == (int) vendor;
            if (!ok && here)
            {
                text[0] = 0;
                list[i]->GetString(MFT_FRIENDLY_NAME_Attribute, text, 256, &len);
                name = juce::String(text);
                ok = SUCCEEDED(list[i]->ActivateObject(IID_PPV_ARGS(&mft))) && setUp(manager, bitrate);
                if (!ok) { mft.Reset(); events.Reset(); list[i]->ShutdownObject(); }
            }
            list[i]->Release();
        }
        CoTaskMemFree(list);
        return ok;
    }

    bool setUp(IMFDXGIDeviceManager* manager, int bitrate)
    {
        ComPtr<IMFAttributes> a;
        UINT32 async = 0;
        if (SUCCEEDED(mft->GetAttributes(&a)) && a != nullptr)
        {
            a->GetUINT32(MF_TRANSFORM_ASYNC, &async);
            if (async) a->SetUINT32(MF_TRANSFORM_ASYNC_UNLOCK, TRUE);
            a->SetUINT32(MF_LOW_LATENCY, TRUE);
        }
        if (async && FAILED(mft.As(&events))) return false;
        if (manager != nullptr && FAILED(mft->ProcessMessage(MFT_MESSAGE_SET_D3D_MANAGER, (ULONG_PTR) manager))) return false;
        ComPtr<ICodecAPI> api;
        if (SUCCEEDED(mft.As(&api)))
        {
            auto set = [&](const GUID& id, UINT32 v) { VARIANT x; VariantInit(&x); x.vt = VT_UI4; x.ulVal = v; api->SetValue(&id, &x); };
            set(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_CBR);
            set(CODECAPI_AVEncCommonMeanBitRate, (UINT32) bitrate);
            set(CODECAPI_AVEncMPVGOPSize, (UINT32) fps * 2);  // a full picture every 2 s: where a clip can start
            set(CODECAPI_AVEncMPVDefaultBPictureCount, 0);
            VARIANT low; VariantInit(&low); low.vt = VT_BOOL; low.boolVal = VARIANT_TRUE;
            api->SetValue(&CODECAPI_AVLowLatencyMode, &low);
        }
        if (FAILED(mft->SetOutputType(0, videoType(MFVideoFormat_H264, w, h, fps, bitrate).Get(), 0))) return false;
        if (FAILED(mft->SetInputType(0, videoType(MFVideoFormat_NV12, w, h, fps, 0).Get(), 0))) return false;
        mft->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
        return SUCCEEDED(mft->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0));
    }

    bool ready()
    {
        pump();
        return events == nullptr || needs > 0;
    }

    HRESULT feed(IMFSample* s)
    {
        const auto hr = mft->ProcessInput(0, s, 0);
        if (events != nullptr) --needs;
        pump();
        return hr;
    }

    void pump()
    {
        if (events == nullptr) { while (output()) {} return; }
        ComPtr<IMFMediaEvent> e;
        while (SUCCEEDED(events->GetEvent(MF_EVENT_FLAG_NO_WAIT, e.ReleaseAndGetAddressOf())))
        {
            MediaEventType type = MEUnknown;
            e->GetType(&type);
            if (type == METransformNeedInput) ++needs;
            if (type == METransformHaveOutput) output();
        }
    }

    bool output()
    {
        MFT_OUTPUT_STREAM_INFO info {};
        mft->GetOutputStreamInfo(0, &info);
        MFT_OUTPUT_DATA_BUFFER o {};
        ComPtr<IMFSample> own;
        if ((info.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES | MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES)) == 0)
        {
            ComPtr<IMFMediaBuffer> b;
            MFCreateSample(&own);
            MFCreateMemoryBuffer(std::max<DWORD>(info.cbSize, 1024 * 1024), &b);
            own->AddBuffer(b.Get());
            o.pSample = own.Get();
        }
        DWORD status = 0;
        const auto hr = mft->ProcessOutput(0, 1, &o, &status);
        if (o.pEvents != nullptr) o.pEvents->Release();
        ComPtr<IMFSample> s;
        if (own != nullptr) s = own; else s.Attach(o.pSample);
        if (hr == MF_E_TRANSFORM_STREAM_CHANGE)
        {
            ComPtr<IMFMediaType> t;
            return SUCCEEDED(mft->GetOutputAvailableType(0, 0, &t)) && SUCCEEDED(mft->SetOutputType(0, t.Get(), 0));
        }
        if (FAILED(hr) || s == nullptr) return false;
        Packet p;
        LONGLONG t = 0;
        UINT32 key = 0;
        s->GetSampleTime(&t);
        s->GetUINT32(MFSampleExtension_CleanPoint, &key);
        ComPtr<IMFMediaBuffer> b;
        BYTE* data = nullptr;
        DWORD size = 0;
        if (SUCCEEDED(s->ConvertToContiguousBuffer(&b)) && SUCCEEDED(b->Lock(&data, nullptr, &size)))
        {
            p.t = t;
            p.key = key != 0;
            p.data = std::make_shared<std::vector<uint8_t>>(data, data + size);
            b->Unlock();
            if (size > 0 && onPacket) onPacket(std::move(p));
        }
        return true;
    }
};

// ---------------------------------------------------------------- Sound

// What the PC plays, or the microphone, turned by Windows into 48 kHz stereo
struct Tap
{
    explicit Tap(bool microphone) : mic(microphone) {}
    const bool mic;
    ComPtr<IMMDeviceEnumerator> all;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioCaptureClient> capture;
    juce::String id;
    int64_t checked = 0;

    ComPtr<IMMDevice> chosen(juce::String& name)
    {
        ComPtr<IMMDevice> d;
        LPWSTR s = nullptr;
        if (all == nullptr) CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&all));
        if (all != nullptr && SUCCEEDED(all->GetDefaultAudioEndpoint(mic ? eCapture : eRender, eConsole, &d)) && SUCCEEDED(d->GetId(&s))) name = juce::String(s);
        CoTaskMemFree(s);
        return d;
    }

    void open()
    {
        client.Reset();
        capture.Reset();
        id = {};
        auto d = chosen(id);
        if (d == nullptr || FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) client.GetAddressOf()))) return;
        WAVEFORMATEX f { WAVE_FORMAT_PCM, 2, kRate, kRate * 4, 4, 16, 0 };
        const DWORD flags = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY | (mic ? 0 : AUDCLNT_STREAMFLAGS_LOOPBACK);
        if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, kSecond / 2, 0, &f, nullptr)) || FAILED(client->GetService(IID_PPV_ARGS(&capture)))
            || FAILED(client->Start())) { capture.Reset(); client.Reset(); }
    }

    void read(const std::function<void(Sound)>& push)
    {
        // Another headset plugged in or chosen: follow it
        if (now() - checked > 2 * kSecond)
        {
            checked = now();
            juce::String current;
            chosen(current);
            if (capture == nullptr || current != id) open();
        }
        if (capture == nullptr) return;
        for (;;)
        {
            BYTE* data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            UINT64 at = 0;
            const auto hr = capture->GetBuffer(&data, &frames, &flags, nullptr, &at);
            if (FAILED(hr)) { capture.Reset(); return; }  // unplugged: opened again within 2 s
            if (hr == AUDCLNT_S_BUFFER_EMPTY || frames == 0) return;
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) == 0)
                push({ (flags & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR) != 0 ? now() : (int64_t) at,
                       std::make_shared<std::vector<int16_t>>((int16_t*) data, (int16_t*) data + frames * 2) });
            capture->ReleaseBuffer(frames);
        }
    }
};

// ---------------------------------------------------------------- Screen

struct Screen
{
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<ID3D11VideoDevice> video;
    ComPtr<ID3D11VideoContext> videoContext;
    ComPtr<IDXGIOutput1> output;
    ComPtr<IDXGIOutputDuplication> copy;
    ComPtr<IMFDXGIDeviceManager> manager;
    ComPtr<IMFVideoSampleAllocatorEx> pool;
    ComPtr<ID3D11VideoProcessorEnumerator> kinds;
    ComPtr<ID3D11VideoProcessor> processor;
    ComPtr<ID3D11Texture2D> last;                  // the newest picture, kept for the next tick
    ComPtr<ID3D11VideoProcessorInputView> source;
    std::map<std::pair<ID3D11Texture2D*, UINT>, ComPtr<ID3D11VideoProcessorOutputView>> targets;
    UINT vendor = 0;
    int w = 0, h = 0, outW = 0, outH = 0;

    // The graphics card and the output that drive this monitor; "" when all is well. encode: to record, not only to look
    juce::String find(const juce::String& name, bool encode = true)
    {
        ComPtr<IDXGIFactory1> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return "DXGI";
        ComPtr<IDXGIAdapter1> adapter;
        for (UINT i = 0; factory->EnumAdapters1(i, adapter.ReleaseAndGetAddressOf()) == S_OK; ++i)
        {
            ComPtr<IDXGIOutput> o;
            for (UINT k = 0; adapter->EnumOutputs(k, o.ReleaseAndGetAddressOf()) == S_OK; ++k)
            {
                DXGI_OUTPUT_DESC d {};
                o->GetDesc(&d);
                if (juce::String(d.DeviceName) != name) continue;
                DXGI_ADAPTER_DESC1 a {};
                adapter->GetDesc1(&a);
                vendor = a.VendorId;
                if (FAILED(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT | (encode ? D3D11_CREATE_DEVICE_VIDEO_SUPPORT : 0u),
                                             nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context))) return "D3D11";
                if (FAILED(o.As(&output))) return "DXGI 1.2";
                if (!encode) return {};
                ComPtr<ID3D10Multithread> safe;
                if (SUCCEEDED(device.As(&safe))) safe->SetMultithreadProtected(TRUE);
                // One tiny job per picture: it goes ahead of the game's queue instead of waiting behind it and stuttering
                ComPtr<IDXGIDevice> dxgi;
                if (SUCCEEDED(device.As(&dxgi))) dxgi->SetGPUThreadPriority(7);
                UINT token = 0;
                if (FAILED(device.As(&video)) || FAILED(context.As(&videoContext)) || FAILED(MFCreateDXGIDeviceManager(&token, &manager))
                    || FAILED(manager->ResetDevice(device.Get(), token))) return "D3D11 video";
                return {};
            }
        }
        return tx("écran introuvable");
    }
    static juce::String tx(const char* s) { return juce::String::fromUTF8(s); }

    // (Re)starts the copy: a game changing the screen mode ends it
    bool duplicate()
    {
        copy.Reset();
        if (FAILED(output->DuplicateOutput(device.Get(), &copy))) return false;
        DXGI_OUTDUPL_DESC d {};
        copy->GetDesc(&d);
        if ((int) d.ModeDesc.Width != w || (int) d.ModeDesc.Height != h) { w = (int) d.ModeDesc.Width; h = (int) d.ModeDesc.Height; last.Reset(); processor.Reset(); }
        return true;
    }

    // shortcut: a screen turned to portrait is recorded lying on its side; use d.Rotation in the processor if someone plays that way
    bool prepare(int fps)
    {
        targets.clear();
        source.Reset();
        D3D11_TEXTURE2D_DESC t {};
        t.Width = (UINT) w; t.Height = (UINT) h;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        t.SampleDesc.Count = 1;
        t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(device->CreateTexture2D(&t, nullptr, last.ReleaseAndGetAddressOf()))) return false;
        D3D11_VIDEO_PROCESSOR_CONTENT_DESC c {};
        c.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
        c.InputFrameRate = c.OutputFrameRate = { (UINT) fps, 1 };
        c.InputWidth = (UINT) w; c.InputHeight = (UINT) h;
        c.OutputWidth = (UINT) outW; c.OutputHeight = (UINT) outH;
        c.Usage = D3D11_VIDEO_USAGE_OPTIMAL_SPEED;
        if (FAILED(video->CreateVideoProcessorEnumerator(&c, kinds.ReleaseAndGetAddressOf()))
            || FAILED(video->CreateVideoProcessor(kinds.Get(), 0, processor.ReleaseAndGetAddressOf()))) return false;
        D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC in {};
        in.ViewDimension = D3D11_VPIV_DIMENSION_TEXTURE2D;
        if (FAILED(video->CreateVideoProcessorInputView(last.Get(), kinds.Get(), &in, &source))) return false;
        D3D11_VIDEO_PROCESSOR_COLOR_SPACE rgb {}, yuv {};
        yuv.YCbCr_Matrix = 1;   // BT.709
        yuv.Nominal_Range = D3D11_VIDEO_PROCESSOR_NOMINAL_RANGE_16_235;
        videoContext->VideoProcessorSetStreamColorSpace(processor.Get(), 0, &rgb);
        videoContext->VideoProcessorSetOutputColorSpace(processor.Get(), &yuv);
        videoContext->VideoProcessorSetStreamAutoProcessingMode(processor.Get(), 0, FALSE);
        return true;
    }

    bool makePool(int fps)
    {
        ComPtr<IMFAttributes> a;
        MFCreateAttributes(&a, 2);
        a->SetUINT32(MF_SA_D3D11_BINDFLAGS, D3D11_BIND_RENDER_TARGET);
        a->SetUINT32(MF_SA_D3D11_USAGE, D3D11_USAGE_DEFAULT);
        return SUCCEEDED(MFCreateVideoSampleAllocatorEx(IID_PPV_ARGS(&pool))) && SUCCEEDED(pool->SetDirectXManager(manager.Get()))
               && SUCCEEDED(pool->InitializeSampleAllocatorEx(3, 10, a.Get(), videoType(MFVideoFormat_NV12, outW, outH, fps, 0).Get()));
    }

    enum class Got { fresh, same, lost };
    // The newest picture, if the screen changed since the last call (whatever happened in between is skipped, at no cost)
    Got grab(int fps)
    {
        if (copy == nullptr) return Got::lost;
        DXGI_OUTDUPL_FRAME_INFO info {};
        ComPtr<IDXGIResource> r;
        const auto hr = copy->AcquireNextFrame(0, &info, &r);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) return Got::same;
        if (FAILED(hr)) { copy.Reset(); return Got::lost; }
        ComPtr<ID3D11Texture2D> t;
        const bool fresh = info.LastPresentTime.QuadPart != 0 && SUCCEEDED(r.As(&t)) && (processor != nullptr || prepare(fps));
        if (fresh) context->CopyResource(last.Get(), t.Get());
        copy->ReleaseFrame();
        return fresh ? Got::fresh : Got::same;
    }

    // `last`, resized and in the encoder's colours, on the card; nullptr when the encoder still holds every picture of the pool
    ComPtr<IMFSample> convert()
    {
        ComPtr<IMFSample> s;
        ComPtr<IMFMediaBuffer> b;
        ComPtr<IMFDXGIBuffer> d;
        ComPtr<ID3D11Texture2D> t;
        UINT slice = 0;
        if (processor == nullptr || FAILED(pool->AllocateSample(&s)) || FAILED(s->GetBufferByIndex(0, &b)) || FAILED(b.As(&d)) || FAILED(d->GetResource(IID_PPV_ARGS(&t)))
            || FAILED(d->GetSubresourceIndex(&slice))) return {};
        auto& view = targets[{ t.Get(), slice }];
        if (view == nullptr)
        {
            D3D11_TEXTURE2D_DESC desc {};
            t->GetDesc(&desc);
            D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC o {};
            o.ViewDimension = desc.ArraySize > 1 ? D3D11_VPOV_DIMENSION_TEXTURE2DARRAY : D3D11_VPOV_DIMENSION_TEXTURE2D;
            if (desc.ArraySize > 1) { o.Texture2DArray.FirstArraySlice = slice; o.Texture2DArray.ArraySize = 1; }
            if (FAILED(video->CreateVideoProcessorOutputView(t.Get(), kinds.Get(), &o, &view))) { targets.erase({ t.Get(), slice }); return {}; }
        }
        D3D11_VIDEO_PROCESSOR_STREAM in {};
        in.Enable = TRUE;
        in.pInputSurface = source.Get();
        if (FAILED(videoContext->VideoProcessorBlt(processor.Get(), view.Get(), 0, 1, &in))) return {};
        DWORD size = 0;
        if (SUCCEEDED(b->GetMaxLength(&size))) b->SetCurrentLength(size);
        return s;
    }
};

// How bright a picture of the screen is: a few of its lines, copied by the card and read once they are there
struct Gauge
{
    ComPtr<ID3D11Texture2D> lines;
    UINT width = 0;
    bool waiting = false;

    void copy(Screen& s, ID3D11Texture2D* picture)
    {
        D3D11_TEXTURE2D_DESC t {};
        picture->GetDesc(&t);
        if (t.Format != DXGI_FORMAT_B8G8R8A8_UNORM) return;
        if (width != std::exchange(width, t.Width) || lines == nullptr)
        {
            t.Height = (UINT) kEyeLines;
            t.MipLevels = t.ArraySize = 1;
            t.SampleDesc = { 1, 0 };
            t.Usage = D3D11_USAGE_STAGING;
            t.BindFlags = t.MiscFlags = 0;
            t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            if (FAILED(s.device->CreateTexture2D(&t, nullptr, lines.ReleaseAndGetAddressOf()))) { waiting = false; return; }
            picture->GetDesc(&t);
        }
        for (int i = 0; i < kEyeLines; ++i)
        {
            const auto y = (UINT) eyeLine(i, (int) t.Height);
            const D3D11_BOX line { 0, y, 0, t.Width, y + 1, 1 };
            s.context->CopySubresourceRegion(lines.Get(), 0, 0, (UINT) i, 0, picture, 0, &line);
        }
        s.context->Flush();
        waiting = true;
    }

    bool read(Screen& s, std::atomic<int>& measured)
    {
        D3D11_MAPPED_SUBRESOURCE m {};
        if (!waiting || FAILED(s.context->Map(lines.Get(), 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m))) return false;
        Histogram h {};
        for (int i = 0; i < kEyeLines; ++i)
            for (UINT x = 0; x < width; x += 4)
            {
                const auto* p = (const uint8_t*) m.pData + (size_t) i * m.RowPitch + (size_t) x * 4;
                ++h[(size_t) luma(p[2], p[1], p[0])];
            }
        s.context->Unmap(lines.Get(), 0);
        waiting = false;
        const auto l = light(h);
        measured = l.middle << 8 | l.bright;
        return true;
    }
};

// ---------------------------------------------------------------- MP4

ComPtr<IMFMediaType> audioType(const GUID& format, UINT32 bytes)
{
    ComPtr<IMFMediaType> t;
    MFCreateMediaType(&t);
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    t->SetGUID(MF_MT_SUBTYPE, format);
    t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, kRate);
    t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
    t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, bytes);
    if (format == MFAudioFormat_PCM) t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
    return t;
}

bool writeClip(const juce::File& file, const std::vector<Packet>& video, const std::vector<int16_t>& sound, int w, int h, int fps, int bitrate)
{
    if (video.empty()) return false;
    const auto header = sequenceHeader(*video.front().data);
    ComPtr<IMFAttributes> a;
    MFCreateAttributes(&a, 1);
    a->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE);
    ComPtr<IMFSinkWriter> writer;
    if (header.empty() || FAILED(MFCreateSinkWriterFromURL(file.getFullPathName().toWideCharPointer(), nullptr, a.Get(), &writer))) return false;

    auto vt = videoType(MFVideoFormat_H264, w, h, fps, bitrate);  // already compressed: written as it is
    vt->SetBlob(MF_MT_MPEG_SEQUENCE_HEADER, header.data(), (UINT32) header.size());
    DWORD v = 0, s = 0;
    if (FAILED(writer->AddStream(vt.Get(), &v)) || FAILED(writer->SetInputMediaType(v, vt.Get(), nullptr))) return false;
    const auto pcm = audioType(MFAudioFormat_PCM, kRate * 4);
    if (FAILED(writer->AddStream(audioType(MFAudioFormat_AAC, 20000).Get(), &s)) || FAILED(writer->SetInputMediaType(s, pcm.Get(), nullptr))
        || FAILED(writer->BeginWriting())) return false;

    auto write = [&](DWORD stream, const void* data, size_t bytes, int64_t t, int64_t length, bool key)
    {
        ComPtr<IMFSample> out;
        ComPtr<IMFMediaBuffer> b;
        BYTE* p = nullptr;
        if (FAILED(MFCreateSample(&out)) || FAILED(MFCreateMemoryBuffer((DWORD) bytes, &b)) || FAILED(b->Lock(&p, nullptr, nullptr))) return false;
        std::memcpy(p, data, bytes);
        b->Unlock();
        b->SetCurrentLength((DWORD) bytes);
        out->AddBuffer(b.Get());
        out->SetSampleTime(t);
        out->SetSampleDuration(length);
        if (key) out->SetUINT32(MFSampleExtension_CleanPoint, TRUE);
        return SUCCEEDED(writer->WriteSample(stream, out.Get()));
    };
    const auto t0 = video.front().t;
    size_t done = 0;  // sound frames written, kept just ahead of the pictures so the file plays from the start
    const size_t total = sound.size() / 2, piece = kRate / 10;
    for (size_t i = 0; i < video.size(); ++i)
    {
        const auto t = video[i].t - t0, end = i + 1 < video.size() ? video[i + 1].t - t0 : t + kSecond / fps;
        for (; done < total && (int64_t) done * kSecond / kRate <= t; done += piece)
        {
            const auto n = std::min(piece, total - done);
            if (!write(s, sound.data() + done * 2, n * 4, (int64_t) done * kSecond / kRate, (int64_t) n * kSecond / kRate, false)) return false;
        }
        if (!write(v, video[i].data->data(), video[i].data->size(), t, std::max<int64_t>(1, end - t), video[i].key)) return false;
    }
    return SUCCEEDED(writer->Finalize());
}
}

// ---------------------------------------------------------------- Recorder

struct Recorder::Impl
{
    std::thread worker;
    std::atomic<bool> quit { false }, paused { false }, running { false }, saving { false }, measuring { false };
    std::atomic<int> measured { -1 };  // for Eye: middle << 8 | bright, -1 once it is taken
    mutable std::mutex lock;  // everything below
    ClipBuffer buffer;
    juce::String device, encoder, error;
    ClipSettings settings;
    int outW = 0, outH = 0;

    void fail(const juce::String& e) { const std::lock_guard<std::mutex> l(lock); error = e; }

    void run()
    {
        // The app as a whole runs on slow, efficient cores; this thread wakes 60 times a second and must be on time
        struct { ULONG version, controlMask, stateMask; } full { 1, 1, 0 };
        SetThreadInformation(GetCurrentThread(), (THREAD_INFORMATION_CLASS) 3 /* ThreadPowerThrottling */, &full, sizeof(full));
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        const Session session;
        if (!session.ok) { fail(juce::String::fromUTF8("Il manque le « Media Feature Pack » de Windows (éditions N).")); return; }
        Screen screen;
        if (const auto e = screen.find(device); e.isNotEmpty()) { fail(juce::String::fromUTF8("Écran inaccessible : ") + e); return; }
        for (int i = 0; i < 20 && !screen.duplicate() && !quit; ++i) Sleep(250);  // a game still opening can hold the screen for a few seconds
        if (screen.copy == nullptr) { if (!quit) fail(juce::String::fromUTF8("Windows ne laisse pas copier cet écran.")); return; }

        const int fps = settings.fps;
        const float shape = (float) screen.w / (float) juce::jmax(1, screen.h);
        screen.outH = juce::jmin(settings.height, screen.h) & ~1;
        screen.outW = juce::roundToInt((float) screen.outH * shape) & ~1;
        Encoder enc;
        if (!screen.makePool(fps) || !enc.open(screen.manager.Get(), screen.vendor, false, screen.outW, screen.outH, fps, clipBitrate(screen.outH, fps)))
        {
            fail(juce::String::fromUTF8("Ta carte graphique n'a pas de puce vidéo utilisable. Sans elle, les clips feraient perdre trop de FPS."));
            return;
        }
        {
            const std::lock_guard<std::mutex> l(lock);
            outW = screen.outW;
            outH = screen.outH;
            encoder = enc.name;
            buffer.keep = settings.seconds * kSecond;
        }
        enc.onPacket = [this](Packet p) { const std::lock_guard<std::mutex> l(lock); buffer.push(std::move(p)); };
        Tap game(false), mic(true);
        Gauge gauge;
        int64_t looked = 0;

        // Windows 10 1803+: wakes within half a millisecond without raising the whole system's clock
        HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
        const auto step = kSecond / fps;
        auto next = now(), sent = (int64_t) 0;
        bool wasPaused = false, waiting = false;  // waiting: a picture the encoder had no room for
        int bad = 0;
        while (!quit)
        {
            next += step;
            if (const auto late = now() - next; late > kSecond / 4) next += late;  // after a freeze, don't race to catch up
            const auto wait = next - now();
            if (wait > 0)
            {
                LARGE_INTEGER due;
                due.QuadPart = -wait;
                if (timer != nullptr && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(timer, 200);
                else Sleep((DWORD) (wait / 10000));
            }
            if (paused) { wasPaused = true; Sleep(100); next = now(); continue; }
            if (wasPaused) { wasPaused = false; const std::lock_guard<std::mutex> l(lock); buffer.clear(); }
            const auto got = screen.grab(fps);
            if (got == Screen::Got::lost)
            {
                Sleep(200);
                screen.duplicate();
                next = now();
                continue;
            }
            // A still screen costs nothing: the same picture is only sent again twice a second
            const auto t = now();
            if (measuring && screen.last != nullptr && t - looked > kSecond * 3 / 10) { looked = t; gauge.copy(screen, screen.last.Get()); }
            gauge.read(screen, measured);
            waiting = waiting || got == Screen::Got::fresh;
            if ((waiting || t - sent > kSecond / 2) && enc.ready())
            {
                if (auto s = screen.convert())
                {
                    s->SetSampleTime(t);
                    s->SetSampleDuration(step);
                    bad = SUCCEEDED(enc.feed(s.Get())) ? 0 : bad + 1;
                    waiting = false;
                    sent = t;
                }
                if (bad > 30) { fail(juce::String::fromUTF8("L'encodeur vidéo s'est arrêté.")); break; }
            }
            else enc.pump();
            game.read([this](Sound s) { const std::lock_guard<std::mutex> l(lock); buffer.game.push_back(std::move(s)); });
            if (settings.mic) mic.read([this](Sound s) { const std::lock_guard<std::mutex> l(lock); buffer.mic.push_back(std::move(s)); });
        }
        if (timer != nullptr) CloseHandle(timer);
    }
};

Recorder::Recorder() : impl(std::make_unique<Impl>()) {}
Recorder::~Recorder()
{
    stop();
    while (impl->saving) Sleep(20);  // a clip being written ends first
}

void Recorder::start(const juce::String& device, const ClipSettings& s)
{
    stop();
    impl->quit = impl->paused = false;
    impl->device = device;
    impl->settings = s;
    impl->error = impl->encoder = {};
    impl->running = true;
    impl->worker = std::thread([i = impl.get()] { i->run(); i->running = false; });
}

void Recorder::stop()
{
    impl->quit = true;
    if (impl->worker.joinable()) impl->worker.join();
    const std::lock_guard<std::mutex> l(impl->lock);
    impl->buffer = {};
}

bool Recorder::isRunning() const { return impl->running; }
void Recorder::setPaused(bool p) { impl->paused = p; }
juce::String Recorder::device() const { return impl->device; }
juce::String Recorder::encoder() const { const std::lock_guard<std::mutex> l(impl->lock); return impl->encoder; }
juce::String Recorder::error() const { const std::lock_guard<std::mutex> l(impl->lock); return impl->error; }

void Recorder::save(const juce::File& mp4, std::function<void(bool)> done)
{
    if (impl->saving.exchange(true)) return;  // the previous one is still being written
    // The pieces are shared, not copied: taking them is instant and the recording goes on
    ClipBuffer b;
    int w, h;
    ClipSettings s;
    {
        const std::lock_guard<std::mutex> l(impl->lock);
        b = impl->buffer;
        w = impl->outW; h = impl->outH;
        s = impl->settings;
    }
    std::thread([i = impl.get(), b = std::move(b), w, h, s, mp4, done]
    {
        bool ok = false;
        {
            const Session session;
            if (session.ok && !b.video.empty())
            {
                const auto t0 = b.video.front().t, t1 = b.video.back().t + kSecond / s.fps;
                mp4.getParentDirectory().createDirectory();
                ok = writeClip(mp4, { b.video.begin(), b.video.end() }, mixdown({ &b.game, &b.mic }, t0, t1), w, h, s.fps, clipBitrate(h, s.fps));
                if (!ok) mp4.deleteFile();
            }
        }
        juce::MessageManager::callAsync([done, ok] { done(ok); });
        i->saving = false;
    }).detach();
}

// ---------------------------------------------------------------- Eye

struct Eye::Impl
{
    std::thread worker;
    std::mutex lock;  // device and quit
    std::condition_variable wake;
    juce::String device;
    bool quit = false;
    std::atomic<int> measured { -1 };

    void run()
    {
        std::unique_ptr<Screen> screen;
        Gauge gauge;
        juce::String open;
        bool held = false;
        std::unique_lock<std::mutex> l(lock);
        while (!quit)
        {
            if (device != open)
            {
                open = device;
                held = false;
                gauge = {};
                screen.reset();
            }
            if (open.isEmpty()) { wake.wait(l); continue; }
            l.unlock();
            if (screen == nullptr)
            {
                screen = std::make_unique<Screen>();
                if (screen->find(open, false).isNotEmpty()) screen->output.Reset();
            }
            if (screen->output != nullptr) look(*screen, gauge, held);
            l.lock();
            wake.wait_for(l, std::chrono::milliseconds(280), [&] { return quit || device != open; });
        }
    }

    void look(Screen& s, Gauge& g, bool& held)
    {
        if (s.copy == nullptr) { held = false; if (!s.duplicate()) return; }  // the game is changing the screen mode: next time
        // The picture is kept until the next look: Windows then has nothing to copy for us in between
        if (std::exchange(held, false)) s.copy->ReleaseFrame();
        DXGI_OUTDUPL_FRAME_INFO info {};
        ComPtr<IDXGIResource> r;
        ComPtr<ID3D11Texture2D> t;
        const auto hr = s.copy->AcquireNextFrame(100, &info, &r);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) return;  // nothing moved
        if (FAILED(hr)) { s.copy.Reset(); return; }
        held = true;
        if (info.LastPresentTime.QuadPart != 0 && SUCCEEDED(r.As(&t))) g.copy(s, t.Get());
        for (int i = 0; i < 5 && g.waiting; ++i) { Sleep(12); g.read(s, measured); }
    }
};

Eye::Eye(Recorder& r) : impl(std::make_unique<Impl>()), recorder(r) {}
Eye::~Eye()
{
    { const std::lock_guard<std::mutex> l(impl->lock); impl->quit = true; }
    impl->wake.notify_all();
    if (impl->worker.joinable()) impl->worker.join();
}

void Eye::watch(const juce::String& device)
{
    watched = device;
    const bool there = device.isNotEmpty() && recorder.isRunning() && recorder.device() == device;
    recorder.impl->measuring = there;
    const auto own = there ? juce::String() : device;
    {
        const std::lock_guard<std::mutex> l(impl->lock);
        if (impl->device == own) return;
        impl->device = own;
    }
    if (!impl->worker.joinable()) impl->worker = std::thread([i = impl.get()] { i->run(); });
    impl->wake.notify_all();
}

bool Eye::look(Light& l)
{
    watch(watched);  // the recorder may have started or stopped on that screen
    const int m = (recorder.impl->measuring ? recorder.impl->measured : impl->measured).exchange(-1);
    if (m >= 0) l = { m >> 8, m & 255 };
    return m >= 0;
}

juce::String Eye::selfTest()
{
    static HBRUSH brush = nullptr;
    WNDCLASSW c {};
    c.lpfnWndProc = [](HWND h, UINT m, WPARAM w, LPARAM l) -> LRESULT
    {
        if (m != WM_ERASEBKGND) return DefWindowProcW(h, m, w, l);
        RECT r {};
        GetClientRect(h, &r);
        return FillRect((HDC) w, &r, brush);
    };
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = L"VXEyeTest";
    RegisterClassW(&c);
    HWND h = CreateWindowExW(WS_EX_TOPMOST, c.lpszClassName, L"", WS_POPUP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr);
    MONITORINFOEXW mi {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi);
    Recorder off;
    Eye eye(off);
    eye.watch(juce::String(mi.szDevice));
    juce::String report;
    for (int grey : { 14, 180 })
    {
        brush = CreateSolidBrush(RGB(grey, grey, grey));
        ShowWindow(h, SW_SHOWNOACTIVATE);
        Light l { -1, -1 };
        for (int i = 0; i < 200; ++i)
        {
            MSG m;
            if (i % 10 == 0) RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
            Sleep(10);
            eye.look(l);
        }
        report << "grey " << grey << ": " << l.middle << " / " << l.bright << "\n";
        if (l.middle >= 0 && std::abs(l.middle - grey) > 6) report << "FAILED\n";
        DeleteObject(brush);
    }
    DestroyWindow(h);
    return report;
}

// One pass: decoded, resized, one picture out of two at 60 FPS, compressed again
static juce::String shrinkOnce(const juce::File& from, const juce::File& to, juce::int64 maxBytes, double& seconds, int maxHeight)
{
    constexpr int fps = 30;
    const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, sound = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    ComPtr<IMFAttributes> a;
    MFCreateAttributes(&a, 1);
    a->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);  // resizes
    ComPtr<IMFSourceReader> r;
    if (FAILED(MFCreateSourceReaderFromURL(from.getFullPathName().toWideCharPointer(), a.Get(), &r))) return "open";
    PROPVARIANT len;
    PropVariantInit(&len);
    if (FAILED(r->GetPresentationAttribute((DWORD) MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &len))) return "length";
    seconds = (double) len.uhVal.QuadPart / (double) kSecond;
    ComPtr<IMFMediaType> native;
    UINT32 w = 0, h = 0;
    if (FAILED(r->GetNativeMediaType(video, 0, &native)) || FAILED(MFGetAttributeSize(native.Get(), MF_MT_FRAME_SIZE, &w, &h)) || h == 0) return "size";
    const int height = std::min((int) h, maxHeight > 0 ? maxHeight : shareHeight(seconds)) & ~1, width = (int) std::lround((double) w * height / h / 2) * 2;
    const auto nv12 = videoType(MFVideoFormat_NV12, width, height, fps, 0);
    ComPtr<IMFMediaType> scaled;  // no frame rate here: the reader keeps the file's
    MFCreateMediaType(&scaled);
    scaled->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    scaled->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    MFSetAttributeSize(scaled.Get(), MF_MT_FRAME_SIZE, (UINT32) width, (UINT32) height);
    if (FAILED(r->SetCurrentMediaType(video, nullptr, scaled.Get()))) return "resize";
    const auto pcm = audioType(MFAudioFormat_PCM, kRate * 4);
    const bool hasSound = SUCCEEDED(r->SetCurrentMediaType(sound, nullptr, pcm.Get()));

    ComPtr<IMFSinkWriter> writer;
    DWORD v = 0, s = 0;
    to.deleteFile();
    if (FAILED(MFCreateSinkWriterFromURL(to.getFullPathName().toWideCharPointer(), nullptr, nullptr, &writer))
        || FAILED(writer->AddStream(videoType(MFVideoFormat_H264, width, height, fps, shareBitrate(seconds, maxBytes)).Get(), &v))
        || FAILED(writer->SetInputMediaType(v, nv12.Get(), nullptr))) return "encoder";
    if (hasSound && (FAILED(writer->AddStream(audioType(MFAudioFormat_AAC, 12000).Get(), &s)) || FAILED(writer->SetInputMediaType(s, pcm.Get(), nullptr)))) return "sound";
    if (FAILED(writer->BeginWriting())) return "begin";

    DWORD soundIndex = MAXDWORD;
    int64_t next = 0;
    for (int open = hasSound ? 2 : 1; open > 0;)
    {
        DWORD flags = 0, stream = 0;
        LONGLONG t = 0;
        ComPtr<IMFSample> x;
        if (FAILED(r->ReadSample((DWORD) MF_SOURCE_READER_ANY_STREAM, 0, &stream, &flags, &t, &x))) return "read";
        if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) --open;
        if (x == nullptr) continue;
        if (soundIndex == MAXDWORD)  // which stream number is the sound
        {
            ComPtr<IMFMediaType> m;
            GUID major {};
            for (DWORD i = 0; SUCCEEDED(r->GetCurrentMediaType(i, &m)); ++i, m.Reset())
                if (SUCCEEDED(m->GetMajorType(&major)) && major == MFMediaType_Audio) soundIndex = i;
            if (soundIndex == MAXDWORD) --soundIndex;
        }
        if (stream == soundIndex) { if (hasSound && FAILED(writer->WriteSample(s, x.Get()))) return "write sound"; continue; }
        if (t < next) continue;
        next = std::max<int64_t>(next + kSecond / fps, t - kSecond / fps) - (next == 0 ? kSecond / (fps * 4) : 0);  // a quarter of a frame early: times are rounded
        x->SetSampleDuration(kSecond / fps);
        if (FAILED(writer->WriteSample(v, x.Get()))) return "write picture";
    }
    return SUCCEEDED(writer->Finalize()) ? juce::String() : juce::String("finish");
}

bool shrinkClip(const juce::File& from, const juce::File& to, juce::int64 maxBytes, double& seconds, int maxHeight)
{
    const Session session;
    if (!session.ok) return false;
    auto aim = maxBytes;
    for (int i = 0; i < 3; ++i)  // the encoder only aims at a size
    {
        if (const auto e = shrinkOnce(from, to, aim, seconds, maxHeight); e.isNotEmpty()) { juce::Logger::writeToLog("shrink: " + e); return false; }
        if (to.getSize() <= maxBytes) return true;
        aim = (juce::int64) ((double) aim * (double) maxBytes / (double) to.getSize() * 0.9);
    }
    return false;
}

juce::Image videoThumbnail(const juce::File& file)
{
    const Session session;
    ComPtr<IShellItemImageFactory> f;
    HBITMAP bmp = nullptr;
    if (FAILED(SHCreateItemFromParsingName(file.getFullPathName().toWideCharPointer(), nullptr, IID_PPV_ARGS(&f)))
        || FAILED(f->GetImage({ 400, 225 }, SIIGBF_THUMBNAILONLY | SIIGBF_BIGGERSIZEOK, &bmp))) return {};
    BITMAP b {};
    GetObjectW(bmp, sizeof(b), &b);
    juce::Image out(juce::Image::ARGB, (int) b.bmWidth, (int) b.bmHeight, true, juce::SoftwareImageType());
    BITMAPINFO bi {};
    bi.bmiHeader = { sizeof(BITMAPINFOHEADER), b.bmWidth, -b.bmHeight, 1, 32, BI_RGB };
    std::vector<uint32_t> px((size_t) b.bmWidth * (size_t) b.bmHeight);
    HDC dc = GetDC(nullptr);
    const bool ok = GetDIBits(dc, bmp, 0, (UINT) b.bmHeight, px.data(), &bi, DIB_RGB_COLORS) != 0;
    ReleaseDC(nullptr, dc);
    DeleteObject(bmp);
    if (!ok) return {};
    {
        juce::Image::BitmapData d(out, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < out.getHeight(); ++y)
            for (int x = 0; x < out.getWidth(); ++x)
                *(uint32_t*) d.getPixelPointer(x, y) = px[(size_t) (y * out.getWidth() + x)] | 0xff000000u;
    }
    return out;
}

void savedSound() { MessageBeep(MB_OK); }

static bool hasTrack(IMFSourceReader* r, const GUID& kind)
{
    ComPtr<IMFMediaType> t;
    GUID major {};
    for (DWORD i = 0; SUCCEEDED(r->GetNativeMediaType(i, 0, &t)); ++i, t.Reset())
        if (SUCCEEDED(t->GetMajorType(&major)) && major == kind) return true;
    return false;
}

juce::String clipSelfTest(const juce::File& mp4)
{
    const Session session;
    if (!session.ok) return "Media Foundation absent";
    constexpr int w = 640, h = 360, fps = 30, seconds = 8;
    ClipBuffer b;
    b.keep = 4 * kSecond;
    Encoder enc;
    enc.onPacket = [&](Packet p) { b.push(std::move(p)); };
    if (!enc.open(nullptr, 0, true, w, h, fps, 2000000)) return "no encoder";
    for (int i = 0; i < seconds * fps; ++i)
    {
        ComPtr<IMFSample> s;
        ComPtr<IMFMediaBuffer> m;
        BYTE* p = nullptr;
        MFCreateSample(&s);
        MFCreateMemoryBuffer(w * h * 3 / 2, &m);
        m->Lock(&p, nullptr, nullptr);
        for (int k = 0; k < w * h; ++k) p[k] = (BYTE) (16 + (k + i * 4) % 200);
        std::memset(p + w * h, 128, w * h / 2);
        m->Unlock();
        m->SetCurrentLength(w * h * 3 / 2);
        s->AddBuffer(m.Get());
        s->SetSampleTime(i * kSecond / fps);
        s->SetSampleDuration(kSecond / fps);
        if (FAILED(enc.feed(s.Get()))) return "encode " + juce::String(i);
        auto pcm = std::make_shared<std::vector<int16_t>>();
        for (int k = 0; k < kRate / fps; ++k) { const auto x = (int16_t) (8000 * std::sin((i * kRate / fps + k) * 0.0576)); pcm->push_back(x); pcm->push_back(x); }
        b.game.push_back({ i * kSecond / fps, pcm });
    }
    enc.mft->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0);
    enc.pump();
    if (b.video.empty() || !b.video.front().key) return "buffer";
    const auto t0 = b.video.front().t, t1 = b.video.back().t + kSecond / fps;
    if (!writeClip(mp4, { b.video.begin(), b.video.end() }, mixdown({ &b.game, &b.mic }, t0, t1), w, h, fps, 2000000)) return "write";

    // Read back with Windows' own decoder: every picture must decode, in a size and a length that match
    ComPtr<IMFSourceReader> r;
    if (FAILED(MFCreateSourceReaderFromURL(mp4.getFullPathName().toWideCharPointer(), nullptr, &r))) return "read";
    ComPtr<IMFMediaType> nv12;
    MFCreateMediaType(&nv12);
    nv12->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    nv12->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    if (FAILED(r->SetCurrentMediaType((DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, nv12.Get()))) return "decoder";
    size_t pictures = 0, sounds = 0;
    for (auto [stream, n] : { std::pair<DWORD, size_t*> { (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, &pictures }, { (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM, &sounds } })
        for (;;)
        {
            DWORD flags = 0;
            ComPtr<IMFSample> s;
            if (FAILED(r->ReadSample(stream, 0, nullptr, &flags, nullptr, &s))) return "sample";
            if (s != nullptr) ++*n;
            if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) break;
        }
    PROPVARIANT len;
    PropVariantInit(&len);
    r->GetPresentationAttribute((DWORD) MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &len);
    const auto got = juce::String(pictures) + " pictures, " + juce::String(sounds) + " sounds, " + juce::String((double) len.uhVal.QuadPart / kSecond, 2) + " s";
    const bool good = pictures == b.video.size() && sounds > 50 && std::llabs((int64_t) len.uhVal.QuadPart - (t1 - t0)) < kSecond / 5 && t1 - t0 >= 4 * kSecond && t1 - t0 < 7 * kSecond;
    juce::Logger::writeToLog(got);
    if (good)  // the lighter copy for the forum: smaller picture, under the size asked, same length, still readable
    {
        r.Reset();
        const auto light = mp4.getSiblingFile("clip-light.mp4");
        double secs = 0;
        if (!shrinkClip(mp4, light, 260000, secs, 180)) return "shrink, " + juce::String(light.getSize()) + " bytes";
        ComPtr<IMFMediaType> t;
        UINT32 lw = 0, lh = 0;
        size_t shown = 0;
        if (FAILED(MFCreateSourceReaderFromURL(light.getFullPathName().toWideCharPointer(), nullptr, &r)) || FAILED(r->GetNativeMediaType((DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &t))
            || FAILED(MFGetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, &lw, &lh)) || lw != 320 || lh != 180) return "light copy: " + juce::String((int) lw) + "x" + juce::String((int) lh);
        for (DWORD flags = 0; (flags & MF_SOURCE_READERF_ENDOFSTREAM) == 0;)
        {
            ComPtr<IMFSample> x;
            if (FAILED(r->ReadSample((DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, nullptr, &flags, nullptr, &x))) return "light copy read";
            if (x != nullptr) ++shown;
        }
        if (shown + 3 < pictures || shown > pictures) return "light copy: " + juce::String(shown) + " pictures of " + juce::String(pictures);
        if (!hasTrack(r.Get(), MFMediaType_Audio)) return "light copy: no sound";
    }
    return good ? juce::String() : "wrong clip: " + got + ", expected " + juce::String(b.video.size()) + " / " + juce::String((double) (t1 - t0) / kSecond, 2) + " s";
}
}

#else
namespace vv
{
// shortcut: Linux builds only show the page; every call answers as if it worked, for testing the interface
struct Recorder::Impl { bool running = false; juce::String device; };
Recorder::Recorder() : impl(std::make_unique<Impl>()) {}
Recorder::~Recorder() = default;
void Recorder::start(const juce::String& d, const ClipSettings&) { impl->running = true; impl->device = d; }
void Recorder::stop() { impl->running = false; }
bool Recorder::isRunning() const { return impl->running; }
void Recorder::setPaused(bool) {}
juce::String Recorder::device() const { return impl->device; }
juce::String Recorder::encoder() const { return impl->running ? "NVIDIA H.264 Encoder MFT" : ""; }
juce::String Recorder::error() const { return {}; }
void Recorder::save(const juce::File& f, std::function<void(bool)> done) { f.create(); juce::MessageManager::callAsync([done] { done(true); }); }
bool shrinkClip(const juce::File& from, const juce::File& to, juce::int64, double& seconds, int) { seconds = 30; return from.copyFileTo(to); }
juce::Image videoThumbnail(const juce::File&) { return {}; }
void savedSound() {}
juce::String clipSelfTest(const juce::File&) { return "Windows only"; }
struct Eye::Impl {};
Eye::Eye(Recorder& r) : recorder(r) {}
Eye::~Eye() = default;
void Eye::watch(const juce::String& d) { watched = d; }
bool Eye::look(Light&) { return false; }
juce::String Eye::selfTest() { return {}; }
}
#endif
