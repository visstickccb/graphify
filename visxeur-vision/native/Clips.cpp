#include "ClipsPage.h"
#include "Preview.h"
#include "Montage.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <initguid.h>
#include "ScreenCopy.h"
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
#include <atomic>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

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
    bool silence = false;  // hand over the silences too
    ComPtr<IMMDeviceEnumerator> all;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioCaptureClient> capture;
    juce::String id;
    int64_t checked = 0;
    HRESULT error = S_OK;  // of the last opening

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
        if (FAILED(error = client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, kSecond / 2, 0, &f, nullptr)) || FAILED(client->GetService(IID_PPV_ARGS(&capture)))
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
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0) { if (silence) push({ (int64_t) at, std::make_shared<std::vector<int16_t>>(frames * 2) }); }  // what is in there means nothing
            else
                push({ (flags & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR) != 0 ? now() : (int64_t) at,
                       std::make_shared<std::vector<int16_t>>((int16_t*) data, (int16_t*) data + frames * 2) });
            capture->ReleaseBuffer(frames);
        }
    }
};

}

std::function<void(std::vector<float>&)> micReader()
{
    struct Com
    {
        const bool ok = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        ~Com() { if (ok) CoUninitialize(); }
    };
    struct Mic : Com { Tap tap { true }; };
    auto m = std::make_shared<Mic>();
    m->tap.silence = true;  // a word ends with one
    return [m](std::vector<float>& x)
    {
        m->tap.read([&](Sound s) { for (size_t i = 1; i < s.pcm->size(); i += 2) x.push_back((float) ((*s.pcm)[i - 1] + (*s.pcm)[i]) / 65536.0f); });
    };
}

bool micRefused()
{
    const auto was = CoInitializeEx(nullptr, COINIT_MULTITHREADED);  // the UI thread already is another kind: fine too
    Tap tap(true);
    tap.open();
    const bool no = tap.error == E_ACCESSDENIED;
    tap.client.Reset();
    tap.capture.Reset();
    tap.all.Reset();
    if (SUCCEEDED(was)) CoUninitialize();
    return no;
}

namespace
{
// ---------------------------------------------------------------- Screen

struct Screen : ScreenCopy
{
    ComPtr<ID3D11VideoDevice> video;
    ComPtr<ID3D11VideoContext> videoContext;
    ComPtr<IMFDXGIDeviceManager> manager;
    ComPtr<IMFVideoSampleAllocatorEx> pool;
    ComPtr<ID3D11VideoProcessorEnumerator> kinds;
    ComPtr<ID3D11VideoProcessor> processor;
    ComPtr<ID3D11Texture2D> last;                  // the newest picture, kept for the next tick
    ComPtr<ID3D11VideoProcessorInputView> source;
    std::map<std::pair<ID3D11Texture2D*, UINT>, ComPtr<ID3D11VideoProcessorOutputView>> targets;
    int outW = 0, outH = 0;
    bool soft = false;  // the build machine has no graphics card: the processor does its work, far too slowly for a game

    // encode: to record, not only to look
    juce::String find(const juce::String& name, bool encode = true)
    {
        const auto e = ScreenCopy::find(name, encode && !soft ? D3D11_CREATE_DEVICE_VIDEO_SUPPORT : 0u);
        if (e.isNotEmpty() || !encode || soft) return e;
        ComPtr<ID3D10Multithread> safe;
        if (SUCCEEDED(device.As(&safe))) safe->SetMultithreadProtected(TRUE);
        hurry();
        UINT token = 0;
        return FAILED(device.As(&video)) || FAILED(context.As(&videoContext)) || FAILED(MFCreateDXGIDeviceManager(&token, &manager))
               || FAILED(manager->ResetDevice(device.Get(), token)) ? "D3D11 video" : "";
    }

    bool duplicate()
    {
        const int wide = w, tall = h;
        if (!ScreenCopy::duplicate()) return false;
        if (w != wide || h != tall) { last.Reset(); processor.Reset(); }
        return true;
    }

    // shortcut: a screen turned to portrait is recorded lying on its side; use d.Rotation in the processor if someone plays that way
    bool prepare(int fps)
    {
        targets.clear();
        source.Reset();
        last = texture();
        if (last == nullptr) return false;
        if (soft) return true;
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
        if (soft) return true;
        ComPtr<IMFAttributes> a;
        MFCreateAttributes(&a, 2);
        a->SetUINT32(MF_SA_D3D11_BINDFLAGS, D3D11_BIND_RENDER_TARGET);
        a->SetUINT32(MF_SA_D3D11_USAGE, D3D11_USAGE_DEFAULT);
        return SUCCEEDED(MFCreateVideoSampleAllocatorEx(IID_PPV_ARGS(&pool))) && SUCCEEDED(pool->SetDirectXManager(manager.Get()))
               && SUCCEEDED(pool->InitializeSampleAllocatorEx(3, 10, a.Get(), videoType(MFVideoFormat_NV12, outW, outH, fps, 0).Get()));
    }

    enum class Got { fresh, same, lost };
    LONGLONG shown = 0;  // when the last picture came
    int stuck = 0;       // ms, the longest wait since the recorder took it
    // The newest picture, if the screen changed since the last call (whatever happened in between is skipped, at no cost)
    Got grab(int fps)
    {
        if (copy == nullptr) return Got::lost;
        DXGI_OUTDUPL_FRAME_INFO info {};
        ComPtr<IDXGIResource> r;
        const auto hr = copy->AcquireNextFrame(0, &info, &r);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) return Got::same;
        if (FAILED(hr)) { copy.Reset(); shown = 0; return Got::lost; }
        if (const auto p = info.LastPresentTime.QuadPart; p != 0)
        {
            static const LONGLONG perMs = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return std::max<LONGLONG>(1, f.QuadPart / 1000); }();
            if (const auto wait = (p - shown) / perMs; shown != 0 && wait >= 150 && wait <= 3000) stuck = std::max(stuck, (int) wait);  // longer: a loading
            shown = p;
        }
        ComPtr<ID3D11Texture2D> t;
        const bool fresh = info.LastPresentTime.QuadPart != 0 && SUCCEEDED(r.As(&t)) && ((soft ? last != nullptr : processor != nullptr) || prepare(fps));
        if (fresh) context->CopyResource(last.Get(), t.Get());
        copy->ReleaseFrame();
        return fresh ? Got::fresh : Got::same;
    }

    // `last`, resized and in the encoder's colours, on the card; nullptr when the encoder still holds every picture of the pool
    ComPtr<IMFSample> convert()
    {
        if (soft) return byHand();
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

    ComPtr<IMFSample> byHand()
    {
        if (last == nullptr) return {};
        D3D11_TEXTURE2D_DESC d {};
        last->GetDesc(&d);
        d.Usage = D3D11_USAGE_STAGING;
        d.BindFlags = d.MiscFlags = 0;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> here;
        ComPtr<IMFSample> s;
        ComPtr<IMFMediaBuffer> b;
        D3D11_MAPPED_SUBRESOURCE m {};
        BYTE* to = nullptr;
        const DWORD size = (DWORD) (outW * outH * 3 / 2);
        if (FAILED(MFCreateSample(&s)) || FAILED(MFCreateMemoryBuffer(size, &b)) || FAILED(s->AddBuffer(b.Get())) || FAILED(device->CreateTexture2D(&d, nullptr, &here))) return {};
        context->CopyResource(here.Get(), last.Get());
        if (FAILED(b->Lock(&to, nullptr, nullptr))) return {};
        const bool ok = SUCCEEDED(context->Map(here.Get(), 0, D3D11_MAP_READ, 0, &m));
        for (int y = 0; ok && y < outH; ++y)
            for (int x = 0; x < outW; ++x)
            {
                const auto* p = (const BYTE*) m.pData + (size_t) (y * h / outH) * m.RowPitch + (size_t) (x * w / outW) * 4;
                to[y * outW + x] = (BYTE) (16 + (47 * p[2] + 157 * p[1] + 16 * p[0]) / 256);
                if ((x | y) & 1) continue;
                auto* c = to + outW * outH + y / 2 * outW + x;
                c[0] = (BYTE) (128 + (112 * p[0] - 26 * p[2] - 86 * p[1]) / 256);
                c[1] = (BYTE) (128 + (112 * p[2] - 102 * p[1] - 10 * p[0]) / 256);
            }
        if (ok) context->Unmap(here.Get(), 0);
        b->Unlock();
        b->SetCurrentLength(size);
        return ok ? s : ComPtr<IMFSample>();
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
    std::atomic<bool> quit { false }, paused { false }, running { false }, saving[2] { false, false }, measuring { false }, strong { false };
    std::atomic<int> measured { -1 };  // for Eye: middle << 8 | bright, -1 once it is taken
    std::atomic<int> frozen { 0 };     // for froze()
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
        if (!session.ok) { fail(vxlang::tx("Il manque le « Media Feature Pack » de Windows (éditions N).")); return; }
        Screen screen;
        screen.soft = juce::SystemStats::getEnvironmentVariable("VXOPTIC_SOFT_VIDEO", {}).isNotEmpty();
        if (const auto e = screen.find(device); e.isNotEmpty()) { fail(vxlang::tx("Écran inaccessible : ") + e); return; }
        for (int i = 0; i < 20 && !screen.duplicate() && !quit; ++i) Sleep(250);  // a game still opening can hold the screen for a few seconds
        if (screen.copy == nullptr) { if (!quit) fail(vxlang::tx("Windows ne laisse pas copier cet écran.")); return; }

        const int fps = settings.fps;
        const float shape = (float) screen.w / (float) juce::jmax(1, screen.h);
        screen.outH = juce::jmin(settings.height, screen.h) & ~1;
        screen.outW = juce::roundToInt((float) screen.outH * shape) & ~1;
        Encoder enc;
        if (!screen.makePool(fps) || !enc.open(screen.manager.Get(), screen.vendor, screen.soft, screen.outW, screen.outH, fps, clipBitrate(screen.outH, fps)))
        {
            fail(vxlang::tx("Ta carte graphique n'a pas de puce vidéo utilisable. Sans elle, les clips feraient perdre trop de FPS."));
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
        auto gameEar = earFor(settings.ear, false), micEar = earFor(settings.ear, true);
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
            if (paused) { wasPaused = true; screen.shown = 0; Sleep(100); next = now(); continue; }
            if (wasPaused)
            {
                wasPaused = false;
                gameEar = earFor(settings.ear, false);
                micEar = earFor(settings.ear, true);
                const std::lock_guard<std::mutex> l(lock);
                buffer.clear();
            }
            const auto got = screen.grab(fps);
            if (const int s = std::exchange(screen.stuck, 0); s > frozen) frozen = s;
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
                if (bad > 30) { fail(vxlang::tx("L'encodeur vidéo s'est arrêté.")); break; }
            }
            else enc.pump();
            game.read([&](Sound s)
            {
                if (settings.ear > 0 && gameEar.feed(*s.pcm)) strong = true;
                const std::lock_guard<std::mutex> l(lock);
                buffer.game.push_back(std::move(s));
            });
            if (settings.mic || settings.ear > 0) mic.read([&](Sound s)
            {
                if (settings.ear > 0 && micEar.feed(*s.pcm)) strong = true;
                if (!settings.mic) return;
                const std::lock_guard<std::mutex> l(lock);
                buffer.mic.push_back(std::move(s));
            });
        }
        if (timer != nullptr) CloseHandle(timer);
    }
};

Recorder::Recorder() : impl(std::make_unique<Impl>()) {}
Recorder::~Recorder()
{
    stop();
    while (impl->saving[0] || impl->saving[1]) Sleep(20);  // a clip being written ends first
}

void Recorder::start(const juce::String& device, const ClipSettings& s)
{
    stop();
    impl->quit = impl->paused = impl->strong = false;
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
bool Recorder::heard() { return impl->strong.exchange(false); }
int Recorder::froze() { return impl->frozen.exchange(0); }
juce::String Recorder::device() const { return impl->device; }
juce::String Recorder::encoder() const { const std::lock_guard<std::mutex> l(impl->lock); return impl->encoder; }
juce::String Recorder::error() const { const std::lock_guard<std::mutex> l(impl->lock); return impl->error; }

void Recorder::save(const juce::File& mp4, std::function<void(bool)> done, int last)
{
    const int kind = last > 0;  // the replay does not stop a clip from being kept, nor the other way round
    if (impl->saving[kind].exchange(true)) return;  // the previous one is still being written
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
    if (last > 0 && !b.video.empty()) b.drop(b.video.back().t - last * kSecond);
    std::thread([i = impl.get(), kind, b = std::move(b), w, h, s, mp4, done]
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
        i->saving[kind] = false;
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

// What becomes of a clip. change: does its work on each decoded picture (its rows are `pitch` apart); none: only resized
struct Remake
{
    int width, height, fps, bitrate, soundBytes;
    std::function<bool(ComPtr<IMFSample>& picture, int pitch, int64_t t)> change;
    const Cut* cut = nullptr;  // only this part, on this time; `change` is needed, and its t is the made video's
};

ComPtr<IMFMediaType> nv12Type(int w = 0, int h = 0)  // no frame rate: the reader keeps the file's
{
    ComPtr<IMFMediaType> t;
    MFCreateMediaType(&t);
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    if (w > 0) MFSetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, (UINT32) w, (UINT32) h);
    return t;
}

// Bytes from one row to the next in the reader's pictures, 0 when unknown
int pitchOf(IMFSourceReader* r)
{
    ComPtr<IMFMediaType> m;
    UINT32 stride = 0, across = 0, down = 0;
    if (FAILED(r->GetCurrentMediaType((DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, &m)) || FAILED(MFGetAttributeSize(m.Get(), MF_MT_FRAME_SIZE, &across, &down))) return 0;
    return SUCCEEDED(m->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride)) && (int) stride > 0 ? (int) stride : (int) across;
}

bool goTo(IMFSourceReader* r, double seconds)
{
    PROPVARIANT at;
    PropVariantInit(&at);
    at.vt = VT_I8;
    at.hVal.QuadPart = (LONGLONG) (seconds * (double) kSecond);
    return SUCCEEDED(r->SetCurrentPosition(GUID_NULL, at));
}

// The whole sound of a clip, 48 kHz stereo; empty when it has none
std::vector<int16_t> readSound(const juce::File& f)
{
    std::vector<int16_t> out;
    ComPtr<IMFSourceReader> r;
    const auto sound = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    if (FAILED(MFCreateSourceReaderFromURL(f.getFullPathName().toWideCharPointer(), nullptr, &r))) return out;
    r->SetStreamSelection((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE);
    if (FAILED(r->SetStreamSelection(sound, TRUE)) || FAILED(r->SetCurrentMediaType(sound, nullptr, audioType(MFAudioFormat_PCM, kRate * 4).Get()))) return out;
    for (DWORD flags = 0; (flags & MF_SOURCE_READERF_ENDOFSTREAM) == 0;)
    {
        ComPtr<IMFSample> x;
        ComPtr<IMFMediaBuffer> b;
        BYTE* p = nullptr;
        DWORD size = 0;
        if (FAILED(r->ReadSample(sound, 0, nullptr, &flags, nullptr, &x))) break;
        if (x == nullptr || FAILED(x->ConvertToContiguousBuffer(&b)) || FAILED(b->Lock(&p, nullptr, &size))) continue;
        out.insert(out.end(), (int16_t*) p, (int16_t*) p + size / 2);
        b->Unlock();
    }
    return out;
}

// A video being made picture by picture, its sound ready beforehand
struct Film
{
    ComPtr<IMFSinkWriter> writer;
    DWORD v = 0, s = 0;
    int fps = 30;
    int64_t tick = 0;            // pictures written
    std::vector<int16_t> sound;  // of the whole video
    size_t heard = 0;            // how far it is written

    juce::String open(const juce::File& to, int w, int h, int rate, int bitrate, int soundBytes)
    {
        fps = rate;
        to.deleteFile();
        if (FAILED(MFCreateSinkWriterFromURL(to.getFullPathName().toWideCharPointer(), nullptr, nullptr, &writer))
            || FAILED(writer->AddStream(videoType(MFVideoFormat_H264, w, h, fps, bitrate).Get(), &v))
            || FAILED(writer->SetInputMediaType(v, videoType(MFVideoFormat_NV12, w, h, fps, 0).Get(), nullptr))) return "encoder";
        if (soundBytes > 0 && (FAILED(writer->AddStream(audioType(MFAudioFormat_AAC, (UINT32) soundBytes).Get(), &s)) || FAILED(writer->SetInputMediaType(s, audioType(MFAudioFormat_PCM, kRate * 4).Get(), nullptr)))) return "sound";
        return FAILED(writer->BeginWriting()) ? "begin" : juce::String();
    }

    // This picture until that tick, with the sound that goes with it
    bool show(IMFMediaBuffer* picture, int64_t last)
    {
        for (; tick < last; ++tick)
        {
            const auto t = tick * kSecond / fps;
            for (const size_t piece = kRate / 10; heard < sound.size() / 2 && (int64_t) heard * kSecond / kRate <= t;)
            {
                const auto n = std::min(piece, sound.size() / 2 - heard);
                ComPtr<IMFSample> x;
                ComPtr<IMFMediaBuffer> b;
                BYTE* p = nullptr;
                if (FAILED(MFCreateSample(&x)) || FAILED(MFCreateMemoryBuffer((DWORD) n * 4, &b)) || FAILED(b->Lock(&p, nullptr, nullptr))) return false;
                std::memcpy(p, sound.data() + heard * 2, n * 4);
                b->Unlock();
                b->SetCurrentLength((DWORD) n * 4);
                x->AddBuffer(b.Get());
                x->SetSampleTime((int64_t) heard * kSecond / kRate);
                x->SetSampleDuration((int64_t) n * kSecond / kRate);
                if (FAILED(writer->WriteSample(s, x.Get()))) return false;
                heard += n;
            }
            ComPtr<IMFSample> x;
            if (FAILED(MFCreateSample(&x)) || FAILED(x->AddBuffer(picture))) return false;
            x->SetSampleTime(t);
            x->SetSampleDuration(kSecond / fps);
            if (FAILED(writer->WriteSample(v, x.Get()))) return false;
        }
        return true;
    }

    // The kept part of a clip, until that tick of the video: on each tick the clip's newest picture at that moment, so a slowed part shows each of its
    // pictures longer. change paints it, t being the made video's; moves: again on each tick, not only on a new picture. "" when all went well
    juce::String add(IMFSourceReader* r, const Cut& c, int64_t total, const std::function<bool(ComPtr<IMFSample>& picture, int pitch, int64_t t)>& change, bool moves)
    {
        const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM;
        const auto begun = tick;
        ComPtr<IMFSample> held;
        int pitch = 0;
        if (c.start > 0 && !goTo(r, c.start)) return "seek";
        auto until = [&](int64_t last)
        {
            while (held != nullptr && tick < last)
            {
                ComPtr<IMFMediaBuffer> picture;
                auto made = held;
                if (!change(made, pitch, tick * kSecond / fps) || FAILED(made->GetBufferByIndex(0, &picture)) || !show(picture.Get(), moves ? tick + 1 : last)) return false;
            }
            return true;
        };
        for (DWORD flags = 0; (flags & MF_SOURCE_READERF_ENDOFSTREAM) == 0;)
        {
            LONGLONG t = 0;
            ComPtr<IMFSample> x;
            if (FAILED(r->ReadSample(video, 0, nullptr, &flags, &t, &x))) return "read";
            if (x == nullptr) continue;
            const double at = (double) t / (double) kSecond;
            if (at > c.start && !until(std::min(total, begun + (int64_t) std::ceil(c.made(at) * fps - 1e-3)))) return "picture";
            held = x;
            if ((pitch = pitchOf(r)) == 0) return "layout";
            if (at >= c.end) break;
        }
        return !until(total) || tick == begun ? "picture" : juce::String();
    }
};

// One pass over a clip: decoded, changed, compressed again; the sound follows. "" when all went well
static juce::String recode(const juce::File& from, const juce::File& to, const std::function<Remake(int w, int h, int fps, double seconds)>& plan)
{
    const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, sound = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    ComPtr<IMFAttributes> a;
    MFCreateAttributes(&a, 1);
    a->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);  // resizes
    ComPtr<IMFSourceReader> r;
    if (FAILED(MFCreateSourceReaderFromURL(from.getFullPathName().toWideCharPointer(), a.Get(), &r))) return "open";
    PROPVARIANT len;
    PropVariantInit(&len);
    if (FAILED(r->GetPresentationAttribute((DWORD) MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &len))) return "length";
    ComPtr<IMFMediaType> native;
    UINT32 w = 0, h = 0, rate = 0, per = 0;
    if (FAILED(r->GetNativeMediaType(video, 0, &native)) || FAILED(MFGetAttributeSize(native.Get(), MF_MT_FRAME_SIZE, &w, &h)) || h == 0) return "size";
    if (FAILED(MFGetAttributeRatio(native.Get(), MF_MT_FRAME_RATE, &rate, &per)) || per == 0) { rate = 30; per = 1; }
    const auto job = plan((int) w, (int) h, juce::jlimit(24, 60, juce::roundToInt((double) rate / per)), (double) len.uhVal.QuadPart / (double) kSecond);
    const auto nv12 = videoType(MFVideoFormat_NV12, job.width, job.height, job.fps, 0);
    if (FAILED(r->SetCurrentMediaType(video, nullptr, (job.change ? nv12Type() : nv12Type(job.width, job.height)).Get()))) return "resize";
    const auto pcm = audioType(MFAudioFormat_PCM, kRate * 4);
    const bool hasSound = SUCCEEDED(r->SetCurrentMediaType(sound, nullptr, pcm.Get())) || job.cut != nullptr;

    Film film;
    if (const auto e = film.open(to, job.width, job.height, job.fps, job.bitrate, hasSound ? job.soundBytes : 0); e.isNotEmpty()) return e;
    const auto& writer = film.writer;
    const auto v = film.v, s = film.s;

    if (job.cut != nullptr)
    {
        film.sound = cutSound(readSound(from), *job.cut);
        r->SetStreamSelection(sound, FALSE);
        if (const auto e = film.add(r.Get(), *job.cut, (int64_t) std::floor(job.cut->length() * job.fps + 1e-6), job.change, false); e.isNotEmpty()) return e;
        return SUCCEEDED(writer->Finalize()) ? juce::String() : juce::String("finish");
    }

    DWORD soundIndex = MAXDWORD;
    int64_t next = 0;
    int pitch = 0;
    for (int open = hasSound ? 2 : 1; open > 0;)
    {
        DWORD flags = 0, stream = 0;
        LONGLONG t = 0;
        ComPtr<IMFSample> x;
        if (FAILED(r->ReadSample((DWORD) MF_SOURCE_READER_ANY_STREAM, 0, &stream, &flags, &t, &x))) return "read";
        if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) --open;
        if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0) pitch = 0;  // the decoder found out the real layout of its pictures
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
        const auto frame = kSecond / job.fps;
        next = std::max<int64_t>(next + frame, t - frame) - (next == 0 ? frame / 4 : 0);  // a quarter of a frame early: times are rounded
        if (job.change)
        {
            if (pitch == 0 && (pitch = pitchOf(r.Get())) == 0) return "layout";
            if (!job.change(x, pitch, t)) return "picture";
            x->SetSampleTime(t);
        }
        x->SetSampleDuration(frame);
        if (FAILED(writer->WriteSample(v, x.Get()))) return "write picture";
    }
    return SUCCEEDED(writer->Finalize()) ? juce::String() : juce::String("finish");
}

// Resized, one picture out of two at 60 FPS
static juce::String shrinkOnce(const juce::File& from, const juce::File& to, juce::int64 maxBytes, double& seconds, int maxHeight)
{
    return recode(from, to, [&](int w, int h, int, double length)
    {
        seconds = length;
        const int most = maxHeight > 0 ? maxHeight : h > w ? shareHeight(length) * 16 / 9 : shareHeight(length);
        const int height = std::min(h, most) & ~1, width = (int) std::lround((double) w * height / h / 2) * 2;
        return Remake { width, height, 30, shareBitrate(length, maxBytes), 12000, {} };
    });
}

// A decoded picture (w x h) made into another one (W x H) by paint
static bool repaint(ComPtr<IMFSample>& picture, int pitch, int w, int h, int W, int H, const std::function<void(const Nv12&, uint8_t* out)>& paint)
{
    ComPtr<IMFMediaBuffer> in, out;
    BYTE *p = nullptr, *q = nullptr;
    DWORD size = 0;
    const auto bytes = (DWORD) (W * H * 3 / 2);
    if (FAILED(picture->ConvertToContiguousBuffer(&in)) || FAILED(in->Lock(&p, nullptr, &size))) return false;
    const int rows = (int) size / 3 * 2 / pitch;  // of lightness: more than the picture's own, decoders work by blocks of 16
    ComPtr<IMFSample> made;
    const bool good = rows >= h && pitch >= w && SUCCEEDED(MFCreateSample(&made)) && SUCCEEDED(MFCreateMemoryBuffer(bytes, &out)) && SUCCEEDED(out->Lock(&q, nullptr, nullptr));
    if (good)
    {
        paint({ p, p + (size_t) pitch * (size_t) rows, pitch, w, h }, q);
        out->Unlock();
        out->SetCurrentLength(bytes);
        made->AddBuffer(out.Get());
    }
    in->Unlock();
    picture = made;
    return good;
}

// Shared between a few threads of low priority
static void drawAll(const std::vector<std::pair<Nv12, Pane>>& panes, uint8_t* out, int W, int H)
{
    const int parts = juce::jlimit(1, 6, (int) std::thread::hardware_concurrency() / 2);
    auto part = [&](int i) { for (auto& [source, pane] : panes) draw(source, pane, out, W, H, H * i / parts & ~1, H * (i + 1) / parts & ~1); };
    std::vector<std::thread> others;
    for (int i = 1; i < parts; ++i) others.emplace_back([&, i] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); part(i); });
    part(0);
    for (auto& o : others) o.join();
}

static void stampImage(const juce::Image& img, uint8_t* out, int W, int H, int y)
{
    const juce::Image::BitmapData d(img, juce::Image::BitmapData::readOnly);
    stamp(d.data, d.lineStride, d.width & ~1, d.height & ~1, out, W, H, (W - d.width) / 2 & ~1, juce::jlimit(0, H - d.height, y - d.height / 2) & ~1);
}

bool filterClip(const juce::File& from, const juce::File& to, const Reel& how)
{
    const Session session;
    if (!session.ok) return false;
    const auto priority = GetThreadPriority(GetCurrentThread());
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);  // a game may be running meanwhile
    Adapt eye;
    int64_t before = -1;
    const auto error = recode(from, to, [&](int w, int h, int fps, double seconds)
    {
        const int W = how.vertical ? 1080 : w & ~1, H = how.vertical ? 1920 : h & ~1;
        return Remake { W, H, how.vertical ? 30 : fps, clipBitrate(how.vertical ? 1080 : h, how.vertical ? 60 : fps), 20000,
                        [&, w, h, W, H, seconds](ComPtr<IMFSample>& picture, int pitch, int64_t t)
        {
            const float at = (float) t / (float) kSecond;
            if (how.progress && !how.progress(juce::jlimit(0.0f, 1.0f, at / (float) juce::jmax(0.1, seconds)))) return false;
            return repaint(picture, pitch, w, h, W, H, [&](const Nv12& source, uint8_t* q)
            {
                auto look = how.look;
                if (how.automatic)
                {
                    eye.look(need(lightOf(source)));
                    if (before < 0) eye.level = eye.target;
                    else eye.step((float) (t - before) / (float) kSecond);
                    look = seen(look, eye.level, how.force);
                }
                before = t;
                if (how.vertical)
                    for (int i = 0; i < count; ++i) look[(size_t) i] = params[(size_t) i].def + (look[(size_t) i] - params[(size_t) i].def) * reveal(at);
                const Table table(matrix(look), ramp(look));
                if (how.vertical) drawAll({ { source, fill(0, 0, W, H / 2, w, h, nullptr) }, { source, fill(0, H / 2, W, H / 2, w, h, &table) } }, q, W, H);
                else drawAll({ { source, fill(0, 0, W, H, w, h, &table) } }, q, W, H);
                if (how.vertical && !how.marks.empty()) stampImage(how.marks[(size_t) juce::roundToInt(clamp01((at - 0.9f) / 0.4f) * (float) (how.marks.size() - 1))], q, W, H, H / 2);
            });
        } };
    });
    SetThreadPriority(GetCurrentThread(), priority);
    if (error.isEmpty()) return true;
    juce::Logger::writeToLog("filter clip: " + error);
    to.deleteFile();
    return false;
}

bool editClip(const juce::File& from, const juce::File& to, const Edit& how)
{
    const Session session;
    if (!session.ok) return false;
    const auto priority = GetThreadPriority(GetCurrentThread());
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const auto error = recode(from, to, [&](int w, int h, int fps, double)
    {
        const auto [W, H] = [&] { const auto s = editSize(how.shape, w, h); return std::pair(s.x, s.y); }();
        const bool upright = how.shape != Edit::same;
        return Remake { W, H, upright ? 30 : fps, clipBitrate(upright ? 1080 : h, upright ? 60 : fps), 20000,
                        [&how, w, h, W = W, H = H](ComPtr<IMFSample>& picture, int pitch, int64_t t)
        {
            if (how.progress && !how.progress(juce::jlimit(0.0f, 1.0f, (float) ((double) t / (double) kSecond / juce::jmax(0.1, how.cut.length()))))) return false;
            return repaint(picture, pitch, w, h, W, H, [&](const Nv12& source, uint8_t* q)
            {
                const auto* f = how.filter.get();
                if (how.shape == Edit::bands)
                {
                    constexpr int sw = 54, sh = 96;
                    const auto soft = haze(source, sw, sh, f);
                    const int tall = juce::jmin(H, juce::roundToInt((double) W * h / w)) & ~1, top = (H - tall) / 2 & ~1;
                    drawAll({ { Nv12 { soft.data(), soft.data() + sw * sh, sw, sw, sh }, Pane { 0, 0, W, H, 0, 0, (float) sw, (float) sh } }, { source, fill(0, top, W, tall, w, h, f) } }, q, W, H);
                }
                else drawAll({ { source, fill(0, 0, W, H, w, h, f) } }, q, W, H);
                if (how.caption.isValid()) stampImage(how.caption, q, W, H, juce::roundToInt(how.captionAt * (float) H));
            });
        }, &how.cut };
    });
    SetThreadPriority(GetCurrentThread(), priority);
    if (error.isEmpty()) return true;
    juce::Logger::writeToLog("edit clip: " + error);
    to.deleteFile();
    return false;
}

// Opened to be read picture by picture: its size
static ComPtr<IMFSourceReader> picturesOf(const juce::File& f, UINT32& w, UINT32& h)
{
    const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    ComPtr<IMFAttributes> a;
    ComPtr<IMFSourceReader> r;
    ComPtr<IMFMediaType> native;
    MFCreateAttributes(&a, 1);
    a->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
    if (FAILED(MFCreateSourceReaderFromURL(f.getFullPathName().toWideCharPointer(), a.Get(), &r)) || FAILED(r->GetNativeMediaType(video, 0, &native)) || FAILED(MFGetAttributeSize(native.Get(), MF_MT_FRAME_SIZE, &w, &h))
        || h == 0 || FAILED(r->SetCurrentMediaType(video, nullptr, nv12Type().Get()))) return {};
    r->SetStreamSelection((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE);
    r->SetStreamSelection(video, TRUE);
    return r;
}

static juce::String bestOf(const juce::File& to, const BestOf& how)
{
    auto step = [&](double at) { return !how.progress || how.progress((float) at); };
    std::vector<std::vector<Moment>> found;
    std::vector<double> lengths;
    for (size_t i = 0; i < how.clips.size(); ++i)
    {
        if (!step(0.2 * (double) i / (double) how.clips.size())) return "stopped";
        const auto pcm = readSound(how.clips[i]);
        const double seconds = (double) pcm.size() / 2 / kRate;
        found.push_back(seconds > 1 ? moments(pcm, seconds) : std::vector<Moment>());  // the app's clips always have a sound, be it silent
        lengths.push_back(seconds);
    }
    dropTwins(found);
    auto music = how.music != juce::File() ? readSound(how.music) : how.own ? ownMusic(how.seconds + 8) : std::vector<int16_t>();
    if (how.music != juce::File() && music.size() < kRate * 10) return "music";
    const auto beat = how.music != juce::File() ? beatOf(music) : Beat { how.own ? kOwnBeat : 0.5, 0 };
    const auto shots = planBestOf(found, lengths, beat.length, how.seconds);
    if (shots.empty()) return "no moment";
    const double seconds = lengthOf(shots);
    if (how.music != juce::File()) music.erase(music.begin(), music.begin() + std::min((int64_t) music.size(), (int64_t) (dropOf(music, beat, seconds) * kRate) * 2));
    std::vector<std::vector<int16_t>> parts(shots.size());
    for (size_t c = 0; c < how.clips.size(); ++c)
    {
        std::vector<int16_t> pcm;
        for (size_t i = 0; i < shots.size(); ++i)
            if (shots[i].clip == (int) c) { if (pcm.empty()) pcm = readSound(how.clips[c]); parts[i] = cutSound(pcm, shots[i].cut); }
        if (!step(0.2 + 0.1 * (double) c / (double) how.clips.size())) return "stopped";
    }

    const bool upright = how.shape != Edit::same;
    const int W = upright ? 1080 : 1920, H = upright ? 1920 : 1080, fps = upright ? 30 : 60;
    Film film;
    film.sound = mixBestOf(parts, music);
    if (const auto e = film.open(to, W, H, fps, clipBitrate(1080, 60), 20000); e.isNotEmpty()) return e;
    double from = 0;  // of this shot, in the video
    for (auto& shot : shots)
    {
        UINT32 w = 0, h = 0;
        const auto r = picturesOf(how.clips[(size_t) shot.clip], w, h);
        if (r == nullptr) return "open";
        const auto e = film.add(r.Get(), shot.cut, (int64_t) std::llround((from + shot.cut.length()) * fps), [&](ComPtr<IMFSample>& picture, int pitch, int64_t at)
        {
            const double t = (double) at / (double) kSecond;
            if (!step(0.3 + 0.7 * t / seconds)) return false;
            return repaint(picture, pitch, (int) w, (int) h, W, H, [&](const Nv12& source, uint8_t* q)
            {
                Scene s;
                s.bands = how.shape == Edit::bands;
                s.filter = how.filters.empty() ? nullptr : how.filters[(size_t) shot.clip].get();
                s.sinceBeat = std::fmod(t, beat.length);
                if (from > 0) s.sinceCut = std::max(0.0, t - from);
                paintBestOf(source, s, q, W, H, [&](auto& panes) { drawAll(panes, q, W, H); });
                if (how.title.isValid() && t < beat.length * 4) stampImage(how.title, q, W, H, H * 15 / 100);
                if (how.mark.isValid() && t > seconds - beat.length * 4) stampImage(how.mark, q, W, H, H * 82 / 100);
            });
        }, true);
        if (e.isNotEmpty()) return e;
        from += shot.cut.length();
    }
    return SUCCEEDED(film.writer->Finalize()) ? juce::String() : juce::String("finish");
}

bool makeBestOf(const juce::File&, const juce::File& to, const BestOf& how)
{
    const Session session;
    if (!session.ok) return false;
    const auto priority = GetThreadPriority(GetCurrentThread());
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const auto error = bestOf(to, how);
    SetThreadPriority(GetCurrentThread(), priority);
    if (error.isEmpty()) return true;
    juce::Logger::writeToLog("best-of: " + error);
    to.deleteFile();
    return false;
}

// ---------------------------------------------------------------- ClipPlayer

struct ClipPlayer::Impl
{
    Impl(const juce::File& f, int w) : file(f), wide(w) {}
    const juce::File file;
    const int wide;
    ClipPlayer* owner = nullptr;  // message thread only
    std::thread worker;
    std::mutex lock;
    std::condition_variable wake;
    bool quit = false, asked = false, playing = false;
    double wanted = 0, startedAt = 0;  // seconds of the clip; of the cut video
    Cut cut;
    std::shared_ptr<const Table> filter;
    int64_t started = 0;
    double seconds = 0;
    juce::Point<int> size;
    std::vector<int16_t> sound, playingSound;
    HWAVEOUT out = nullptr;
    WAVEHDR header {};

    // The sound card's own clock when there is one, so that picture and sound stay together
    double position()
    {
        MMTIME t {};
        t.wType = TIME_SAMPLES;
        if (out != nullptr && waveOutGetPosition(out, &t, sizeof(t)) == MMSYSERR_NOERROR && t.wType == TIME_SAMPLES) return startedAt + (double) t.u.sample / kRate;
        return startedAt + (double) (now() - started) / (double) kSecond;
    }
    void silence()
    {
        if (out == nullptr) return;
        waveOutReset(out);
        waveOutUnprepareHeader(out, &header, sizeof(header));
        waveOutClose(out);
        out = nullptr;
    }
    void speak()
    {
        const WAVEFORMATEX f { WAVE_FORMAT_PCM, 2, kRate, kRate * 4, 4, 16, 0 };
        const auto skip = std::min(playingSound.size(), (size_t) (startedAt * kRate) * 2);
        header = {};
        header.lpData = (LPSTR) (playingSound.data() + skip);
        header.dwBufferLength = (DWORD) ((playingSound.size() - skip) * 2);
        started = now();
        if (header.dwBufferLength == 0 || waveOutOpen(&out, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { out = nullptr; return; }
        waveOutPrepareHeader(out, &header, sizeof(header));
        waveOutWrite(out, &header, sizeof(header));
    }

    void run(std::shared_ptr<Impl> self)
    {
        const Session session;
        ComPtr<IMFSourceReader> r;
        const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM;
        const bool ok = session.ok && open(r);
        if (ok) sound = readSound(file);
        post(self, [ok](ClipPlayer& p) { if (p.onReady) p.onReady(ok); });
        if (!ok) return;
        double at = 1e9;  // of the last picture read; far away: seek first
        std::unique_lock<std::mutex> l(lock);
        while (!quit)
        {
            if (!asked && !playing) { wake.wait(l); continue; }
            asked = false;
            const bool moving = playing;
            const double made = moving ? position() : 0, t = moving ? cut.source(std::min(made, cut.length())) : wanted;
            if (moving && made >= cut.length()) { playing = false; silence(); post(self, [](ClipPlayer& p) { if (p.onEnd) p.onEnd(); }); continue; }
            const auto table = filter;
            l.unlock();
            juce::Image img;
            bool fresh = !moving || table != shownThrough;
            shownThrough = table;
            if (t < at - (moving ? 0.05 : 0.001) || t > at + 3) { goTo(r.Get(), std::max(0.0, t)); at = -1; }  // playing, the picture may be a little ahead
            for (DWORD flags = 0; at + 0.012 < t && (flags & MF_SOURCE_READERF_ENDOFSTREAM) == 0;)
            {
                LONGLONG when = 0;
                ComPtr<IMFSample> x;
                if (FAILED(r->ReadSample(video, 0, nullptr, &flags, &when, &x))) break;
                if (x == nullptr) continue;
                at = (double) when / (double) kSecond;
                last = x;
                fresh = true;
            }
            if (fresh && last != nullptr) img = picture(pitchOf(r.Get()), table.get());
            if (img.isValid()) post(self, [img](ClipPlayer& p) { if (p.onPicture) p.onPicture(img); });
            l.lock();
            if (playing && !asked) wake.wait_for(l, std::chrono::milliseconds(cut.speed < 1 ? 12 : 6));
        }
        silence();
    }
    ComPtr<IMFSample> last;
    std::shared_ptr<const Table> shownThrough;

    bool open(ComPtr<IMFSourceReader>& r)
    {
        ComPtr<IMFAttributes> a;
        MFCreateAttributes(&a, 1);
        a->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
        const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM;
        ComPtr<IMFMediaType> native;
        UINT32 w = 0, h = 0;
        PROPVARIANT len;
        PropVariantInit(&len);
        if (FAILED(MFCreateSourceReaderFromURL(file.getFullPathName().toWideCharPointer(), a.Get(), &r)) || FAILED(r->GetNativeMediaType(video, 0, &native))
            || FAILED(MFGetAttributeSize(native.Get(), MF_MT_FRAME_SIZE, &w, &h)) || w == 0 || h == 0
            || FAILED(r->GetPresentationAttribute((DWORD) MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &len))) return false;
        size = { (int) w, (int) h };
        seconds = (double) len.uhVal.QuadPart / (double) kSecond;
        const double k = std::min(1.0, (double) wide / std::max(w, h));
        shown = { juce::roundToInt(w * k / 2) * 2, juce::roundToInt(h * k / 2) * 2 };
        r->SetStreamSelection((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE);
        return SUCCEEDED(r->SetStreamSelection(video, TRUE)) && SUCCEEDED(r->SetCurrentMediaType(video, nullptr, nv12Type(shown.x, shown.y).Get()));
    }
    juce::Point<int> shown;

    juce::Image picture(int pitch, const Table* table)
    {
        ComPtr<IMFMediaBuffer> b;
        BYTE* p = nullptr;
        DWORD size_ = 0;
        if (pitch < shown.x || FAILED(last->ConvertToContiguousBuffer(&b)) || FAILED(b->Lock(&p, nullptr, &size_))) return {};
        juce::Image img;
        if (const int rows = (int) size_ / 3 * 2 / pitch; rows >= shown.y)
        {
            img = juce::Image(juce::Image::RGB, shown.x, shown.y, false, juce::SoftwareImageType());
            juce::Image::BitmapData d(img, juce::Image::BitmapData::writeOnly);
            toBgr({ p, p + (size_t) pitch * (size_t) rows, pitch, shown.x, shown.y }, table, d.data, d.lineStride, d.pixelStride);
        }
        b->Unlock();
        return img;
    }

    static void post(const std::shared_ptr<Impl>& self, std::function<void(ClipPlayer&)> fn)
    {
        juce::MessageManager::callAsync([w = std::weak_ptr<Impl>(self), fn] { if (auto i = w.lock(); i != nullptr && i->owner != nullptr) fn(*i->owner); });
    }
};

ClipPlayer::ClipPlayer(const juce::File& f, int wide) : impl(std::make_shared<Impl>(f, wide))
{
    impl->owner = this;
    impl->worker = std::thread([i = impl.get(), w = std::weak_ptr<Impl>(impl)] { if (auto self = w.lock()) i->run(std::move(self)); });
}
ClipPlayer::~ClipPlayer()
{
    impl->owner = nullptr;
    { const std::lock_guard<std::mutex> l(impl->lock); impl->quit = true; }
    impl->wake.notify_all();
    impl->worker.join();
}
double ClipPlayer::length() const { return impl->seconds; }
juce::Point<int> ClipPlayer::size() const { return impl->size; }
const std::vector<int16_t>& ClipPlayer::sound() const { return impl->sound; }
void ClipPlayer::setFilter(std::shared_ptr<const Table> t)
{
    { const std::lock_guard<std::mutex> l(impl->lock); impl->filter = std::move(t); }
}
void ClipPlayer::show(double t)
{
    {
        const std::lock_guard<std::mutex> l(impl->lock);
        impl->playing = false;
        impl->silence();
        impl->wanted = t;
        impl->asked = true;
    }
    impl->wake.notify_all();
}
void ClipPlayer::play(double made, const Cut& c)
{
    auto pcm = cutSound(impl->sound, c);
    {
        const std::lock_guard<std::mutex> l(impl->lock);
        impl->silence();
        impl->playingSound = std::move(pcm);
        impl->cut = c;
        impl->startedAt = made;
        impl->playing = true;
        impl->speak();
    }
    impl->wake.notify_all();
}
void ClipPlayer::stop() { const std::lock_guard<std::mutex> l(impl->lock); impl->playing = false; impl->silence(); }
bool ClipPlayer::isPlaying() const { const std::lock_guard<std::mutex> l(impl->lock); return impl->playing; }
double ClipPlayer::position() const { const std::lock_guard<std::mutex> l(impl->lock); return impl->position(); }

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
void playWav(const std::vector<char>* wav) { PlaySoundW(wav != nullptr ? (LPCWSTR) (const void*) wav->data() : nullptr, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
bool animationsOff()
{
    BOOL moves = TRUE;
    return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &moves, 0) && !moves;
}

static bool hasTrack(IMFSourceReader* r, const GUID& kind)
{
    ComPtr<IMFMediaType> t;
    GUID major {};
    for (DWORD i = 0; SUCCEEDED(r->GetNativeMediaType(i, 0, &t)); ++i, t.Reset())
        if (SUCCEEDED(t->GetMajorType(&major)) && major == kind) return true;
    return false;
}

// A made-up clip through the encoder, the buffer and the file; paint fills picture number i (NV12). loudAt: quiet but for one second there, with a note of its own
static juce::String makeClip(const juce::File& mp4, int w, int h, int seconds, int keep, bool tone, const std::function<void(BYTE*, int i)>& paint, size_t& pictures, int64_t& length, double loudAt = -1)
{
    constexpr int fps = 30;
    ClipBuffer b;
    b.keep = keep * kSecond;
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
        paint(p, i);
        m->Unlock();
        m->SetCurrentLength(w * h * 3 / 2);
        s->AddBuffer(m.Get());
        s->SetSampleTime(i * kSecond / fps);
        s->SetSampleDuration(kSecond / fps);
        if (FAILED(enc.feed(s.Get()))) return "encode " + juce::String(i);
        auto pcm = std::make_shared<std::vector<int16_t>>();
        for (int k = 0; k < kRate / fps; ++k) { const double now = (double) (i * kRate / fps + k) / kRate, loud = loudAt < 0 ? (tone ? 8000 : 0) : now >= loudAt && now < loudAt + 1 ? 16000 : 500; const auto x = (int16_t) (loud * std::sin((i * kRate / fps + k) * (0.0576 + 0.004 * std::max(0.0, loudAt)))); pcm->push_back(x); pcm->push_back(x); }
        b.game.push_back({ i * kSecond / fps, pcm });
    }
    enc.mft->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0);
    enc.pump();
    if (b.video.empty() || !b.video.front().key) return "buffer";
    const auto t0 = b.video.front().t, t1 = b.video.back().t + kSecond / fps;
    pictures = b.video.size();
    length = t1 - t0;
    return writeClip(mp4, { b.video.begin(), b.video.end() }, mixdown({ &b.game, &b.mic }, t0, t1), w, h, fps, 2000000) ? juce::String() : juce::String("write");
}

// How light the top and the bottom half of a video are, picture by picture
static juce::String halves(const juce::File& mp4, int w, int h, std::vector<std::pair<double, double>>& out)
{
    ComPtr<IMFSourceReader> r;
    ComPtr<IMFMediaType> native, nv12;
    UINT32 gotW = 0, gotH = 0;
    const auto video = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    if (FAILED(MFCreateSourceReaderFromURL(mp4.getFullPathName().toWideCharPointer(), nullptr, &r)) || FAILED(r->GetNativeMediaType(video, 0, &native))
        || FAILED(MFGetAttributeSize(native.Get(), MF_MT_FRAME_SIZE, &gotW, &gotH)) || (int) gotW != w || (int) gotH != h) return juce::String((int) gotW) + "x" + juce::String((int) gotH);
    if (!hasTrack(r.Get(), MFMediaType_Audio)) return "no sound";
    MFCreateMediaType(&nv12);
    nv12->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    nv12->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    if (FAILED(r->SetCurrentMediaType(video, nullptr, nv12.Get()))) return "decoder";
    for (DWORD flags = 0; (flags & MF_SOURCE_READERF_ENDOFSTREAM) == 0;)
    {
        ComPtr<IMFSample> x;
        ComPtr<IMFMediaBuffer> m;
        BYTE* p = nullptr;
        if (FAILED(r->ReadSample(video, 0, nullptr, &flags, nullptr, &x))) return "sample";
        if (x == nullptr) continue;
        if (FAILED(x->ConvertToContiguousBuffer(&m)) || FAILED(m->Lock(&p, nullptr, nullptr))) return "lock";
        double sum[2] {};
        for (int y = 0; y < h; y += 8)
            for (int k = 0; k < w; k += 8) sum[y >= h / 2] += p[y * w + k];
        m->Unlock();
        const double n = (double) (w / 8) * (double) (h / 16);
        out.push_back({ sum[0] / n, sum[1] / n });
    }
    return {};
}

// The editor: a clip whose light says the time, cut, slowed, and read back. Below, big steps that start again every 16 pictures: the encoder drops steps of one
static juce::String editTest(const juce::File& dir, const juce::File& night)
{
    const auto clip = dir.getChildFile("clip-time.mp4"), made = dir.getChildFile("clip-cut.mp4"), upright = dir.getChildFile("clip-upright.mp4");
    size_t n = 0;
    int64_t length = 0;
    if (const auto e = makeClip(clip, 640, 360, 6, 6, true, [](BYTE* p, int i) { std::memset(p, 30 + i, 640 * 180); std::memset(p + 640 * 180, 30 + i % 16 * 12, 640 * 180); std::memset(p + 640 * 360, 128, 640 * 180); }, n, length); e.isNotEmpty()) return "time: " + e;
    Edit how;
    how.cut = { 1, 5, 2, 3, 0.5 };
    if (!editClip(clip, made, how)) return "cut";
    std::vector<std::pair<double, double>> seen;
    if (const auto e = halves(made, 640, 360, seen); e.isNotEmpty()) return "cut: " + e;
    if (std::abs((int) seen.size() - 150) > 1) return "cut: " + juce::String(seen.size()) + " pictures";
    // How many pictures away from this second of the clip: told by the lower half, the upper one only says which sixteen
    auto away = [](double top, double bottom, double t)
    {
        const int wanted = (int) std::floor(t * 30 + 1e-6);
        return std::abs(top - 30 - wanted) > 14 ? 99 : (juce::roundToInt((bottom - 30) / 12) - wanted % 16 + 24) % 16 - 8;
    };
    int worst = 0;
    for (size_t i = 0; i < seen.size(); ++i)
    {
        const double t = how.cut.source((double) i / 30);
        const int k = std::abs(away(seen[i].first, seen[i].second, t));
        worst = std::max(worst, k);
        if (k > 1) return "cut: picture " + juce::String(i) + " should be " + juce::String(t * 30, 1) + ", light " + juce::String(seen[i].first, 1) + " and " + juce::String(seen[i].second, 1);
    }
    const auto sound = readSound(made);
    auto pitch = [&](double from) { int up = 0; for (auto i = (size_t) (from * kRate) * 2; i + 2 < (size_t) ((from + 0.5) * kRate) * 2 && i + 2 < sound.size(); i += 2) up += sound[i] < 0 && sound[i + 2] >= 0; return up * 2; };
    const auto notes = juce::String(pitch(0.3)) + " / " + juce::String(pitch(1.7)) + " / " + juce::String(pitch(3.8)) + " Hz";
    if (std::abs(pitch(0.3) - 440) > 12 || std::abs(pitch(1.7) - 220) > 12 || std::abs(pitch(3.8) - 440) > 12) return "cut sound: " + notes;

    // Upright, with words and a filter; then the player on it, and on the first clip
    how.cut = { 0.5, 2.5 };
    how.shape = Edit::bands;
    auto look = defaults();
    look[shadows] = 60; look[darks] = 85;
    how.filter = std::make_shared<const Table>(matrix(look), ramp(look));
    how.caption = ui::captionImage(vxlang::tx("Le raid qui part en vrille"), editSize(how.shape, 1280, 720));
    if (!editClip(night, upright, how)) return "upright";
    auto pump = [](int ms, const std::function<bool()>& until)
    {
        for (const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms; juce::Time::getMillisecondCounter() < end && !until();)
        {
            for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);) { TranslateMessage(&m); DispatchMessageW(&m); }
            juce::Thread::sleep(2);
        }
        return until();
    };
    juce::Image shown;
    int count = 0;
    auto watch = [&](ClipPlayer& p, bool& ready) { p.onReady = [&ready](bool ok) { ready = ok; }; p.onPicture = [&](const juce::Image& i) { shown = i; ++count; }; };
    {
        ClipPlayer p(upright);
        bool ready = false;
        watch(p, ready);
        if (!pump(10000, [&] { return ready; }) || p.size() != juce::Point<int>(1080, 1920) || std::abs(p.length() - 2) > 0.1) return "player, upright: " + p.size().toString() + ", " + juce::String(p.length());
        p.show(1);
        if (!pump(5000, [&] { return shown.isValid(); })) return "player, upright: no picture";
        const auto png = dir.getChildFile("edit.png");
        png.deleteFile();
        juce::FileOutputStream out(png);
        juce::PNGImageFormat().writeImageToStream(shown, out);
    }
    ClipPlayer p(clip);
    bool ready = false;
    watch(p, ready);
    if (!pump(10000, [&] { return ready; })) return "player";
    auto level = [&](int quarter) { return shown.getPixelAt(shown.getWidth() / 2, shown.getHeight() * quarter / 4).getGreen() * 219 / 255.0 + 16; };
    auto lateBy = [&](double t) { return std::abs(away(level(1), level(3), t)); };
    for (const double t : { 4.0, 1.5, 1.6, 0.2 })
    {
        count = 0;
        p.show(t);
        if (!pump(5000, [&] { return count > 0; }) || lateBy(t) > 1) return "player at " + juce::String(t) + ": " + juce::String(level(1), 1) + " and " + juce::String(level(3), 1) + ", " + juce::String(count) + " pictures";
    }
    const Cut cut { 1, 4, 1.5, 2, 0.5 };
    double at = 0, real = 0;
    int late = 0;
    for (int go = 0; go < 3; ++go)  // a build machine may freeze for seconds: this thread only waits, so 2 s that last longer say nothing of the player
    {
        count = 0;
        const double begun = juce::Time::getMillisecondCounterHiRes();
        p.play(0, cut);
        pump(2000, [] { return false; });
        at = p.position();
        real = (juce::Time::getMillisecondCounterHiRes() - begun) / 1000;
        late = lateBy(cut.source(at));
        p.stop();
        if (real < 2.5) break;
    }
    const auto report = "cut " + juce::String(worst) + " away, sound " + notes + ", played " + juce::String(count) + " pictures in " + juce::String(at, 2) + " s of " + juce::String(real, 2) + ", " + juce::String(late) + " pictures late";
    dir.getChildFile("edit-test.txt").replaceWithText(report);
    if (count < 25 || at < real - 0.8 || at > real + 0.1 || late > 8) return "player: " + report;
    return {};
}

// Three clips, each of its own grey, with one loud second each: the loudest one opens the video, the next one ends it, all of it on the beat
static juce::String bestTest(const juce::File& dir)
{
    BestOf how;
    size_t n = 0;
    int64_t length = 0;
    const int grey[] { 60, 180, 120 };
    for (int c = 0; c < 3; ++c)
    {
        const auto f = dir.getChildFile("best-" + juce::String(c) + ".mp4");
        if (const auto e = makeClip(f, 640, 360, 8, 8, true, [&](BYTE* p, int) { std::memset(p, grey[c], 640 * 360); std::memset(p + 640 * 360, 128, 640 * 180); }, n, length, 5.5 - 0.5 * c); e.isNotEmpty()) return "best-of clip: " + e;
        how.clips.push_back(f);
    }
    const auto song = dir.getChildFile("best.wav"), made = dir.getChildFile("best-of.mp4");
    const auto music = ownMusic(20);
    std::vector<float> one;
    for (size_t i = 0; i < 20 * 44100; ++i) one.push_back((float) music[(size_t) ((double) i * kRate / 44100) * 2] / 32768.0f);
    const auto wav = chimeWav(one);
    song.replaceWithData(wav.data(), wav.size());
    how.seconds = 15;
    how.title = ui::captionImage("BEST-OF", { 1080, 1920 });
    how.mark = ui::bestMark();
    juce::String report;
    for (const bool own : { true, false })
    {
        if (!own) { how.music = song; how.shape = Edit::same; }
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        if (!makeBestOf({}, made, how)) return "best-of";
        const auto took = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000;
        std::vector<std::pair<double, double>> seen;
        const int fps = own ? 30 : 60;
        if (const auto e = halves(made, own ? 1080 : 1920, own ? 1920 : 1080, seen); e.isNotEmpty()) return "best-of: " + e;
        const double lasts = (double) seen.size() / fps, wanted = kOwnBeat * 20, heard = (double) readSound(made).size() / 2 / kRate;
        auto at = [&](double t) { return seen[(size_t) (t * fps)].first; };
        report << juce::String(lasts, 2) << " s, sound " << juce::String(heard, 2) << " s, greys " << juce::String(at(2.8), 0) << " " << juce::String(at(5.2), 0) << " " << juce::String(at(7.2), 0) << ", made in " << juce::String(took, 1) << " s; ";
        if (std::abs(lasts - wanted) > 0.08 || std::abs(heard - wanted) > 0.12 || std::abs(at(2.8) - 60) > 5 || std::abs(at(5.2) - 120) > 5 || std::abs(at(7.2) - 180) > 5) return "best-of: " + report;
    }
    juce::Logger::writeToLog("best-of: " + report);
    return {};
}

juce::String clipSelfTest(const juce::File& mp4)
{
    const Session session;
    if (!session.ok) return "Media Foundation absent";
    constexpr int w = 640, h = 360, fps = 30;
    size_t made = 0;
    int64_t lasts = 0;
    if (const auto e = makeClip(mp4, w, h, 8, 4, true, [&](BYTE* p, int i)
        {
            for (int k = 0; k < w * h; ++k) p[k] = (BYTE) (16 + (k + i * 4) % 200);
            std::memset(p + w * h, 128, w * h / 2);
        }, made, lasts); e.isNotEmpty()) return e;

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
    const bool good = pictures == made && sounds > 50 && std::llabs((int64_t) len.uhVal.QuadPart - lasts) < kSecond / 5 && lasts >= 4 * kSecond && lasts < 7 * kSecond;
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
    if (!good) return "wrong clip: " + got + ", expected " + juce::String(made) + " / " + juce::String((double) lasts / kSecond, 2) + " s";

    // The video for TikTok, from a walk in Rust in the middle of the night: both halves alike, then the filter lights up the one below
    r.Reset();
    const auto rust = juce::ImageFileFormat::loadFrom(BinaryData::rust_jour_jpg, (size_t) BinaryData::rust_jour_jpgSize).convertedToFormat(juce::Image::RGB);
    const auto dark = mp4.getSiblingFile("clip-night.mp4"), reel = mp4.getSiblingFile("reel.mp4"), copy = mp4.getSiblingFile("clip-filter.mp4");
    size_t shown = 0;
    int64_t length = 0;
    if (const auto e = makeClip(dark, 1280, 720, 6, 6, false, [&](BYTE* p, int i)
        {
            const juce::Image::BitmapData d(rust, juce::Image::BitmapData::readOnly);
            juce::Random grain(i);
            const float zoom = 0.86f - 0.0006f * (float) i, ox = (1.0f - zoom) * 640.0f + 60.0f * std::sin((float) i * 0.021f), oy = (1.0f - zoom) * 360.0f;
            for (int y = 0; y < 720; ++y)
                for (int x = 0; x < 1280; ++x)
                {
                    const auto* c = (const juce::PixelRGB*) d.getPixelPointer(juce::jlimit(0, 1279, (int) ((float) x * zoom + ox)), juce::jlimit(0, 719, (int) ((float) y * zoom + oy)));
                    const float R = 0.066f * c->getRed(), G = 0.0775f * c->getGreen(), B = 0.0924f * c->getBlue();
                    p[y * 1280 + x] = (BYTE) (16.0f + 0.183f * R + 0.614f * G + 0.062f * B + grain.nextFloat());
                    if (((x | y) & 1) != 0) continue;
                    auto* q = p + 1280 * (720 + y / 2) + x;
                    q[0] = (BYTE) (128.5f - 0.101f * R - 0.339f * G + 0.439f * B);
                    q[1] = (BYTE) (128.5f + 0.439f * R - 0.399f * G - 0.040f * B);
                }
        }, shown, length); e.isNotEmpty()) return "night: " + e;
    Reel how;
    how.automatic = true;
    how.force = 1;
    for (int i = 0; i <= 12; ++i) how.marks.push_back(ui::reelMark((float) i / 12.0f));
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    if (!filterClip(dark, reel, how)) return "reel";
    const auto took = juce::Time::getMillisecondCounterHiRes() - t0;
    std::vector<std::pair<double, double>> light, one;
    if (const auto e = halves(reel, 1080, 1920, light); e.isNotEmpty()) return "reel: " + e;
    if (light.size() + 2 < shown || light.size() > shown) return "reel: " + juce::String(light.size()) + " pictures of " + juce::String(shown);
    const auto first = light[5], last = light.back();
    const auto levels = "top " + juce::String(first.first, 1) + " then " + juce::String(last.first, 1) + ", bottom " + juce::String(first.second, 1) + " then " + juce::String(last.second, 1);
    juce::Logger::writeToLog(levels);
    if (std::abs(first.first - first.second) > 6 || last.second < last.first + 20) return "reel: " + levels;
    // The copy in the clip's own format
    how.vertical = false;
    if (!filterClip(dark, copy, how)) return "copy";
    if (const auto e = halves(copy, 1280, 720, one); e.isNotEmpty() || one.size() + 2 < shown) return "copy: " + e + " " + juce::String(one.size());
    if (one.back().second < last.first + 20) return "copy: not filtered, " + juce::String(one.back().second, 1);
    how.progress = [](float) { return false; };  // stopped on the way: nothing is left behind
    if (filterClip(dark, copy, how) || copy.exists()) return "copy: not stopped";
    mp4.getSiblingFile("reel-test.txt").replaceWithText(levels + "\n" + juce::String(shown) + " pictures (" + juce::String((double) length / kSecond, 1) + " s) in " + juce::String(took / 1000.0, 1) + " s\n");
    if (const auto e = editTest(mp4.getParentDirectory(), dark); e.isNotEmpty()) return e;
    return bestTest(mp4.getParentDirectory());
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
bool Recorder::heard() { const juce::File f(juce::SystemStats::getEnvironmentVariable("VXOPTIC_SHOUT", "/none")); return f.exists() && f.deleteFile(); }
int Recorder::froze() { return 0; }
juce::String Recorder::device() const { return impl->device; }
juce::String Recorder::encoder() const { return impl->running ? "NVIDIA H.264 Encoder MFT" : ""; }
juce::String Recorder::error() const { return {}; }
void Recorder::save(const juce::File& f, std::function<void(bool)> done, int) { f.create(); juce::MessageManager::callAsync([done] { done(true); }); }
bool shrinkClip(const juce::File& from, const juce::File& to, juce::int64, double& seconds, int) { seconds = 30; return from.copyFileTo(to); }
bool filterClip(const juce::File& from, const juce::File& to, const Reel& how)
{
    for (int i = 0; i < 40; ++i) { juce::Thread::sleep(100); if (how.progress && !how.progress((float) i / 40.0f)) return false; }
    return from.copyFileTo(to);
}
bool editClip(const juce::File& from, const juce::File& to, const Edit& how)
{
    for (int i = 0; i < 20; ++i) { juce::Thread::sleep(100); if (how.progress && !how.progress((float) i / 20.0f)) return false; }
    return from.copyFileTo(to);
}
bool makeBestOf(const juce::File&, const juce::File& to, const BestOf& how)
{
    for (int i = 0; i < 30; ++i) { juce::Thread::sleep(100); if (how.progress && !how.progress((float) i / 30.0f)) return false; }
    return !how.clips.empty() && how.clips.front().copyFileTo(to);
}
// Thirty seconds of a slow walk through one of the app's own pictures, with two loud moments
struct ClipPlayer::Impl : juce::Timer
{
    void timerCallback() override
    {
        if (playing && owner.position() >= cut.length()) { playing = false; if (owner.onEnd) owner.onEnd(); }
        const double t = playing ? cut.source(owner.position()) : wanted;
        if (!playing) stopTimer();
        const int w = 1100, x = (int) (t * 5);
        auto img = scene.getClippedImage({ x, 40, w, w * 9 / 16 }).rescaled(wide, wide * 9 / 16).convertedToFormat(juce::Image::RGB);
        if (filter)
        {
            juce::Image::BitmapData d(img, juce::Image::BitmapData::readWrite);
            for (int y = 0; y < d.height; ++y)
                for (int i = 0; i < d.width; ++i)
                {
                    auto* p = (juce::PixelRGB*) d.getPixelPointer(i, y);
                    const int r = p->getRed(), g = p->getGreen(), b = p->getBlue();
                    p->setARGB(255, (*filter)(0, r, g, b), (*filter)(1, r, g, b), (*filter)(2, r, g, b));
                }
        }
        if (owner.onPicture) owner.onPicture(img);
    }
    Impl(ClipPlayer& o, int w) : owner(o), wide(w) {}
    ClipPlayer& owner;
    const int wide;
    juce::Image scene = juce::ImageFileFormat::loadFrom(BinaryData::rust_jour_jpg, (size_t) BinaryData::rust_jour_jpgSize);
    std::vector<int16_t> sound;
    std::shared_ptr<const Table> filter;
    Cut cut;
    bool playing = false;
    double wanted = 0, startedAt = 0, started = 0;
};
ClipPlayer::ClipPlayer(const juce::File&, int wide) : impl(std::make_shared<Impl>(*this, wide))
{
    juce::Random r(3);
    for (int i = 0; i < kRate * 30; ++i)
    {
        const double t = (double) i / kRate;
        const float loud = 0.08f + 0.05f * (float) std::sin(t * 1.7) + (std::abs(t - 11) < 1.2 ? 0.75f : 0.0f) + (std::abs(t - 21) < 0.6 ? 0.5f : 0.0f);
        const auto v = (int16_t) (loud * (r.nextFloat() * 2 - 1) * 32000);
        impl->sound.insert(impl->sound.end(), { v, v });
    }
    juce::MessageManager::callAsync([w = std::weak_ptr<Impl>(impl)] { if (auto i = w.lock(); i != nullptr && i->owner.onReady) i->owner.onReady(true); });
}
ClipPlayer::~ClipPlayer() { impl->stopTimer(); }
double ClipPlayer::length() const { return 30; }
juce::Point<int> ClipPlayer::size() const { return { 1920, 1080 }; }
const std::vector<int16_t>& ClipPlayer::sound() const { return impl->sound; }
void ClipPlayer::setFilter(std::shared_ptr<const Table> t) { impl->filter = std::move(t); }
void ClipPlayer::show(double t) { impl->playing = false; impl->wanted = t; impl->startTimer(1); }
void ClipPlayer::play(double made, const Cut& c)
{
    impl->cut = c; impl->startedAt = made; impl->playing = true;
    impl->started = juce::Time::getMillisecondCounterHiRes();
    impl->startTimer(33);
}
void ClipPlayer::stop() { impl->playing = false; impl->stopTimer(); }
bool ClipPlayer::isPlaying() const { return impl->playing; }
double ClipPlayer::position() const { return impl->startedAt + (juce::Time::getMillisecondCounterHiRes() - impl->started) / 1000; }
juce::Image videoThumbnail(const juce::File& f) { return juce::ImageFileFormat::loadFrom(f); }  // on Linux builds, for testing only: a "clip" is a picture
void savedSound() {}
// On Linux builds, for testing only: the microphone is what is added at the end of the file VXOPTIC_MIC (16 bits, one voice)
std::function<void(std::vector<float>&)> micReader()
{
    auto in = std::make_shared<juce::FileInputStream>(juce::File(juce::SystemStats::getEnvironmentVariable("VXOPTIC_MIC", "/none")));
    return [in](std::vector<float>& x)
    {
        int16_t b[8192];
        const int n = in->openedOk() ? in->read(b, sizeof(b)) / 2 : 0;
        for (int i = 0; i < n; ++i) x.push_back((float) b[i] / 32768.0f);
    };
}
bool micRefused()
{
    static bool refused = false;  // like Windows: until the program starts again
    return refused = refused || juce::File(juce::SystemStats::getEnvironmentVariable("VISXEUR_NO_MIC", "/")).existsAsFile();
}
// On Linux builds, for testing only: each sound is added to the folder VXOPTIC_SOUNDS, named by its time
void playWav(const std::vector<char>* wav)
{
    if (const auto dir = juce::SystemStats::getEnvironmentVariable("VXOPTIC_SOUNDS", {}); wav != nullptr && dir.isNotEmpty())
        juce::File(dir).getChildFile(juce::String(juce::Time::currentTimeMillis()) + ".wav").replaceWithData(wav->data(), wav->size());
}
bool animationsOff() { return false; }
juce::String clipSelfTest(const juce::File&) { return "Windows only"; }
struct Eye::Impl {};
Eye::Eye(Recorder& r) : recorder(r) {}
Eye::~Eye() = default;
void Eye::watch(const juce::String& d) { watched = d; }
bool Eye::look(Light&) { return false; }
juce::String Eye::selfTest() { return {}; }
}
#endif
