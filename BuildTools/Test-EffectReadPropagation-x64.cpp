#include "../Lib_Engine/stdafx.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Meshs/DxFrameMesh.h"
#include "../Lib_Engine/DxEffect/DxEffectGlow.h"
#include <stdexcept>

static void Check(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

enum FrameCase { FirstEffects, SecondEffects, SiblingFailure, ChildFailure, EmptyFrame };

static void WriteBadEffect(CSerialFile& file)
{
    // Genuine Glow record. The material block cannot contain MAXDWORD
    // materials. Loading must fail before AdaptToDxFrame/Create(null device).
    file << BOOL(FALSE);
    file << DxEffectGlow::TYPEID;
    file << DxEffectGlow::VERSION;
    file << DWORD(sizeof(GLOW_PROPERTY));
    GLOW_PROPERTY property = {};
    file.WriteBuffer(&property,sizeof(property));
    file << BOOL(FALSE);
    file << DWORD(sizeof(DWORD));
    file << DWORD(MAXDWORD);
}

static void WriteFrame(CSerialFile& file, bool beta, FrameCase which)
{
    if (beta) file << DWORD(0x0100);
    D3DXVECTOR3 vector(0,0,0);
    D3DXMATRIXA16 matrix;
    D3DXMatrixIdentity(&matrix);
    file.WriteBuffer(&vector,sizeof(vector));
    file.WriteBuffer(&vector,sizeof(vector));
    for(unsigned i=0;i<3;++i) file.WriteBuffer(&matrix,sizeof(matrix));
    file << BOOL(FALSE); // no frame name
    file << BOOL(FALSE); // no mesh/GPU resources
    file << DWORD(which==FirstEffects ? 1 : 0);
    if(which==FirstEffects) { WriteBadEffect(file); return; }
    file << DWORD(which==SecondEffects ? 1 : 0);
    if(which==SecondEffects) { WriteBadEffect(file); return; }
    file << BOOL(which==SiblingFailure);
    if(which==SiblingFailure) { WriteFrame(file,beta,FirstEffects); return; }
    file << BOOL(which==ChildFailure);
    if(which==ChildFailure) WriteFrame(file,beta,FirstEffects);
}

static void RunCase(const std::string& path, bool beta, FrameCase which)
{
    long expectedEnd=0;
    {
        CSerialFile file(FOT_WRITE,path.c_str());
        Check(file.IsOpen()!=FALSE,"Fixture create failed");
        WriteFrame(file,beta,which);
        expectedEnd=file.GetfTell();
    }
    CSerialFile file(FOT_READ,path.c_str());
    Check(file.IsOpen()!=FALSE,"Fixture reopen failed");
    DxFrame frame;
    PDXEFFECTBASE globalEffects=NULL;
    DxFrame* alphaFrames=NULL;
    const BOOL loaded=beta ? frame.LoadFile_BETA(file,NULL,globalEffects,alphaFrames)
                           : frame.LoadFile(file,NULL,globalEffects,alphaFrames);
    Check((loaded!=FALSE)==(which==EmptyFrame),"Wrong parent frame load result");
    Check(globalEffects==NULL,"Failed effect was inserted into owning global list");
    Check(alphaFrames==NULL,"Invalid frame was inserted into alpha list");
    Check(file.GetfTell()==expectedEnd,"Parent continued reading after failed effect");
    std::printf("PASS actual DxFrame %s case %d: %s; no GPU device\n",beta?"BETA":"normal",which,which==EmptyFrame?"valid empty input accepted":"malformed effect rejected and parent stopped");
}

int main(int argc,char** argv)
{
    try
    {
        Check(argc==2,"Usage: scratch-file-prefix");
        for(unsigned beta=0;beta<2;++beta)
            for(unsigned which=0;which<5;++which)
            {
                char suffix[32];sprintf_s(suffix,"-%u-%u.fixture",beta,which);
                RunCase(std::string(argv[1])+suffix,beta!=0,static_cast<FrameCase>(which));
            }
        std::puts("PASS: actual Engine DxFrame entry points reject malformed world material records in both effect lists and recursive sibling/child frames; valid empty frames still load. No app, client, server or GPU initialization used.");
        return 0;
    }
    catch(const std::exception& error) {std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}
}
