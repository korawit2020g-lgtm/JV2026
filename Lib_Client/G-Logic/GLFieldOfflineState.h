#pragma once
#include <windows.h>
#include <map>

// Field process only. The game thread confirms trusted Agent acknowledgements.
// Socket-close workers read this guarded identity record without touching actors.
namespace GLFieldOfflineState
{
    struct State
    {
        DWORD gaea, client, user, character, request;
        BYTE mode;
        bool disconnected;
        State() : gaea(0), client(0), user(0), character(0), request(0),
            mode(0), disconnected(false) {}
    };

    class Registry
    {
    public:
        Registry() { InitializeCriticalSection(&m_lock); }
        ~Registry() { DeleteCriticalSection(&m_lock); }

        bool Confirm(const State& state)
        {
            if (!state.user || !state.character || !state.request || state.mode < 1 || state.mode > 2)
                return false;
            Guard guard(m_lock);
            const auto found = m_states.find(state.gaea);
            if (found != m_states.end() && (!SameIdentity(found->second, state) ||
                found->second.request != state.request || found->second.disconnected))
                return false;
            for (const auto& item : m_states)
                if (item.first != state.gaea && (item.second.user == state.user || item.second.client == state.client))
                    return false;
            m_states[state.gaea] = state;
            return true;
        }

        bool Retain(DWORD gaea, DWORD client, DWORD user, DWORD character)
        {
            Guard guard(m_lock);
            const auto found = m_states.find(gaea);
            if (found == m_states.end() || found->second.client != client ||
                found->second.user != user || found->second.character != character)
                return false;
            found->second.disconnected = true;
            return true;
        }

        bool Get(DWORD gaea, State& state)
        {
            Guard guard(m_lock);
            const auto found = m_states.find(gaea);
            if (found == m_states.end())
                return false;
            state = found->second;
            return true;
        }

        void Clear(DWORD gaea, DWORD user, DWORD character, DWORD request)
        {
            Guard guard(m_lock);
            const auto found = m_states.find(gaea);
            if (found != m_states.end() && found->second.user == user &&
                found->second.character == character && (!request || found->second.request == request))
                m_states.erase(found);
        }

        void Reset()
        {
            Guard guard(m_lock);
            m_states.clear();
        }

    private:
        class Guard
        {
        public:
            explicit Guard(CRITICAL_SECTION& lock) : m_lock(lock) { EnterCriticalSection(&m_lock); }
            ~Guard() { LeaveCriticalSection(&m_lock); }
        private:
            CRITICAL_SECTION& m_lock;
        };

        static bool SameIdentity(const State& a, const State& b)
        {
            return a.gaea == b.gaea && a.client == b.client &&
                a.user == b.user && a.character == b.character;
        }

        Registry(const Registry&) = delete;
        Registry& operator=(const Registry&) = delete;
        CRITICAL_SECTION m_lock;
        std::map<DWORD, State> m_states;
    };

    inline Registry& GetRegistry()
    {
        static Registry registry;
        return registry;
    }
}
