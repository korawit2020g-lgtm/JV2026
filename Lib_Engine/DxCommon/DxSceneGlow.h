#pragma once
#include <d3dx9.h>
#include <cstring>

// Extract highlights from the completed 3D image, preserving their RGB ratios.
// It runs before the interface and shares the existing glow blur/compositor.
class DxSceneGlow
{
    IDirect3DDevice9* m_device;
    IDirect3DTexture9* m_texture;
    IDirect3DSurface9* m_surface;
    IDirect3DPixelShader9* m_shader;
    IDirect3DStateBlock9* m_state;
    UINT m_width,m_height;
    D3DFORMAT m_format;
    bool m_failed;
    DxSceneGlow(const DxSceneGlow&);
    DxSceneGlow& operator=(const DxSceneGlow&);

    template<class T> static void Release(T*& value)
    {
        if (value) value->Release();
        value=NULL;
    }
    struct SavedState
    {
        IDirect3DDevice9* device;
        IDirect3DStateBlock9* state;
        IDirect3DSurface9* target;
        IDirect3DSurface9* depth;
        D3DVIEWPORT9 viewport;
        bool valid;
        SavedState(IDirect3DDevice9* d,IDirect3DStateBlock9* s)
            :device(d),state(s),target(NULL),depth(NULL),valid(false)
        {
            if (FAILED(device->GetRenderTarget(0,&target)) || !target) return;
            if (FAILED(device->GetViewport(&viewport))) return;
            const HRESULT depthResult=device->GetDepthStencilSurface(&depth);
            if (FAILED(depthResult) && depthResult!=D3DERR_NOTFOUND) return;
            if (FAILED(state->Capture())) return;
            valid=true;
        }
        ~SavedState()
        {
            if (valid)
            {
                device->SetRenderTarget(0,target);
                device->SetDepthStencilSurface(depth);
                state->Apply();
                device->SetViewport(&viewport);
            }
            Release(target); Release(depth);
        }
    };
    HRESULT Prepare(IDirect3DDevice9* device)
    {
        if (device!=m_device) { Invalidate(); m_device=device; }
        if (m_failed) return D3DERR_NOTAVAILABLE;
        D3DCAPS9 caps;
        HRESULT hr=device->GetDeviceCaps(&caps);
        if (FAILED(hr)) return hr;
        if (caps.PixelShaderVersion<D3DPS_VERSION(2,0))
        {
            m_failed=true;
            return D3DERR_NOTAVAILABLE;
        }
        if (!m_shader)
        {
            ID3DXBuffer* code=NULL;
            ID3DXBuffer* errors=NULL;
            hr=D3DXCompileShader(ShaderSource(),(UINT)std::strlen(ShaderSource()),
                NULL,NULL,"main","ps_2_0",0,&code,&errors,NULL);
            if (SUCCEEDED(hr) && code)
                hr=device->CreatePixelShader((const DWORD*)code->GetBufferPointer(),&m_shader);
            else if (SUCCEEDED(hr)) hr=E_FAIL;
            Release(code); Release(errors);
            if (FAILED(hr)) { m_failed=true; return hr; }
        }
        if (!m_state) return device->CreateStateBlock(D3DSBT_ALL,&m_state);
        return S_OK;
    }
    HRESULT PrepareTexture(IDirect3DDevice9* device,const D3DSURFACE_DESC& desc)
    {
        if (m_texture && m_surface && m_width==desc.Width && m_height==desc.Height && m_format==desc.Format)
            return S_OK;
        Release(m_surface); Release(m_texture);
        m_width=desc.Width; m_height=desc.Height; m_format=desc.Format;
        HRESULT hr=device->CreateTexture(m_width,m_height,1,D3DUSAGE_RENDERTARGET,
            m_format,D3DPOOL_DEFAULT,&m_texture,NULL);
        if (FAILED(hr)) return hr;
        return m_texture->GetSurfaceLevel(0,&m_surface);
    }
    DxSceneGlow():m_device(NULL),m_texture(NULL),m_surface(NULL),m_shader(NULL),
        m_state(NULL),m_width(0),m_height(0),m_format(D3DFMT_UNKNOWN),m_failed(false) {}
public:
    static DxSceneGlow& GetInstance() { static DxSceneGlow value; return value; }
    ~DxSceneGlow() { Invalidate(); }
    void Invalidate()
    {
        Release(m_state); Release(m_shader); Release(m_surface); Release(m_texture);
        m_device=NULL; m_width=m_height=0; m_format=D3DFMT_UNKNOWN; m_failed=false;
    }
    static const char* ShaderSource()
    {
        return
            "sampler2D scene : register(s0);\n"
            "float4 main(float2 uv : TEXCOORD0) : COLOR0 {\n"
            " float3 rgb=tex2D(scene,uv).rgb;\n"
            " float hi=max(rgb.r,max(rgb.g,rgb.b));\n"
            " float lo=min(rgb.r,min(rgb.g,rgb.b));\n"
            " float saturation=(hi-lo)/max(hi,0.0001);\n"
            " float threshold=lerp(0.95,0.55,saturation);\n"
            " float amount=max(hi-threshold,0.0)/max(hi,0.0001);\n"
            " return float4(rgb*amount*0.65,1.0);\n"
            "}\n";
    }
    HRESULT RenderHighlights(IDirect3DDevice9* device,IDirect3DSurface9* glowTarget)
    {
        if (!device || !glowTarget) return E_INVALIDARG;
        HRESULT hr=Prepare(device);
        if (FAILED(hr)) return hr;
        SavedState saved(device,m_state);
        if (!saved.valid) return E_FAIL;
        if (saved.target==glowTarget) return S_FALSE;
        D3DSURFACE_DESC desc,glowDesc;
        hr=saved.target->GetDesc(&desc);
        if (FAILED(hr)) return hr;
        hr=glowTarget->GetDesc(&glowDesc);
        if (FAILED(hr)) return hr;
        hr=PrepareTexture(device,desc);
        if (FAILED(hr)) return hr;
        // StretchRect also resolves a multisampled back buffer for sampling.
        hr=device->StretchRect(saved.target,NULL,m_surface,NULL,D3DTEXF_NONE);
        if (FAILED(hr)) return hr;
        hr=device->SetDepthStencilSurface(NULL);
        if (FAILED(hr)) return hr;
        hr=device->SetRenderTarget(0,glowTarget);
        if (FAILED(hr)) return hr;
        D3DVIEWPORT9 viewport={0,0,glowDesc.Width,glowDesc.Height,0.f,1.f};
        hr=device->SetViewport(&viewport);
        if (FAILED(hr)) return hr;
        struct Vertex { float x,y,z,w,u,v; };
        const float width=(float)glowDesc.Width,height=(float)glowDesc.Height;
        const Vertex vertices[4]={
            {-0.5f,-0.5f,0.f,1.f,0.f,0.f},{width-0.5f,-0.5f,0.f,1.f,1.f,0.f},
            {-0.5f,height-0.5f,0.f,1.f,0.f,1.f},{width-0.5f,height-0.5f,0.f,1.f,1.f,1.f}};
        device->SetVertexShader(NULL);
        device->SetPixelShader(m_shader);
        device->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
        device->SetRenderState(D3DRS_ZENABLE,FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
        device->SetRenderState(D3DRS_FOGENABLE,FALSE);
        device->SetRenderState(D3DRS_LIGHTING,FALSE);
        device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
        device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE,FALSE);
        device->SetRenderState(D3DRS_FILLMODE,D3DFILL_SOLID);
        device->SetRenderState(D3DRS_CLIPPLANEENABLE,0);
        device->SetRenderState(D3DRS_SRGBWRITEENABLE,FALSE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE,0x0f);
        // Preserve any glow authored by effects rendered late in the 3D frame.
        device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
        device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE,FALSE);
        device->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);
        device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
        device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
        device->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
        device->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
        device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);
        device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
        device->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
        device->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,FALSE);
        hr=device->SetTexture(0,m_texture);
        if (FAILED(hr)) return hr;
        return device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,vertices,sizeof(Vertex));
    }
};
