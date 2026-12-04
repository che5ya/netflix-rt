using System;
using NetflixRT.Poc;
using Windows.ApplicationModel;
using Windows.Storage;
using Windows.Storage.Pickers;
using Windows.Storage.Streams;
using Windows.UI.Xaml;
using Windows.UI.Xaml.Controls;
using Windows.UI.Xaml.Media;
using Windows.UI.Xaml.Navigation;

namespace NetflixRT.Poc.Sample
{
    // SOURCE-ONLY: integrate into an installed Windows 8.1 Blank App template.
    // WinRT compilation and physical execution remain NOT_RUN.
    public sealed partial class MainPage : Page
    {
        private readonly PlaybackSession session = new PlaybackSession();
        private long attempt;
        private int pendingPickers;
        private MediaElement player;
        private IRandomAccessStream sourceStream;

        public MainPage() { InitializeComponent(); }

        private async void OpenClear_Click(object sender, RoutedEventArgs args)
        {
            if (pendingPickers != 0) return;
            StopAttempt();
            long current = session.Begin(false);
            attempt = current;
            pendingPickers++;
            OpenButton.IsEnabled = false;
            ShowStatus();
            IRandomAccessStream openedStream = null;
            try
            {
                var picker = new FileOpenPicker();
                picker.FileTypeFilter.Add(".mp4");
                picker.SuggestedStartLocation = PickerLocationId.VideosLibrary;
                StorageFile file = await picker.PickSingleFileAsync();
                if (attempt != current || session.Stage != PlaybackStage.Opening) return;
                if (file == null) { session.Cancel(current); return; }
                openedStream = await file.OpenAsync(FileAccessMode.Read);
                if (attempt != current || session.Stage != PlaybackStage.Opening) return;

                var element = new MediaElement();
                element.AutoPlay = false;
                element.AreTransportControlsEnabled = true;
                element.MediaOpened += delegate {
                    if (player != element || !session.MediaOpened(current)) return;
                    ShowStatus();
                };
                element.CurrentStateChanged += delegate {
                    if (player != element) return;
                    if (element.CurrentState == MediaElementState.Playing) session.Playing(current);
                    if (element.CurrentState == MediaElementState.Paused) session.Pause(current);
                    ShowStatus();
                };
                element.MediaEnded += delegate {
                    if (player != element) return;
                    session.End(current);
                    ReleaseMedia();
                    ShowStatus();
                };
                element.MediaFailed += delegate {
                    if (player != element) return;
                    // Do not log ExceptionRoutedEventArgs.ErrorMessage: it may contain a URL or path.
                    session.Fail(current, PlaybackFailure.Media, null);
                    ReleaseMedia();
                    ShowStatus();
                };
                player = element;
                sourceStream = openedStream;
                openedStream = null; // ownership passes to ReleaseMedia
                PlayerHost.Children.Add(element);
                element.SetSource(sourceStream, file.ContentType);
            }
            catch (Exception error)
            {
                if (attempt == current && session.Fail(current, PlaybackFailure.Media, error.HResult))
                    ReleaseMedia();
            }
            finally
            {
                if (openedStream != null) openedStream.Dispose();
                pendingPickers--;
                OpenButton.IsEnabled = pendingPickers == 0;
                ShowStatus();
            }
        }

        private void Stop_Click(object sender, RoutedEventArgs args) { StopAttempt(); ShowStatus(); }

        private void Protected_Click(object sender, RoutedEventArgs args)
        {
            StopAttempt();
            attempt = session.Begin(true);
            session.Fail(attempt, PlaybackFailure.MissingSdk, null);
            ShowStatus();
        }

        protected override void OnNavigatedTo(NavigationEventArgs args)
        {
            Application.Current.Suspending += OnSuspending;
            base.OnNavigatedTo(args);
        }

        private void OnSuspending(object sender, SuspendingEventArgs args)
        {
            StopAttempt();
        }

        protected override void OnNavigatedFrom(NavigationEventArgs args)
        {
            Application.Current.Suspending -= OnSuspending;
            StopAttempt();
            base.OnNavigatedFrom(args);
        }

        private void StopAttempt()
        {
            session.Cancel(attempt);
            ReleaseMedia();
        }

        private void ReleaseMedia()
        {
            var oldPlayer = player;
            player = null; // ignore late events before clearing source
            try
            {
                if (oldPlayer != null) oldPlayer.Source = null;
            }
            finally
            {
                PlayerHost.Children.Clear();
                if (sourceStream != null) { sourceStream.Dispose(); sourceStream = null; }
            }
        }

        private void ShowStatus() { StatusText.Text = SafeDiagnostic.Format(session); }
    }
}
