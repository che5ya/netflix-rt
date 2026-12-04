using System;
using NetflixRT.Poc;

internal static class Program
{
    private static int passed;
    private static int failed;

    private static void Check(bool condition)
    {
        if (!condition) throw new Exception("Assertion failed");
    }

    private static void Test(string name, Action action)
    {
        try { action(); passed++; Console.WriteLine("PASS " + name); }
        catch { failed++; Console.WriteLine("FAIL " + name); }
    }

    private static int Main()
    {
        Test("clear playback lifecycle", delegate {
            var s = new PlaybackSession(); long id = s.Begin(false);
            Check(s.MediaOpened(id)); Check(s.Playing(id)); Check(s.Pause(id));
            Check(s.Playing(id)); Check(s.End(id)); Check(s.Stage == PlaybackStage.Completed);
        });
        Test("protected playback requires license observation", delegate {
            var s = new PlaybackSession(); long id = s.Begin(true);
            Check(!s.MediaOpened(id)); Check(!s.Playing(id));
            Check(s.AwaitLicense(id)); Check(!s.MediaOpened(id));
            Check(s.LicenseAcquired(id)); Check(s.MediaOpened(id)); Check(s.Playing(id));
        });
        Test("license denial is terminal", delegate {
            var s = new PlaybackSession(); long id = s.Begin(true); s.AwaitLicense(id);
            Check(s.Fail(id, PlaybackFailure.LicenseDenied, unchecked((int)0x80004005)));
            Check(!s.LicenseAcquired(id)); Check(!s.MediaOpened(id)); Check(!s.Playing(id));
        });
        Test("stale callbacks cannot revive cancelled attempt", delegate {
            var s = new PlaybackSession(); long old = s.Begin(true); s.Cancel(old);
            long id = s.Begin(false);
            Check(!s.MediaOpened(old)); Check(!s.Fail(old, PlaybackFailure.Media, null));
            Check(s.Stage == PlaybackStage.Opening); Check(s.MediaOpened(id));
        });
        Test("out of order playback events are rejected", delegate {
            var s = new PlaybackSession(); long id = s.Begin(false);
            Check(!s.Playing(id)); Check(!s.Pause(id)); Check(!s.End(id));
            Check(!s.LicenseAcquired(id)); Check(!s.AwaitLicense(id));
        });
        Test("duplicate events do not advance state", delegate {
            var s = new PlaybackSession(); long id = s.Begin(false);
            Check(s.MediaOpened(id)); Check(!s.MediaOpened(id));
            Check(s.Playing(id)); Check(!s.Playing(id));
        });
        Test("missing SDK is blocked, not simulated success", delegate {
            var s = new PlaybackSession(); long id = s.Begin(true);
            s.Fail(id, PlaybackFailure.MissingSdk, null);
            Check(s.Stage == PlaybackStage.Blocked); Check(!s.MediaOpened(id));
        });
        Test("retry clears earlier diagnostics and license observation", delegate {
            var s = new PlaybackSession(); long id = s.Begin(true);
            s.AwaitLicense(id); s.LicenseAcquired(id); s.Fail(id, PlaybackFailure.Network, -1);
            id = s.Begin(true);
            Check(s.Failure == PlaybackFailure.None); Check(!s.ErrorCode.HasValue); Check(!s.MediaOpened(id));
        });
        Test("concurrent begin fails without changing active attempt", delegate {
            var s = new PlaybackSession(); long id = s.Begin(false); bool rejected = false;
            try { s.Begin(true); } catch (InvalidOperationException) { rejected = true; }
            Check(rejected); Check(s.MediaOpened(id));
        });
        Test("idle and future attempt events are rejected", delegate {
            var s = new PlaybackSession(); Check(!s.Cancel(0)); Check(!s.MediaOpened(0));
            long id = s.Begin(false); Check(!s.MediaOpened(id + 1)); Check(!s.Cancel(id + 1));
        });
        Test("unknown failure categories are rejected", delegate {
            var s = new PlaybackSession(); long id = s.Begin(false); int rejected = 0;
            foreach (var reason in new[] { PlaybackFailure.None, (PlaybackFailure)999 })
            { try { s.Fail(id, reason, null); } catch (ArgumentOutOfRangeException) { rejected++; } }
            Check(rejected == 2); Check(s.Stage == PlaybackStage.Opening);
        });
        Test("diagnostic output contains only stage category and HRESULT", delegate {
            var s = new PlaybackSession(); long id = s.Begin(false);
            s.Fail(id, PlaybackFailure.Media, unchecked((int)0xC00D36C4));
            Check(SafeDiagnostic.Format(s) == "stage=Failed;failure=Media;hresult=0xC00D36C4");
        });
        Test("diagnostics without HRESULT are explicit", delegate {
            var s = new PlaybackSession(); Check(SafeDiagnostic.Format(s) == "stage=Idle;failure=None;hresult=none");
        });
        Test("all terminal stages reject callbacks", delegate {
            foreach (var mode in new[] { 0, 1, 2, 3 })
            {
                var s = new PlaybackSession(); long id = s.Begin(false);
                if (mode == 0) s.Cancel(id);
                if (mode == 1) s.Fail(id, PlaybackFailure.Media, null);
                if (mode == 2) s.Fail(id, PlaybackFailure.MissingSdk, null);
                if (mode == 3) { s.MediaOpened(id); s.Playing(id); s.End(id); }
                Check(!s.Cancel(id)); Check(!s.Fail(id, PlaybackFailure.Network, null));
                Check(!s.MediaOpened(id)); Check(!s.Playing(id));
            }
        });
        Console.WriteLine("HOST_TESTED: " + passed + " passed, " + failed + " failed. No WinRT or DRM exercised.");
        return failed == 0 ? 0 : 1;
    }
}
