#pragma once

#include <windows.h>
#include <wincodec.h>
#include <atlbase.h>
#include <string>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

// The legacy Intel JPEG Library is x86-only. WIC provides a native x64
// implementation and decodes both 24-bit and 32-bit BMP row layouts.
namespace DxImageEncoding
{
    inline BOOL BitmapToJpegWic(LPCTSTR inputPath, BOOL deleteBitmap)
    {
        if (!inputPath || !*inputPath) return FALSE;
        std::wstring source;
#ifdef UNICODE
        source = inputPath;
#else
        const int count = MultiByteToWideChar(CP_ACP, 0, inputPath, -1, NULL, 0);
        if (count <= 1) return FALSE;
        source.resize(count);
        if (!MultiByteToWideChar(CP_ACP, 0, inputPath, -1, &source[0], count)) return FALSE;
        source.resize(count - 1);
#endif
        std::wstring output = source;
        const std::wstring::size_type dot = output.find_last_of(L'.');
        const std::wstring::size_type slash = output.find_last_of(L"/\\");
        if (dot != std::wstring::npos && (slash == std::wstring::npos || dot > slash))
            output.replace(dot + 1, std::wstring::npos, L"jpg");
        else
            output += L".jpg";
        // Never truncate the source when the caller already supplied .jpg.
        if (_wcsicmp(source.c_str(), output.c_str()) == 0) return FALSE;

        const HRESULT init = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        if (FAILED(init) && init != RPC_E_CHANGED_MODE) return FALSE;
        struct ComScope
        {
            bool initialized;
            ~ComScope() { if (initialized) CoUninitialize(); }
        } scope = { SUCCEEDED(init) };

        ATL::CComPtr<IWICImagingFactory> factory;
        ATL::CComPtr<IWICBitmapDecoder> decoder;
        ATL::CComPtr<IWICBitmapFrameDecode> decodedFrame;
        ATL::CComPtr<IWICFormatConverter> converter;
        ATL::CComPtr<IWICStream> stream;
        ATL::CComPtr<IWICBitmapEncoder> encoder;
        ATL::CComPtr<IWICBitmapFrameEncode> frame;
        ATL::CComPtr<IPropertyBag2> options;
        HRESULT hr = factory.CoCreateInstance(CLSID_WICImagingFactory);
        if (SUCCEEDED(hr)) hr = factory->CreateDecoderFromFilename(source.c_str(), NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
        if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &decodedFrame);
        if (SUCCEEDED(hr)) hr = factory->CreateFormatConverter(&converter);
        if (SUCCEEDED(hr)) hr = converter->Initialize(decodedFrame, GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom);
        if (SUCCEEDED(hr)) hr = factory->CreateStream(&stream);
        if (SUCCEEDED(hr)) hr = stream->InitializeFromFilename(output.c_str(), GENERIC_WRITE);
        if (SUCCEEDED(hr)) hr = factory->CreateEncoder(GUID_ContainerFormatJpeg, NULL, &encoder);
        if (SUCCEEDED(hr)) hr = encoder->Initialize(stream, WICBitmapEncoderNoCache);
        if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, &options);
        if (SUCCEEDED(hr))
        {
            PROPBAG2 quality = {};
            quality.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
            VARIANT value;
            VariantInit(&value);
            value.vt = VT_R4;
            value.fltVal = 0.90f;
            hr = options->Write(1, &quality, &value);
        }
        if (SUCCEEDED(hr)) hr = frame->Initialize(options);
        UINT width = 0, height = 0;
        if (SUCCEEDED(hr)) hr = decodedFrame->GetSize(&width, &height);
        if (SUCCEEDED(hr)) hr = frame->SetSize(width, height);
        WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
        if (SUCCEEDED(hr)) hr = frame->SetPixelFormat(&format);
        if (SUCCEEDED(hr) && !IsEqualGUID(format, GUID_WICPixelFormat24bppBGR)) hr = WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT;
        if (SUCCEEDED(hr)) hr = frame->WriteSource(converter, NULL);
        if (SUCCEEDED(hr)) hr = frame->Commit();
        if (SUCCEEDED(hr)) hr = encoder->Commit();
        // Release the input decoder before deleting its source file.
        converter.Release();
        decodedFrame.Release();
        decoder.Release();
        if (FAILED(hr)) return FALSE;
        if (deleteBitmap && !DeleteFileW(source.c_str())) return FALSE;
        return TRUE;
    }
}
