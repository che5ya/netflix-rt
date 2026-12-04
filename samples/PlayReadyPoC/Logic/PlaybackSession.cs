using System;

namespace NetflixRT.Poc
{
    public enum PlaybackStage
    {
        Idle, Opening, AcquiringLicense, Ready, Playing, Paused,
        Completed, Failed, Cancelled, Blocked
    }

    public enum PlaybackFailure
    {
        None, Network, Tls, Media, LicenseDenied, DrmInitialization,
        UnsupportedFormat, MissingSdk, Unexpected
    }

    // UI-thread owned. This records observations, never certifies physical playback.
    public sealed class PlaybackSession
    {
        private long generation;
        private bool protectedContent;
        private bool licenseObserved;

        public PlaybackStage Stage { get; private set; }
        public PlaybackFailure Failure { get; private set; }
        public int? ErrorCode { get; private set; }

        public long Begin(bool isProtected)
        {
            if (!IsTerminal() && Stage != PlaybackStage.Idle)
                throw new InvalidOperationException("An attempt is already active.");
            checked { generation++; }
            protectedContent = isProtected;
            licenseObserved = false;
            Failure = PlaybackFailure.None;
            ErrorCode = null;
            Stage = PlaybackStage.Opening;
            return generation;
        }

        public bool AwaitLicense(long attempt)
        {
            if (!Current(attempt) || !protectedContent || Stage != PlaybackStage.Opening)
                return false;
            Stage = PlaybackStage.AcquiringLicense;
            return true;
        }

        public bool LicenseAcquired(long attempt)
        {
            if (!Current(attempt) || Stage != PlaybackStage.AcquiringLicense) return false;
            licenseObserved = true;
            Stage = PlaybackStage.Opening;
            return true;
        }

        public bool MediaOpened(long attempt)
        {
            if (!Current(attempt) || Stage != PlaybackStage.Opening ||
                (protectedContent && !licenseObserved)) return false;
            Stage = PlaybackStage.Ready;
            return true;
        }

        public bool Playing(long attempt)
        {
            if (!Current(attempt) || (Stage != PlaybackStage.Ready && Stage != PlaybackStage.Paused))
                return false;
            Stage = PlaybackStage.Playing;
            return true;
        }

        public bool Pause(long attempt)
        {
            if (!Current(attempt) || Stage != PlaybackStage.Playing) return false;
            Stage = PlaybackStage.Paused;
            return true;
        }

        public bool End(long attempt)
        {
            if (!Current(attempt) || (Stage != PlaybackStage.Playing && Stage != PlaybackStage.Paused))
                return false;
            Stage = PlaybackStage.Completed;
            return true;
        }

        public bool Fail(long attempt, PlaybackFailure failure, int? errorCode)
        {
            if (!Current(attempt)) return false;
            if (failure == PlaybackFailure.None || !Enum.IsDefined(typeof(PlaybackFailure), failure))
                throw new ArgumentOutOfRangeException("failure");
            Failure = failure;
            ErrorCode = errorCode;
            Stage = failure == PlaybackFailure.MissingSdk ? PlaybackStage.Blocked : PlaybackStage.Failed;
            return true;
        }

        public bool Cancel(long attempt)
        {
            if (!Current(attempt)) return false;
            Stage = PlaybackStage.Cancelled;
            return true;
        }

        private bool Current(long attempt)
        {
            return generation != 0 && attempt == generation && Stage != PlaybackStage.Idle && !IsTerminal();
        }

        private bool IsTerminal()
        {
            return Stage == PlaybackStage.Completed || Stage == PlaybackStage.Failed ||
                Stage == PlaybackStage.Cancelled || Stage == PlaybackStage.Blocked;
        }
    }
}
