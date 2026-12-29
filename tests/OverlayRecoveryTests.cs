using System;

static class OverlayRecoveryTests
{
    static void Check(bool ok,string message)
    {
        if(!ok)throw new Exception(message);
    }

    static void TestRetries(int now)
    {
        var recovery=new OverlayRecovery();
        Check(!recovery.NeedsLayout(now,true),"no page report");
        recovery.Heartbeat();
        Check(recovery.NeedsLayout(now,true),"first mismatch");
        foreach(int delay in new[]{1000,2000,4000,8000,8000}){
            int next=unchecked(now+delay);
            recovery.Heartbeat();
            Check(!recovery.NeedsLayout(unchecked(next-1),true),"early retry at "+delay);
            Check(recovery.NeedsLayout(next,true),"missed retry at "+delay);
            now=next;
        }
        now=unchecked(now+9000);
        Check(!recovery.NeedsLayout(now,true),"reused stale heartbeat");
        recovery.Heartbeat();
        Check(recovery.NeedsLayout(now,true),"fresh heartbeat after stall");
        recovery.Heartbeat();
        Check(!recovery.NeedsLayout(now,false),"matching report");
        recovery.Heartbeat();
        Check(recovery.NeedsLayout(now,true),"matching report must reset delay");
        recovery.Heartbeat();
        recovery.ResetRetries();
        Check(!recovery.NeedsLayout(now,true),"stale report after display change");
        recovery.Heartbeat();
        Check(recovery.NeedsLayout(now,true),"new display must reset delay");
    }

    static void Main()
    {
        TestRetries(0);
        TestRetries(-1700000000);
        TestRetries(int.MaxValue-500);
        TestRetries(-1000);
        var recovery=new OverlayRecovery();
        recovery.ScheduleWake(-900);
        recovery.ScheduleWake(-800);
        Check(!recovery.TakeWake(-1),"wake before display settles");
        Check(recovery.TakeWake(0),"zero is a valid wake deadline");
        Check(!recovery.TakeWake(1),"wake consumed twice");
        recovery.ScheduleWake(int.MaxValue-100);
        recovery.ResetRetries();
        Check(recovery.TakeWake(int.MinValue+2000),"delayed wake after wrap");
        Console.WriteLine("Overlay recovery tests passed");
    }
}
