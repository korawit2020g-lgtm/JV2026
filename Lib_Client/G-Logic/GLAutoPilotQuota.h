#pragma once
#include <windows.h>
#include "./GLAutoPilotClock.h"
#include <string>
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <algorithm>

// One exclusive account lease across Field processes sharing this runtime Data.
// A prepaid one-second slice survives disconnect/process failure; unused slices
// are never refunded, so reconnecting cannot reset or enlarge the daily budget.
namespace GLAutoBotQuota
{
    static const uint64_t DailyMilliseconds=8ULL*60*60*1000;
    inline uint64_t UtcMilliseconds()
    {
        FILETIME ft;GetSystemTimeAsFileTime(&ft);ULARGE_INTEGER value;
        value.LowPart=ft.dwLowDateTime;value.HighPart=ft.dwHighDateTime;
        return value.QuadPart/10000ULL-11644473600000ULL;
    }
    inline DWORD BangkokDay(uint64_t utcMilliseconds)
    { return static_cast<DWORD>((utcMilliseconds+7ULL*60*60*1000)/(24ULL*60*60*1000)); }
    enum Result { Ready, Exhausted, Busy, IoFailure, InvalidAccount };
#pragma pack(push,1)
    struct Record {DWORD magic,version,account,day;uint64_t used;DWORD checksum,reserved;};
#pragma pack(pop)
    inline DWORD Checksum(const Record& value)
    {
        const BYTE* bytes=reinterpret_cast<const BYTE*>(&value);DWORD hash=2166136261U;
        for(size_t i=0;i<offsetof(Record,checksum);++i){hash^=bytes[i];hash*=16777619U;}return hash;
    }
    class Account
    {
        HANDLE m_lease;
        std::string m_file;
        Record m_record;
        DWORD m_credit;
        Result m_result;
        bool Save()
        {
            Record copy=m_record;copy.checksum=Checksum(copy);
            char suffix[80];sprintf_s(suffix,".tmp.%lu.%llu",GetCurrentProcessId(),GLAutoBotClock::Milliseconds());
            const std::string temporary=m_file+suffix;
            HANDLE output=CreateFileA(temporary.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            if(output==INVALID_HANDLE_VALUE)return false;
            DWORD wrote=0;bool ok=WriteFile(output,&copy,sizeof(copy),&wrote,NULL)&&wrote==sizeof(copy)&&FlushFileBuffers(output);
            CloseHandle(output);
            if(ok)ok=MoveFileExA(temporary.c_str(),m_file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
            if(!ok)DeleteFileA(temporary.c_str());return ok;
        }
        bool Refresh(DWORD day)
        {
            if(day<m_record.day)return false; // clock rollback must not grant a second day
            if(day!=m_record.day){m_record.day=day;m_record.used=0;m_credit=0;}
            return true;
        }
        Account(const Account&);Account& operator=(const Account&);
    public:
        Account():m_lease(INVALID_HANDLE_VALUE),m_record(),m_credit(0),m_result(InvalidAccount){}
        ~Account(){Close();}
        void Close(){if(m_lease!=INVALID_HANDLE_VALUE)CloseHandle(m_lease);m_lease=INVALID_HANDLE_VALUE;m_credit=0;}
        Result Open(const std::string& runtimeRoot,DWORD account,DWORD day=BangkokDay(UtcMilliseconds()))
        {
            Close();m_result=InvalidAccount;if(!account)return m_result;
            std::string root=runtimeRoot;if(!root.empty()&&root.back()!='\\'&&root.back()!='/')root+='\\';
            const std::string data=root+"Data",directory=data+"\\AutoBotQuota";
            if(!CreateDirectoryA(data.c_str(),NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return m_result=IoFailure;
            if(!CreateDirectoryA(directory.c_str(),NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return m_result=IoFailure;
            char name[64];sprintf_s(name,"\\account-%lu",account);m_file=directory+name;
            const std::string lock=m_file+".lock";m_file+=".usage";
            m_lease=CreateFileA(lock.c_str(),GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
            if(m_lease==INVALID_HANDLE_VALUE)return m_result=GetLastError()==ERROR_SHARING_VIOLATION?Busy:IoFailure;
            m_record=Record();m_record.magic=0x51425041;m_record.version=1;m_record.account=account;m_record.day=day;
            HANDLE input=CreateFileA(m_file.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
            if(input!=INVALID_HANDLE_VALUE)
            {
                Record stored;DWORD got=0;LARGE_INTEGER size;bool ok=GetFileSizeEx(input,&size)&&size.QuadPart==sizeof(stored)&&ReadFile(input,&stored,sizeof(stored),&got,NULL)&&got==sizeof(stored);
                CloseHandle(input);
                if(!ok||stored.magic!=m_record.magic||stored.version!=1||stored.account!=account||stored.reserved||stored.used>DailyMilliseconds||stored.checksum!=Checksum(stored)||stored.day>day)
                {Close();return m_result=IoFailure;}
                m_record=stored;
            }
            else if(GetLastError()!=ERROR_FILE_NOT_FOUND){Close();return m_result=IoFailure;}
            if(!Refresh(day)){Close();return m_result=IoFailure;}
            m_result=m_record.used<DailyMilliseconds?Ready:Exhausted;return m_result;
        }
        Result Spend(DWORD elapsed,DWORD day=BangkokDay(UtcMilliseconds()))
        {
            if(m_lease==INVALID_HANDLE_VALUE)return m_result;
            if(!Refresh(day))return m_result=IoFailure;
            if(m_record.used==DailyMilliseconds&&!m_credit)return m_result=Exhausted;
            // The caller supplies monotonic server elapsed time, capped at 5s.
            elapsed=(std::min)(elapsed,DWORD(5000));
            if(m_credit<elapsed)
            {
                uint64_t needed=elapsed-m_credit;
                uint64_t reserve=((needed+999)/1000)*1000;
                reserve=(std::min)(reserve,DailyMilliseconds-m_record.used);
                if(reserve){m_record.used+=reserve;if(!Save())return m_result=IoFailure;m_credit+=static_cast<DWORD>(reserve);}
            }
            if(m_credit<elapsed){m_credit=0;return m_result=Exhausted;}
            m_credit-=elapsed;return m_result=Ready;
        }
        DWORD RemainingSeconds()const
        {return static_cast<DWORD>((DailyMilliseconds-m_record.used+m_credit)/1000);}
        DWORD Day()const{return m_record.day;}
        bool IsOpen()const{return m_lease!=INVALID_HANDLE_VALUE;}
    };
}
