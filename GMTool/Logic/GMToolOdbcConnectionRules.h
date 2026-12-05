#pragma once
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>

// Pure connection policy shared by the config dialog and the ODBC connector.
// Do not log the generated connection string: it contains SQL credentials.
namespace GMToolOdbcConnectionRules
{
    inline bool ParsePort(const char* text,int& value)
    {
        if (!text || !*text) return false;
        unsigned int port=0;
        for (const char* p=text;*p;++p)
        {
            if (*p<'0' || *p>'9') return false;
            port=port*10+static_cast<unsigned int>(*p-'0');
            if (port>65535) return false;
        }
        value=static_cast<int>(port);
        return true;
    }

    inline const char* ChooseDriver(const std::vector<std::string>& installed)
    {
        // Prefer the original driver. Only select an actually installed x64
        // driver; do not silently alter TLS/certificate connection attributes.
        static const char* preferred[]={"SQL Server Native Client 11.0",
            "ODBC Driver 17 for SQL Server","ODBC Driver 13 for SQL Server",
            "ODBC Driver 11 for SQL Server","SQL Server","ODBC Driver 18 for SQL Server"};
        for (size_t i=0;i<sizeof(preferred)/sizeof(preferred[0]);++i)
            for (size_t j=0;j<installed.size();++j)
                if (_stricmp(preferred[i],installed[j].c_str())==0) return preferred[i];
        return NULL;
    }

    inline void AppendValue(std::vector<char>& output,const char* value)
    {
        output.push_back('{');
        for (const char* p=value;*p;++p)
        {
            output.push_back(*p);
            if (*p=='}') output.push_back('}');
        }
        output.push_back('}');
        output.push_back(';');
    }
    inline void AppendAttribute(std::vector<char>& output,const char* name,const char* value)
    {
        output.insert(output.end(),name,name+strlen(name));
        AppendValue(output,value);
    }

    inline bool Build(const char* driver,const char* server,const char* database,
        const char* user,const char* password,int port,std::vector<char>& output)
    {
        if (!output.empty() || !driver || !*driver || !server || !*server ||
            !database || !*database || !user || !password || port<0 || port>65535)
            return false;
        std::string endpoint(server);
        if (port)
        {
            // A configured TCP port is authoritative. Zero keeps instance,
            // explicit endpoint or named-pipe resolution from the Server box.
            if (_strnicmp(server,"np:",3)==0 || _strnicmp(server,"lpc:",4)==0) return false;
            const size_t comma=endpoint.find(',');
            if (comma!=std::string::npos)
            {
                int explicitPort=0;
                if (comma==0 || !ParsePort(endpoint.c_str()+comma+1,explicitPort) || !explicitPort)
                    return false;
                endpoint.erase(comma);
            }
            char number[16]={0};
            sprintf_s(number,sizeof(number),",%d",port);
            endpoint+=number;
            if (_strnicmp(endpoint.c_str(),"tcp:",4)!=0) endpoint="tcp:"+endpoint;
        }
        const size_t bytes=strlen(driver)+endpoint.size()+strlen(database)+strlen(user)+strlen(password);
        if (bytes>16000) return false;
        output.reserve(bytes*2+128);
        AppendAttribute(output,"DRIVER=",driver);
        AppendAttribute(output,"SERVER=",endpoint.c_str());
        AppendAttribute(output,"DATABASE=",database);
        AppendAttribute(output,"UID=",user);
        AppendAttribute(output,"PWD=",password);
        output.push_back('\0');
        return output.size()<=32767;
    }
}
