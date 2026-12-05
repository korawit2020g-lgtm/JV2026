#pragma once
#include <string>
class GLChar;
namespace GLServerBotEvents
{
    bool Join(GLChar* actor, const char* eventName, std::string& error);
}
