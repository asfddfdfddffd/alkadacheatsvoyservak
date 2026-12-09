#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// weapon_icons.h  –  Loads weapon PNG icons as DX11 textures for ESP rendering
//
//  Usage:
//    1. Call weapon_icons::init(device) once after DX11 device is created.
//    2. In ESP loop: ID3D11ShaderResourceView* tex = weapon_icons::get(hash, &w, &h);
//       if (tex) dl->AddImage(...)
//    3. Call weapon_icons::shutdown() on exit.
// ─────────────────────────────────────────────────────────────────────────────
#include <d3d11.h>
#include <unordered_map>
#include <string>
#include <vector>
#include <cstdio>
#include "../Menu/helpers/stb_image.h"
#include "weapon_icons_data.h"

namespace weapon_icons
{
    struct Entry {
        ID3D11ShaderResourceView* srv = nullptr;
        int w = 0;
        int h = 0;
    };

    // Loaded textures keyed by weapon hash
    inline std::unordered_map<uint32_t, Entry> s_cache;
    inline ID3D11Device* s_device = nullptr;

    inline void init(ID3D11Device* device)
    {
        s_device = device;
    }

    inline ID3D11ShaderResourceView* CreateTextureFromRGBA(ID3D11Device* device, const unsigned char* rgba, int w, int h)
    {
        if (!device || !rgba || w <= 0 || h <= 0) return nullptr;

        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width            = (UINT)w;
        desc.Height           = (UINT)h;
        desc.MipLevels        = 1;
        desc.ArraySize        = 1;
        desc.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage            = D3D11_USAGE_DEFAULT;
        desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem          = rgba;
        initData.SysMemPitch      = (UINT)(w * 4);

        ID3D11Texture2D* tex = nullptr;
        HRESULT hr = device->CreateTexture2D(&desc, &initData, &tex);
        if (FAILED(hr) || !tex) return nullptr;

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format                    = DXGI_FORMAT_R8G8B8A8_UNORM;
        srvDesc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels       = 1;
        srvDesc.Texture2D.MostDetailedMip = 0;

        ID3D11ShaderResourceView* srv = nullptr;
        hr = device->CreateShaderResourceView(tex, &srvDesc, &srv);
        tex->Release();
        if (FAILED(hr)) return nullptr;

        return srv;
    }

    // Returns the SRV for a weapon hash, lazy-loaded on demand
    inline ID3D11ShaderResourceView* get(uint32_t hash, int* out_w = nullptr, int* out_h = nullptr)
    {
        if (hash == 0 || hash == 0xA2719263) // unarmed / fist
            return nullptr;

        auto it = s_cache.find(hash);
        if (it != s_cache.end()) {
            if (out_w) *out_w = it->second.w;
            if (out_h) *out_h = it->second.h;
            return it->second.srv;
        }

        if (!s_device) return nullptr;

        int w = 0, h = 0, ch = 0;
        unsigned char* rgba = nullptr;

        // Load directly from embedded memory blob (zero disk access, no weapons folder needed)
        for (size_t i = 0; i < weapon_icons_data::k_icons_count; ++i) {
            if (weapon_icons_data::k_icons[i].hash == hash) {
                const unsigned char* src = weapon_icons_data::k_blob + weapon_icons_data::k_icons[i].offset;
                int srcSize = (int)weapon_icons_data::k_icons[i].size;
                rgba = stbi_load_from_memory(src, srcSize, &w, &h, &ch, 4);
                break;
            }
        }

        if (!rgba) {
            // Not found, cache null entry so we don't repeat lookup
            s_cache[hash] = { nullptr, 0, 0 };
            return nullptr;
        }

        ID3D11ShaderResourceView* srv = CreateTextureFromRGBA(s_device, rgba, w, h);
        stbi_image_free(rgba);

        Entry e = { srv, w, h };
        s_cache[hash] = e;

        if (out_w) *out_w = w;
        if (out_h) *out_h = h;
        return srv;
    }

    inline void shutdown()
    {
        for (auto& [hash, e] : s_cache) {
            if (e.srv) {
                e.srv->Release();
                e.srv = nullptr;
            }
        }
        s_cache.clear();
        s_device = nullptr;
    }
}
