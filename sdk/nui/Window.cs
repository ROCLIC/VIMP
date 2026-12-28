// ROCLIC
using System;
using System.Drawing;
using System.IO;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

sealed class ResourceWindow : Form {
    readonly WebView2 view = new WebView2();
    readonly string page;
    readonly string root;
    readonly Timer startup = new Timer { Interval = 20000 };
    int result = 3;
    bool stopping;
    ulong navigation;

    ResourceWindow(string url, string prefix, bool hidden) {
        page = url;
        root = prefix;
        Text = "VIMP - Loading";
        ClientSize = new Size(1024, 720);
        MinimumSize = new Size(360, 320);
        StartPosition = FormStartPosition.CenterScreen;
        if (hidden) {
            ShowInTaskbar = false;
            Opacity = 0;
        }
        view.Dock = DockStyle.Fill;
        Controls.Add(view);
        startup.Tick += delegate { Stop(4); };
        Shown += async delegate {
            startup.Start();
            // Only the parent holds the write end. A closed pipe retires this window.
            Task<int> lifetime = Task.Run(() => Console.In.Read());
            WatchParent(lifetime);
            try {
                await InitializeView();
            } catch (Exception) {
                Stop(3);
            }
        };
    }

    async void WatchParent(Task<int> lifetime) {
        try { await lifetime; }
        catch (IOException) { }
        Stop(0);
    }

    void Stop(int code) {
        if (stopping || IsDisposed) return;
        stopping = true;
        result = code;
        BeginInvoke(new Action(Close));
    }

    protected override void OnFormClosing(FormClosingEventArgs e) {
        if (!stopping && e.CloseReason == CloseReason.UserClosing) result = 0;
        stopping = true;
        startup.Stop();
        base.OnFormClosing(e);
    }

    protected override void Dispose(bool disposing) {
        if (disposing) startup.Dispose();
        base.Dispose(disposing);
    }

    // ROCLIC
    async Task InitializeView() {
        string profile = Path.GetFullPath("profile");
        var env = await CoreWebView2Environment.CreateAsync(null, profile);
        if (stopping) return;
        if (!String.Equals(env.UserDataFolder.TrimEnd('\\'), profile, StringComparison.OrdinalIgnoreCase))
            throw new InvalidOperationException();
        var options = env.CreateCoreWebView2ControllerOptions();
        options.IsInPrivateModeEnabled = true;
        await view.EnsureCoreWebView2Async(env, options);
        if (stopping) return;
        var core = view.CoreWebView2;
        if (!core.Profile.IsInPrivateModeEnabled) throw new InvalidOperationException();
        core.Profile.IsGeneralAutofillEnabled = false;
        core.Profile.IsPasswordAutosaveEnabled = false;
        view.AllowExternalDrop = false;
        var settings = core.Settings;
        settings.AreDevToolsEnabled = false;
        settings.AreDefaultContextMenusEnabled = false;
        settings.AreDefaultScriptDialogsEnabled = false;
        settings.AreHostObjectsAllowed = false;
        settings.IsWebMessageEnabled = false;
        settings.IsStatusBarEnabled = false;
        settings.AreBrowserAcceleratorKeysEnabled = false;
        settings.IsSwipeNavigationEnabled = false;

        core.PermissionRequested += (sender, args) => args.State = CoreWebView2PermissionState.Deny;
        core.NewWindowRequested += (sender, args) => args.Handled = true;
        core.FrameNavigationStarting += (sender, args) => args.Cancel = true;
        core.DownloadStarting += (sender, args) => args.Cancel = true;
        core.LaunchingExternalUriScheme += (sender, args) => args.Cancel = true;
        core.ProcessFailed += delegate { Stop(5); };
        core.WindowCloseRequested += delegate { Stop(0); };
        core.NavigationStarting += (sender, args) => {
            if (args.IsRedirected || args.Uri != page) args.Cancel = true;
            else navigation = args.NavigationId;
        };
        core.AddWebResourceRequestedFilter("*", CoreWebView2WebResourceContext.All,
                                           CoreWebView2WebResourceRequestSourceKinds.All);
        core.WebResourceRequested += (sender, args) => {
            var request = args.Request;
            if (request.Method == "GET" && request.Uri.StartsWith(root, StringComparison.Ordinal)) return;
            if (request.Method == "POST" && request.Uri == root + "_vimp/exchange") return;
            args.Response = env.CreateWebResourceResponse(null, 403, "Forbidden", "Cache-Control: no-store");
        };
        core.NavigationCompleted += (sender, args) => {
            if (args.NavigationId != navigation || stopping) return;
            if (!args.IsSuccess || args.HttpStatusCode != 200 || core.Source != page) {
                Stop(6);
                return;
            }
            startup.Stop();
            result = 0;
            Text = "VIMP";
            view.Focus();
        };
        core.Navigate(page);
    }

    [STAThread]
    static int Main(string[] args) {
        if (args.Length > 1 || (args.Length == 1 && args[0] != "--hidden")) return 2;
        try {
            var input = new System.Text.StringBuilder();
            while (input.Length <= 512) {
                int character = Console.Read();
                if (character == -1) return 2;
                if (character == '\n') break;
                input.Append((char)character);
            }
            string url = input.ToString();
            Match match = Regex.Match(url,
                @"\A(http://127\.0\.0\.1:[1-9][0-9]{0,4}/[a-f0-9]{40}/)[A-Za-z0-9_./-]+\.html\z");
            Uri uri;
            if (!match.Success || url.Length > 512 ||
                !Uri.TryCreate(url, UriKind.Absolute, out uri) || uri.AbsoluteUri != url) return 2;
            Application.EnableVisualStyles();
            Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
            using (var window = new ResourceWindow(url, match.Groups[1].Value, args.Length == 1)) {
                Application.Run(window);
                return window.result;
            }
        } catch (Exception) {
            return 3;
        }
    }
}
// ROCLIC
