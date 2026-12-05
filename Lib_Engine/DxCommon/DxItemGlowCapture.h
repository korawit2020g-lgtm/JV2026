#pragma once

// Re-render only an item's existing reflective pass into the shared glow source.
// The caller retains its normal material masks, lighting and blend state.
class DxItemGlowCapture
{
    LPDIRECT3DDEVICEQ m_device;
    LPDIRECT3DSURFACEQ m_original;
    D3DVIEWPORTQ m_viewport;
    bool m_active;
    DxItemGlowCapture(const DxItemGlowCapture&);
    DxItemGlowCapture& operator=(const DxItemGlowCapture&);
public:
    DxItemGlowCapture(LPDIRECT3DDEVICEQ device, LPDIRECT3DSURFACEQ glow, bool enabled)
        : m_device(device), m_original(NULL), m_active(false)
    {
        if (!enabled || !device || !glow) return;
        if (FAILED(device->GetRenderTarget(0, &m_original)) || !m_original) return;
        // Avoid feeding a glow pass back into itself.
        if (m_original == glow) return;
        if (FAILED(device->GetViewport(&m_viewport))) return;
        if (FAILED(device->SetRenderTarget(0, glow))) return;
        // SetRenderTarget resets the viewport, including character previews.
        if (FAILED(device->SetViewport(&m_viewport)))
        {
            device->SetRenderTarget(0, m_original);
            device->SetViewport(&m_viewport);
            return;
        }
        m_active = true;
    }
    ~DxItemGlowCapture()
    {
        if (m_active)
        {
            m_device->SetRenderTarget(0, m_original);
            m_device->SetViewport(&m_viewport);
        }
        if (m_original) m_original->Release();
    }
    bool IsActive() const { return m_active; }
};
