#pragma once
#include <cmath>
#include <float.h>
#include <time.h>
#include <vector>

// Adapted from srcgs FeatureSet1/BossState.h, BossCountdown.h and BossLand.inc.
// Keep Juver's native packet layout and schedule ownership unchanged.
namespace JuverBossView
{
    enum Status { Alive, Countdown, AwaitingServer, Conditional, Unknown };
    const float ConditionalTimer=-1.f;
    const float UnknownTimer=-2.f;
    inline bool ActuallyAlive(bool scheduled,bool instanceMatches,unsigned long hp)
    { return scheduled && instanceMatches && hp>0; }
    inline Status State(bool alive,double remaining)
    {
        if (alive) return Alive;
        if (!_finite(remaining) || remaining<ConditionalTimer) return Unknown;
        if (remaining==ConditionalTimer) return Conditional;
        return remaining>0?Countdown:AwaitingServer;
    }
    inline double Advance(double remaining,float elapsed)
    {
        if (!_finite(remaining)) return UnknownTimer;
        if (remaining<=0 || !_finite(elapsed) || elapsed<=0) return remaining;
        return remaining>elapsed?remaining-elapsed:0;
    }
    template<class Schedule>
    Schedule* Selected(const std::vector<Schedule*>& points,unsigned long selected)
    {
        if (selected<points.size() && points[selected]) return points[selected];
        for (size_t i=0;i<points.size();++i) if (points[i]) return points[i];
        return NULL;
    }
    // Calendar schedules store their last attempt, not a future respawn deadline.
    // Reading this helper never changes the schedule or consumes a spawn window.
    inline float CalendarRemaining(__time64_t now,__time64_t lastSpawn,
        int hour,int minute,const bool* weekdays)
    {
        if (!weekdays || hour<0 || hour>23 || minute<0 || minute>59) return UnknownTimer;
        tm local={0};
        if (_localtime64_s(&local,&now)!=0) return UnknownTimer;
        for (int offset=0;offset<=7;++offset)
        {
            tm candidate=local;
            candidate.tm_mday+=offset;candidate.tm_hour=hour;candidate.tm_min=minute;
            candidate.tm_sec=0;candidate.tm_isdst=-1;
            const __time64_t deadline=_mktime64(&candidate);
            if (deadline<0 || !weekdays[candidate.tm_wday] || deadline+60<=now) continue;
            if (lastSpawn>=deadline && lastSpawn<deadline+60) continue;
            return deadline>now?(float)(deadline-now):0.f;
        }
        return ConditionalTimer;
    }
}
