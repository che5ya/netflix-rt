using System;
using System.Globalization;

namespace NetflixRT.Poc
{
    public static class SafeDiagnostic
    {
        // No string, Exception, URI, response body or license object is accepted.
        public static string Format(PlaybackSession session)
        {
            if (session == null) throw new ArgumentNullException("session");
            string code = session.ErrorCode.HasValue
                ? "0x" + unchecked((uint)session.ErrorCode.Value).ToString("X8", CultureInfo.InvariantCulture)
                : "none";
            return "stage=" + session.Stage + ";failure=" + session.Failure + ";hresult=" + code;
        }
    }
}
