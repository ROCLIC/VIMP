// ROCLIC
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Reflection;

[assembly: AssemblyTitle("VIMP Launcher · Instalación")]
[assembly: AssemblyCompany("ROCLIC")]
[assembly: AssemblyProduct("VIMP")]
[assembly: AssemblyVersion("0.1.11.0")]
[assembly: AssemblyCopyright("© ROCLIC")]

namespace Vimp.Setup {
    sealed class Wizard : Form {
        readonly Installation app;
        readonly Label title, detail, path;
        readonly Button primary, secondary, remove;
        readonly ProgressBar progress;
        bool busy, ready, confirm, installed;

        Wizard(bool portable) {
            app = new Installation(portable);
            installed = app.Present;
            Text = "VIMP Launcher · ROCLIC";
            FormBorderStyle = FormBorderStyle.FixedSingle;
            StartPosition = FormStartPosition.CenterScreen;
            MaximizeBox = false;
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96, 96);
            ClientSize = new Size(644, 450);
            BackColor = Color.FromArgb(16, 16, 24);
            ForeColor = Color.White;
            DoubleBuffered = true;
            LabelAt("VIMP", 36, 19, 138, 58, 28, Color.White, true);
            LabelAt(Release.Preview ? "VISTA PREVIA   /   " + Release.Revision : "LAUNCHER    /    ALPHA " + Installation.Version,
                    170, 34, 315, 30, 11,
                    Color.FromArgb(95, 225, 213), true);
            LabelAt("ROCLIC", 527, 34, 100, 30, 11, Color.Silver, true);
            title = LabelAt("", 36, 109, 572, 49, 20, Color.White, true);
            detail = LabelAt("", 39, 167, 565, 94, 11, Color.FromArgb(218, 218, 232), false);
            path = LabelAt(app.Folder, 39, 262, 565, 69, 10, Color.FromArgb(174, 179, 204), false);
            path.AccessibleName = "Carpeta de instalación";
            progress = new ProgressBar { Left = 40, Top = 337, Width = 564, Height = 5,
                Visible = false, Style = ProgressBarStyle.Marquee, AccessibleName = "Progreso" };
            Controls.Add(progress);
            primary = ActionButton(423, 180, true);
            secondary = ActionButton(222, 180, false);
            remove = ActionButton(40, 162, false);
            primary.Click += delegate {
                if (confirm) Run("Desinstalando", app.Uninstall, false);
                else if (ready) Run("Verificando VIMP", delegate { app.Open(); return ""; }, true);
                else Run("Verificando e instalando", delegate { return app.Install(installed); }, false);
            };
            secondary.Click += delegate { if (confirm) Initial(); else Close(); };
            remove.Click += delegate {
                confirm = true;
                title.Text = "¿Desinstalar VIMP?";
                detail.Text = "Se retirarán los archivos originales de esta Alpha y su acceso directo. " +
                    "Se conservarán tus preferencias, los archivos modificados y las copias anteriores.";
                primary.Text = "Sí, desinstalar";
                secondary.Text = "Cancelar";
                remove.Visible = false;
                secondary.Focus();
            };
            FormClosing += (sender, e) => { e.Cancel = busy; };
            CancelButton = secondary;
            Initial();
        }

        void Initial() {
            confirm = ready = false;
            title.Text = installed ? "Gestiona tu instalación" : "Instala VIMP Launcher";
            detail.Text = installed ? "Repara el programa con una copia verificada de la Alpha. " +
                "Guardaremos la carpeta anterior junto a la nueva. Cierra VIMP antes de continuar." :
                "Incluye el launcher, el servidor y una partida de Roleplay de prueba. " +
                "La ventana necesita WebView2 Runtime. Instala solo si verificaste la descarga. " +
                "Esta Alpha aún no tiene firma de producción.";
            if (Release.Preview)
                detail.Text = installed ?
                    "Cierra VIMP. La reparación conserva una copia de la vista previa anterior." :
                    "Prueba portátil sin firma de producción. Se instala junto al asistente en una carpeta propia. " +
                    "Usa una carpeta privada con permisos de escritura. Roleplay requiere WebView2 Runtime.";
            primary.Text = installed ? "Reparar" : "Instalar";
            secondary.Text = "Cerrar";
            remove.Text = "Desinstalar";
            remove.Visible = installed;
        }

        // ROCLIC
        async void Run(string heading, Func<string> action, bool exit) {
            if (busy) return;
            busy = true;
            progress.Visible = true;
            primary.Enabled = secondary.Enabled = remove.Enabled = false;
            title.Text = heading;
            detail.Text = "Comprobando la integridad de los archivos…";
            try {
                string result = await Task.Run(action);
                if (!exit) {
                    title.Text = confirm ? "Desinstalación finalizada" : "VIMP está listo";
                    detail.Text = result;
                    primary.Text = "Abrir VIMP";
                    primary.Visible = !confirm;
                    secondary.Text = "Cerrar";
                    remove.Visible = false;
                    ready = !confirm;
                    confirm = false;
                    path.Text = ready ? "Conserva este instalador para reparar o desinstalar esta versión." : "";
                }
            } catch (Exception error) {
                exit = false;
                title.Text = "No se pudo completar la operación";
                detail.Text = error.Message;
                primary.Visible = remove.Visible = false;
                confirm = false;
                secondary.Text = "Cerrar";
            } finally {
                busy = false;
                primary.Enabled = secondary.Enabled = remove.Enabled = true;
                progress.Visible = false;
            }
            if (exit) Close();
        }

        Label LabelAt(string text, int x, int y, int width, int height, float size, Color color, bool bold) {
            var label = new Label { Left = x, Top = y, Width = width, Height = height, Text = text,
                Font = new Font("Segoe UI", size, bold ? FontStyle.Bold : FontStyle.Regular),
                ForeColor = color, UseMnemonic = false, AutoEllipsis = true };
            Controls.Add(label);
            return label;
        }

        Button ActionButton(int x, int width, bool highlight) {
            var button = new Button { Left = x, Top = 365, Width = width, Height = 49, FlatStyle = FlatStyle.Flat,
                BackColor = highlight ? Color.FromArgb(255, 105, 132) : Color.FromArgb(39, 40, 56),
                ForeColor = highlight ? Color.Black : Color.White, Font = new Font("Segoe UI", 11, FontStyle.Bold),
                Cursor = Cursors.Hand };
            button.FlatAppearance.BorderSize = 0;
            Controls.Add(button);
            return button;
        }

        protected override void OnPaint(PaintEventArgs e) {
            base.OnPaint(e);
            var bar = new Rectangle(0, ClientSize.Height / 5, Math.Max(1, ClientSize.Width), 4);
            using (var brush = new LinearGradientBrush(bar, Color.FromArgb(255, 51, 132),
                                                      Color.FromArgb(255, 144, 95), 0f))
                e.Graphics.FillRectangle(brush, bar);
        }

        [STAThread]
        static int Main(string[] args) {
            if (args.Length == 1 && args[0] == "--verify") {
                try { new Installation(true).VerifyPackage(); return 0; }
                catch (Exception) { return 2; }
            }
            if (args.Length > 1 || (args.Length == 1 && args[0] != "--portable")) return 1;
            bool owner;
            using (var mutex = new Mutex(true, @"Local\VIMP-Setup-0.1.11", out owner)) {
                if (!owner) return 3;
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.Run(new Wizard(args.Length == 1));
            }
            return 0;
        }
    }
}
// ROCLIC
