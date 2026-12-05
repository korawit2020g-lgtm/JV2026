#pragma once
class GLChar;
struct GLAutoPilotConfig;
namespace GLBotCombatDriver
{
    // Uses normal authoritative navigation/action/skill validation. Never
    // changes HP, kill totals or event scores directly.
    bool Tick(GLChar* actor, const GLAutoPilotConfig& config,
        D3DXVECTOR3& anchor, bool pvp, float elapsed);
    void Forget(DWORD gaeaID);
}
