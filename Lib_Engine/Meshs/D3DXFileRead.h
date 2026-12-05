#pragma once
#include <d3dx9.h>

// D3DXFile data remains valid only while locked. Keep each parser's reads
// balanced even when it leaves through an error label.
class D3DXFileDataLock
{
    ID3DXFileData* m_data;
    HRESULT m_result;
    SIZE_T m_size;
    const void* m_bytes;
    D3DXFileDataLock(const D3DXFileDataLock&);
    D3DXFileDataLock& operator=(const D3DXFileDataLock&);
public:
    explicit D3DXFileDataLock(ID3DXFileData* data)
        : m_data(data), m_result(E_POINTER), m_size(0), m_bytes(NULL)
    {
        if(m_data) m_result = m_data->Lock(&m_size, &m_bytes);
    }
    ~D3DXFileDataLock() { if(SUCCEEDED(m_result)) m_data->Unlock(); }
    HRESULT Result() const { return m_result; }
    SIZE_T Size() const { return m_size; }
    const void* Bytes() const { return m_bytes; }
};
