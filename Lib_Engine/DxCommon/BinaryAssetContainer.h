#pragma once

#include <cstdio>
#include <cstring>
#include <climits>
#include <memory>
#include <new>
#include <string>
#include <vector>

// Internal CPU-only helpers for the versioned MXF/MTF byte containers.
namespace JuverBinaryContainer
{
    enum { HeaderSize = 12 };
    struct FileCloser { void operator()(FILE* file) const { if (file) std::fclose(file); } };
    typedef std::unique_ptr<FILE, FileCloser> OwnedFile;

    inline bool Header(FILE* file, int& version, int& length, int& type)
    {
        static_assert(sizeof(int) == 4, "The legacy container uses three little-endian 32-bit fields");
        if (!file || _fseeki64(file, 0, SEEK_END) != 0) return false;
        const __int64 physical = _ftelli64(file);
        if (physical < HeaderSize || physical > INT_MAX || _fseeki64(file, 0, SEEK_SET) != 0) return false;
        int fields[3] = {};
        if (std::fread(fields, sizeof(int), 3, file) != 3 || fields[1] <= 0 ||
            fields[1] != physical - HeaderSize) return false;
        version = fields[0]; length = fields[1]; type = fields[2];
        return true;
    }
    inline bool Payload(FILE* file, int length, std::vector<BYTE>& bytes)
    {
        if (!file || length <= 0 || length > INT_MAX - HeaderSize) return false;
        try { bytes.resize(static_cast<size_t>(length)); }
        catch (const std::bad_alloc&) { return false; }
        return std::fread(bytes.data(), 1, bytes.size(), file) == bytes.size();
    }
    inline bool Plain(FILE* file, std::vector<BYTE>& bytes)
    {
        if (!file || _fseeki64(file, 0, SEEK_END) != 0) return false;
        const __int64 length = _ftelli64(file);
        if (length <= 0 || length > INT_MAX - HeaderSize || _fseeki64(file, 0, SEEK_SET) != 0) return false;
        return Payload(file, static_cast<int>(length), bytes);
    }
    inline bool Encode(const BYTE* bytes, size_t length, int type, int wireVersion, const unsigned char* key, std::vector<BYTE>& encoded)
    {
        if (!bytes || !key || !length || length > static_cast<size_t>(INT_MAX - HeaderSize)) return false;
        std::vector<BYTE> output;
        try { output.resize(HeaderSize + length); }
        catch (const std::bad_alloc&) { return false; }
        const int fields[3] = { wireVersion, static_cast<int>(length), type };
        std::memcpy(output.data(), fields, HeaderSize);
        for (size_t i = 0; i < length; ++i)
            output[HeaderSize+i] = static_cast<BYTE>((bytes[i] ^ key[i % 256]) + 0xff);
        encoded.swap(output);
        return true;
    }
    inline void Decode(std::vector<BYTE>& bytes, const unsigned char* key)
    {
        for (size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = static_cast<BYTE>(bytes[i] - 0xff) ^ key[i % 256];
    }
    inline std::string WithExtension(const char* file, const char* extension)
    {
        std::string output(file ? file : "");
        const size_t slash = output.find_last_of("\\/");
        const size_t dot = output.find_last_of('.');
        if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) output.resize(dot);
        output += extension;
        return output;
    }
    inline bool Write(const char* file, const BYTE* bytes, size_t length)
    {
        if (!file || !*file || !bytes || !length) return false;
        FILE* output = std::fopen(file, "wb");
        if (!output) return false;
        const bool written = std::fwrite(bytes, 1, length, output) == length;
        const bool closed = std::fclose(output) == 0;
        return written && closed;
    }
}