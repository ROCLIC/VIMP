// ROCLIC
using System;
using System.IO;
using System.Windows.Forms;
using CefSharp;
using CefSharp.WinForms;
using Microsoft.Web.WebView2.WinForms;
using Microsoft.Web.WebView2.Core;

static class Host {
    [STAThread]
    static int Main(string[] args) {
        if (args.Length != 3 || (args[0] != "cef" && args[0] != "webview")) return 2;
        var url = new Uri(args[1]);
        if (url.Scheme != "http" || url.Host != "127.0.0.1") return 2;
        Application.EnableVisualStyles();
        Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
        try {
            using (var form = new Form()) {
                form.ShowInTaskbar = false;
                form.Opacity = 0;
                form.ClientSize = new System.Drawing.Size(960, 540);
                if (args[0] == "cef") {
                    var settings = new CefSettings();
                    settings.RootCachePath = args[2];
                    settings.CachePath = Path.Combine(args[2], "cache");
                    settings.LogFile = Path.Combine(args[2], "cef.log");
                    if (!Cef.Initialize(settings)) return 3;
                    var view = new ChromiumWebBrowser(url.AbsoluteUri);
                    view.Dock = DockStyle.Fill;
                    form.Controls.Add(view);
                } else {
                    // ROCLIC
                    var view = new WebView2();
                    view.Dock = DockStyle.Fill;
                    form.Controls.Add(view);
                    form.Shown += async delegate {
                        var env = await CoreWebView2Environment.CreateAsync(null, args[2]);
                        await view.EnsureCoreWebView2Async(env);
                        view.CoreWebView2.Navigate(url.AbsoluteUri);
                    };
                }
                var timer = new Timer { Interval = 50 };
                timer.Tick += delegate {
                    if (File.Exists(Path.Combine(args[2], "finished"))) form.Close();
                };
                timer.Start();
                Application.Run(form);
                timer.Dispose();
            }
            if (args[0] == "cef") Cef.Shutdown();
            return 0;
        } catch (Exception error) {
            Console.Error.WriteLine(error.ToString());
            return 1;
        }
    }
}
// ROCLIC
