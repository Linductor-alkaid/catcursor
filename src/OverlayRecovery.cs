using System;

// TickCount can be negative and can wrap through zero. Only compare elapsed
// times, and keep "no deadline" distinct from every possible tick value.
internal sealed class OverlayRecovery
{
    int? wakeAt, retryAt;
    int delay=1000;
    bool fresh;

    public void ScheduleWake(int now)
    {
        wakeAt=unchecked(now+800);
        ResetRetries();
    }

    public bool TakeWake(int now)
    {
        if(!wakeAt.HasValue || unchecked(now-wakeAt.Value)<0)return false;
        wakeAt=null;
        return true;
    }

    public void ResetRetries()
    {
        retryAt=null;
        delay=1000;
        fresh=false;
    }

    public void Heartbeat(){fresh=true;}

    public bool NeedsLayout(int now,bool mismatch)
    {
        if(!mismatch){ResetRetries();return false;}
        if(!fresh || (retryAt.HasValue && unchecked(now-retryAt.Value)<0))return false;
        fresh=false;
        retryAt=unchecked(now+delay);
        delay=Math.Min(8000,delay*2);
        return true;
    }
}
