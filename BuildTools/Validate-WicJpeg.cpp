#include "../Lib_Engine/DxCommon/WicJpeg.h"
#include <cstdio>
#include <vector>

static int failures = 0;
static void Check(bool condition, const char* message)
{
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); ++failures; }
}

static bool WriteFileBytes(const std::wstring& path, const std::vector<BYTE>& bytes)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool success = !!WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, NULL)
        && written == bytes.size();
    CloseHandle(file);
    return success;
}

static std::vector<BYTE> ReadFileBytes(const std::wstring& path)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return std::vector<BYTE>();
    std::vector<BYTE> bytes(GetFileSize(file, NULL));
    DWORD read = 0;
    if (!ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, NULL) || read != bytes.size()) bytes.clear();
    CloseHandle(file);
    return bytes;
}

static std::vector<BYTE> MakeBmp(int bits, bool topDown)
{
    const int width = 17, height = 32;
    const DWORD stride = ((width * bits + 31) / 32) * 4;
    const DWORD offset = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    std::vector<BYTE> bytes(offset + stride * height, 0);
    BITMAPFILEHEADER file = {};
    file.bfType = 0x4d42;
    file.bfSize = static_cast<DWORD>(bytes.size());
    file.bfOffBits = offset;
    BITMAPINFOHEADER bitmap = {};
    bitmap.biSize = sizeof(bitmap);
    bitmap.biWidth = width;
    bitmap.biHeight = topDown ? -height : height;
    bitmap.biPlanes = 1;
    bitmap.biBitCount = static_cast<WORD>(bits);
    bitmap.biSizeImage = stride * height;
    memcpy(bytes.data(), &file, sizeof(file));
    memcpy(bytes.data() + sizeof(file), &bitmap, sizeof(bitmap));
    for (int y = 0; y < height; ++y)
    {
        const int row = topDown ? y : height - 1 - y;
        for (int x = 0; x < width; ++x)
        {
            BYTE* pixel = bytes.data() + offset + row * stride + x * (bits / 8);
            pixel[0] = y < height / 2 ? 0 : 240;
            pixel[1] = 0;
            pixel[2] = y < height / 2 ? 240 : 0;
            if (bits == 32) pixel[3] = 128;
        }
    }
    return bytes;
}

static BOOL Convert(const std::wstring& path, BOOL removeSource)
{
#ifdef UNICODE
    return DxImageEncoding::BitmapToJpegWic(path.c_str(), removeSource);
#else
    const int count = WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, NULL, 0, NULL, NULL);
    std::vector<char> bytes(count);
    WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, bytes.data(), count, NULL, NULL);
    return DxImageEncoding::BitmapToJpegWic(bytes.data(), removeSource);
#endif
}

static void CheckJpeg(const std::wstring& path)
{
    ATL::CComPtr<IWICImagingFactory> factory;
    ATL::CComPtr<IWICBitmapDecoder> decoder;
    ATL::CComPtr<IWICBitmapFrameDecode> frame;
    ATL::CComPtr<IWICFormatConverter> converter;
    HRESULT hr = factory.CoCreateInstance(CLSID_WICImagingFactory);
    if (SUCCEEDED(hr)) hr = factory->CreateDecoderFromFilename(path.c_str(), NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr)) hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) hr = converter->Initialize(frame, GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom);
    UINT width = 0, height = 0;
    if (SUCCEEDED(hr)) hr = converter->GetSize(&width, &height);
    Check(SUCCEEDED(hr) && width == 17 && height == 32, "JPEG decode/dimensions");
    if (FAILED(hr) || width != 17 || height != 32) return;
    std::vector<BYTE> pixels(width * height * 3);
    hr = converter->CopyPixels(NULL, width * 3, static_cast<UINT>(pixels.size()), pixels.data());
    Check(SUCCEEDED(hr), "JPEG pixel read");
    if (FAILED(hr)) return;
    const BYTE* top = pixels.data() + (4 * width + 8) * 3;
    const BYTE* bottom = pixels.data() + (27 * width + 8) * 3;
    Check(top[2] > 200 && top[0] < 35 && top[1] < 35, "top row stays red (orientation/stride)");
    Check(bottom[0] > 200 && bottom[1] < 35 && bottom[2] < 35, "bottom row stays blue (orientation/stride)");
}

int main(int argc, char** argv)
{
    if (argc != 2) { std::fprintf(stderr, "Usage: Validate-WicJpeg <existing-output-directory>\n"); return 2; }
    const int count = MultiByteToWideChar(CP_ACP, 0, argv[1], -1, NULL, 0);
    std::vector<wchar_t> wide(count);
    MultiByteToWideChar(CP_ACP, 0, argv[1], -1, wide.data(), count);
    const std::wstring directory = std::wstring(wide.data()) + L"\\";
    // Exercise the normal MFC STA caller: the implementation's MTA request
    // returns RPC_E_CHANGED_MODE and must preserve this apartment.
    const HRESULT initialized = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(initialized)) return 3;
    for (int bits = 24; bits <= 32; bits += 8)
        for (int orientation = 0; orientation < 2; ++orientation)
        {
            wchar_t base[64];
            swprintf_s(base, L"wic-%d-%s", bits, orientation ? L"top" : L"bottom");
            const std::wstring input = directory + base + L".bmp";
            const std::wstring output = directory + base + L".jpg";
            const std::vector<BYTE> original = MakeBmp(bits, orientation != 0);
            Check(WriteFileBytes(input, original), "write BMP fixture");
            Check(!!Convert(input, FALSE), "convert 24/32bit BMP");
            Check(ReadFileBytes(input) == original, "successful conversion preserves source when requested");
            CheckJpeg(output);
        }

    const std::wstring removeInput = directory + L"remove.bmp";
    Check(WriteFileBytes(removeInput, MakeBmp(24, false)), "write deletion fixture");
    Check(!!Convert(removeInput, TRUE), "convert with source deletion");
    Check(GetFileAttributesW(removeInput.c_str()) == INVALID_FILE_ATTRIBUTES, "delete source only after successful encoding");
    CheckJpeg(directory + L"remove.jpg");

    const std::wstring invalidInput = directory + L"invalid.bmp";
    const std::vector<BYTE> invalid(20, 0x5a);
    Check(WriteFileBytes(invalidInput, invalid), "write invalid fixture");
    Check(!Convert(invalidInput, TRUE), "reject corrupt bitmap");
    Check(ReadFileBytes(invalidInput) == invalid, "decoder failure preserves source");

    const std::wstring lockedInput = directory + L"locked.bmp";
    const std::wstring lockedOutput = directory + L"locked.jpg";
    const std::vector<BYTE> valid = MakeBmp(32, true);
    Check(WriteFileBytes(lockedInput, valid), "write locked-output fixture");
    HANDLE locked = CreateFileW(lockedOutput.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    Check(locked != INVALID_HANDLE_VALUE, "lock destination");
    Check(!Convert(lockedInput, TRUE), "report destination write failure");
    CloseHandle(locked);
    Check(ReadFileBytes(lockedInput) == valid, "write failure preserves source");

    const std::wstring sameInput = directory + L"already.jpg";
    Check(WriteFileBytes(sameInput, valid), "write source-name collision fixture");
    Check(!Convert(sameInput, TRUE), "reject overwriting source .jpg path");
    Check(ReadFileBytes(sameInput) == valid, "same-name failure preserves source");
    Check(!DxImageEncoding::BitmapToJpegWic(NULL, TRUE), "reject null filename");
    const HRESULT apartmentCheck = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    Check(apartmentCheck == S_FALSE, "caller COM apartment remains initialized");
    if (SUCCEEDED(apartmentCheck)) CoUninitialize();
    CoUninitialize();
    if (failures == 0) std::puts("WIC JPEG functional validation passed");
    return failures == 0 ? 0 : 1;
}
