#pragma once
#include <juce_core/juce_core.h>
#include "Lang.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11_4.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

namespace vv
{
using Microsoft::WRL::ComPtr;

// One screen as Windows hands it over (Desktop Duplication): its pictures are already on the graphics card, nothing is put into the game.
// Windows gives a program one copy of a screen, not two
struct ScreenCopy
{
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGIOutput1> output;
    ComPtr<IDXGIOutputDuplication> copy;
    UINT vendor = 0;
    int w = 0, h = 0;
    HRESULT why = S_OK;  // Windows' last answer to duplicate()

    // The graphics card and the output that drive this monitor; "" when all is well
    juce::String find(const juce::String& name, UINT flags = 0)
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
                if (FAILED(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT | flags,
                                             nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context))) return "D3D11";
                return FAILED(o.As(&output)) ? "DXGI 1.2" : "";
            }
        }
        return vxlang::tx("écran introuvable");
    }

    // (Re)starts the copy: a game changing the screen mode ends it
    bool duplicate()
    {
        copy.Reset();
        why = output == nullptr ? E_POINTER : output->DuplicateOutput(device.Get(), &copy);
        if (FAILED(why)) return false;
        DXGI_OUTDUPL_DESC d {};
        copy->GetDesc(&d);
        w = (int) d.ModeDesc.Width;
        h = (int) d.ModeDesc.Height;
        return true;
    }

    // One tiny job per picture: it goes ahead of the game's queue instead of waiting behind it and stuttering
    void hurry()
    {
        ComPtr<IDXGIDevice> dxgi;
        if (SUCCEEDED(device.As(&dxgi))) dxgi->SetGPUThreadPriority(7);
    }

    // The picture of the screen, on the card, for whoever draws or measures it
    ComPtr<ID3D11Texture2D> texture()
    {
        D3D11_TEXTURE2D_DESC t {};
        t.Width = (UINT) w; t.Height = (UINT) h;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        t.SampleDesc.Count = 1;
        t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> out;
        device->CreateTexture2D(&t, nullptr, &out);
        return out;
    }
};
}
