#include <afxwin.h>
#include "../FileCrypt/FileCryptModes.h"
#include <cstdio>
#include <stdexcept>
#include <string>

static void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
static std::vector<unsigned char> Sample(size_t header,size_t payload){std::vector<unsigned char> value(header+payload);for(size_t i=0;i<value.size();++i)value[i]=static_cast<unsigned char>((i*37+19)%256);return value;}
static void CheckTamper(FileCryptModes::Mode mode,std::vector<unsigned char> wrapped,EMRCRYPT_BYTE_TYPE type=EMRCRYPT_BYTE_TYPE_NONE,size_t bypass=0){Check(wrapped.size()>AssetKeyEnvelope::HeaderBytes,"Short fixture");wrapped.back()^=1;std::vector<unsigned char> result;Check(!FileCryptModes::Transform(mode,wrapped,result,type,bypass),"Accepted unauthenticated marked input");}
int main(int argc,char** argv)
{
    try
    {
        Check(argc==2,"Usage: private-work-directory");
        using namespace FileCryptModes;
        const EMRCRYPT_BYTE_TYPE type=EMRCRYPT_BYTE_TYPE_ITEM_VER_1;
        const auto plain=Sample(132,97);
        std::vector<unsigned char> encrypted,restored,legacy=plain;
        RCryptByte byte;byte.SetType(type);Check(byte.Encrypt(legacy.data()+132,static_cast<DWORD>(legacy.size()-132)),"Legacy byte encryption failed");
        Check(Transform(EncryptStream,plain,encrypted,type,132),"Stream encryption failed");
        Check(AssetKeyEnvelope::HasMagic(encrypted.data(),encrypted.size()),"Stream output lacks new envelope");
        Check(AssetKeyEnvelope::Decode(encrypted.data(),encrypted.size(),AssetKeyEnvelope::Serial,restored)&&restored==legacy,"Stream wrapper changed selected legacy bytes");
        Check(Transform(DecryptStream,encrypted,restored,type,132)&&restored==plain,"Authenticated stream decrypt failed");
        Check(Transform(DecryptStream,legacy,restored,type,132)&&restored==plain,"Legacy stream read changed");
        CheckTamper(DecryptStream,encrypted,type,132);
        Check(!Transform(EncryptStream,plain,restored,EMRCRYPT_BYTE_TYPE_NONE,132),"Accepted invalid byte type");
        Check(!Transform(EncryptStream,plain,restored,type,plain.size()),"Accepted oversized bypass");

        for(size_t bypass: {size_t(0),size_t(128),size_t(132),size_t(136)})
        {
            auto original=Sample(136,97),old=original;compbyte::encode_old(old.data()+bypass,static_cast<DWORD>(old.size()-bypass));
            Check(Transform(DecryptOriginal,old,restored,EMRCRYPT_BYTE_TYPE_NONE,bypass)&&restored==original,"Original legacy decrypt changed");
            Check(AssetKeyEnvelope::Encode(old.data(),old.size(),AssetKeyEnvelope::Serial,encrypted),"Original wrapping failed");
            Check(Transform(DecryptOriginal,encrypted,restored,EMRCRYPT_BYTE_TYPE_NONE,bypass)&&restored==original,"Original authenticated decrypt failed");
            CheckTamper(DecryptOriginal,encrypted,EMRCRYPT_BYTE_TYPE_NONE,bypass);
        }

        auto ran2Decoded=Sample(144,97),ran2Cipher=ran2Decoded;
        RAN2_CRYPT::byte_encode(ran2Cipher.data()+132,static_cast<DWORD>(ran2Cipher.size()-132));
        std::vector<unsigned char> ran2Expected(ran2Decoded.size()-12);
        memcpy(ran2Expected.data(),ran2Decoded.data(),132);memcpy(ran2Expected.data()+132,ran2Decoded.data()+144,ran2Decoded.size()-144);
        Check(Transform(DecryptRan2,ran2Cipher,restored)&&restored==ran2Expected,"Ran2 plain conversion changed bytes");
        Check(AssetKeyEnvelope::Encode(ran2Cipher.data(),ran2Cipher.size(),AssetKeyEnvelope::Serial,encrypted),"Ran2 wrapping failed");
        Check(Transform(DecryptRan2,encrypted,restored)&&restored==ran2Expected,"Wrapped Ran2 plain conversion failed");
        std::vector<unsigned char> converted;
        Check(Transform(DecryptRan2,encrypted,converted,EMRCRYPT_BYTE_TYPE_NONE,0,true),"Ran2 encrypted conversion failed");
        auto convertedExpected=ran2Expected;compbyte::encode_old(convertedExpected.data()+132,static_cast<DWORD>(convertedExpected.size()-132));
        Check(AssetKeyEnvelope::Decode(converted.data(),converted.size(),AssetKeyEnvelope::Serial,restored)&&restored==convertedExpected,"Ran2 convert=true did not wrap old cipher output");
        Check(Transform(DecryptOriginal,converted,restored,EMRCRYPT_BYTE_TYPE_NONE,132)&&restored==ran2Expected,"Ran2 converted stream no longer decrypts");
        Check(!Transform(DecryptRan2,std::vector<unsigned char>(144),restored),"Ran2 accepted a truncated source");
        CheckTamper(DecryptRan2,encrypted);

        const std::string xml="\xef\xbb\xbf<?xml version=\"1.0\"?>\r\n<fixture value=\"exact bytes\">\tdata</fixture>\r\n";
        const std::vector<unsigned char> xmlBytes(xml.begin(),xml.end());
        Check(Transform(EncryptXml,xmlBytes,encrypted),"XML encryption failed");
        Check(AssetKeyEnvelope::Decode(encrypted.data(),encrypted.size(),AssetKeyEnvelope::Xml,restored)&&restored==xmlBytes,"XML encrypt normalized plaintext bytes");
        Check(Transform(DecryptXml,encrypted,restored)&&restored==xmlBytes,"XML authenticated decryption failed");
        CheckTamper(DecryptXml,encrypted);
        Check(!Transform(DecryptStream,encrypted,restored,type,0),"Stream accepted XML-family envelope");
        CRCryptXML xmlLegacy;Check(xmlLegacy.Initialize(),"Legacy XML init failed");auto oldXml=xmlBytes;Check(xmlLegacy.Encrypt(oldXml.data(),static_cast<DWORD>(oldXml.size())),"Legacy XML encode failed");
        Check(Transform(DecryptXml,oldXml,restored)&&restored==xmlBytes,"Legacy XML decode changed");
        Check(Transform(EncryptXml,{},encrypted)&&Transform(DecryptXml,encrypted,restored)&&restored.empty(),"Empty XML byte roundtrip failed");

        const std::string prefix=std::string(argv[1])+"\\";
        Check(WriteBytes((prefix+"input.xml").c_str(),xmlBytes),"Fixture write failed");
        Check(ConvertFile(EncryptXml,(prefix+"input.xml").c_str(),(prefix+"encrypted.xmlx").c_str()),"Checked XML file encode failed");
        Check(ConvertFile(DecryptXml,(prefix+"encrypted.xmlx").c_str(),(prefix+"output.xml").c_str()),"Checked XML file decode failed");
        Check(ReadBytes((prefix+"output.xml").c_str(),restored)&&restored==xmlBytes,"Checked file I/O changed bytes");
        Check(!ReadBytes((prefix+"absent-input.file").c_str(),restored),"Missing input reported success");
        Check(!WriteBytes((prefix+"absent-directory\\output.file").c_str(),xmlBytes),"Failed output open reported success");
        std::puts("PASS actual shared FileCrypt mode helpers: authenticated XML/exact plaintext, selected legacy stream wrap, legacy reads, Orig bypasses, Ran2 plain/convert output, tamper/family/count rejection and checked file I/O. No GUI/game/server or runtime assets used.");
        return 0;
    }
    catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}
}
