#pragma once
#include <string>
#include <iosfwd>
bool VerifyClientRccEngineConsumers(const std::string& runtimeRoot,
    const std::string& packedRoot,bool packed,std::ostream& json);
