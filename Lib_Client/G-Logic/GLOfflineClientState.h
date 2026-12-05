#pragma once
#include <windows.h>

// Client request correlation. Only an explicit, timely matching acknowledgement
// can schedule the local transition out of the game stage.
class GLOfflineClientState
{
public:
    GLOfflineClientState() : m_sequence(0), m_request(0), m_mode(0),
        m_character(0), m_deadline(0), m_ready(false) {}

    bool Begin(DWORD mode, DWORD character, ULONGLONG now)
    {
        if (Pending() || m_ready || !character || mode < 1 || mode > 2)
            return false;
        if (++m_sequence == 0)
            ++m_sequence;
        m_request = m_sequence;
        m_mode = mode;
        m_character = character;
        m_deadline = now + 15000;
        return true;
    }

    bool Complete(DWORD request, DWORD mode, DWORD character, bool success, ULONGLONG now)
    {
        if (!Pending() || request != m_request || mode != m_mode ||
            character != m_character || Expired(now))
            return false;
        m_request = 0;
        m_ready = success;
        return true;
    }

    bool Pending() const { return m_request != 0; }
    bool Expired(ULONGLONG now) const { return Pending() && now >= m_deadline; }
    DWORD Request() const { return m_request; }
    DWORD Mode() const { return m_mode; }

    bool TakeReady()
    {
        const bool ready = m_ready;
        if (ready)
            Reset();
        return ready;
    }

    void Reset()
    {
        m_request = 0;
        m_mode = 0;
        m_character = 0;
        m_deadline = 0;
        m_ready = false;
    }

private:
    DWORD m_sequence, m_request, m_mode, m_character;
    ULONGLONG m_deadline;
    bool m_ready;
};
