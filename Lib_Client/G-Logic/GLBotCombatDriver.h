#pragma once
#include <vector>
class GLChar;
struct GLAutoPilotConfig;
namespace GLBotCombatDriver
{
    // Uses normal authoritative navigation/action/skill validation. Never
    // changes HP, kill totals or event scores directly.
    bool Tick(GLChar* actor, const GLAutoPilotConfig& config,
        D3DXVECTOR3& anchor, bool pvp, float elapsed);

    // Filtered combat tick for Auto-Quest: targets only mobs whose NativeID dwID is in
    // allowedMobIDs. Returns true if a valid target was found/engaged, false if none in range.
    bool TickWithTargetFilter(GLChar* actor, const GLAutoPilotConfig& config,
        D3DXVECTOR3& anchor, float elapsed, const std::vector<DWORD>& allowedMobIDs);

    void Forget(DWORD gaeaID);
}
