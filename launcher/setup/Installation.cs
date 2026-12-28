// ROCLIC
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Security.Cryptography;

namespace Vimp.Setup {
    internal sealed class Installation {
        internal const string Version = "0.1.11";
        const string Prefix = "VIMP-" + Version + "-windows-x64/";
        const string Marker = ".vimp-install";
        static readonly string LinkName = Release.Preview ? "VIMP Preview " + Release.Revision + ".lnk" : "VIMP Launcher " + Version + ".lnk";
        const string Entry = @"bin\vimp-launcher.exe";
        internal readonly string Folder;
        readonly string root, shortcuts;
        readonly Dictionary<string, string> files = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);

        internal Installation(bool portable) {
            portable = portable || Release.Preview;
            string home = portable ? AppDomain.CurrentDomain.BaseDirectory :
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            shortcuts = portable ? home : Environment.GetFolderPath(Environment.SpecialFolder.Programs);
            if (!Path.IsPathRooted(home) || !Path.IsPathRooted(shortcuts))
                throw new IOException("No se encontró la carpeta personal.");
            root = portable ? Path.Combine(home, Release.Preview ? "VIMP-preview-" + Release.Revision : "VIMP-portable")
                            : Path.Combine(home, "Programs", "VIMP");
            Folder = Path.Combine(root, "Alpha-" + Version);
        }

        internal bool Present { get { return Directory.Exists(Folder); } }

        static string Hash(Stream input) {
            using (var sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(input)).Replace("-", "").ToLowerInvariant();
        }

        static void Plain(string path) {
            if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("La ruta contiene un enlace. Utiliza una carpeta local de confianza.");
        }

        static string CheckedPath(string directory, string name) {
            Plain(directory);
            string path = directory;
            foreach (string part in name.Split('\\')) {
                if (part.Length == 0 || part == "." || part == ".." ||
                    part.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0)
                    throw new InvalidDataException();
                path = Path.Combine(path, part);
                if (Directory.Exists(path) || File.Exists(path)) Plain(path);
            }
            return path;
        }

        internal void VerifyPackage() {
            files.Clear();
            using (Stream payload = Assembly.GetExecutingAssembly().GetManifestResourceStream("VIMP.zip")) {
                if (payload == null || Hash(payload) != Release.Sha256)
                    throw new InvalidDataException("El paquete no coincide con la versión esperada. Descárgalo de nuevo.");
                payload.Position = 0;
                using (var archive = new ZipArchive(payload, ZipArchiveMode.Read)) {
                    foreach (var file in archive.Entries) {
                        if (!file.FullName.StartsWith(Prefix, StringComparison.Ordinal) ||
                            file.FullName.Contains("\\") || file.Length > 64 * 1024 * 1024)
                            throw new InvalidDataException();
                        string name = file.FullName.Substring(Prefix.Length).Replace('/', '\\');
                        using (Stream input = file.Open()) files.Add(name, Hash(input));
                    }
                }
            }
            if (files.Count != 210 || !files.ContainsKey(Entry)) throw new InvalidDataException();
        }

        bool Matches(string directory, string name) {
            string path = CheckedPath(directory, name);
            if (!File.Exists(path)) return false;
            using (var stream = File.OpenRead(path)) return Hash(stream) == files[name];
        }

        void RequireOwned() {
            Plain(root);
            string marker = CheckedPath(Folder, Marker);
            if (!File.Exists(marker) || new FileInfo(marker).Length != 64 || File.ReadAllText(marker) != Release.Sha256)
                throw new IOException("La carpeta no pertenece a este instalador. No se ha modificado.");
        }

        void Validate(string directory) {
            foreach (string name in files.Keys)
                if (!Matches(directory, name))
                    throw new InvalidDataException("Falta un archivo o se ha modificado. Usa Reparar.");
        }

        internal void Open() {
            VerifyPackage();
            RequireOwned();
            Validate(Folder);
            foreach (string folder in new[] { "bin", "runtime", @"sdk\nui\windows-x64" }) {
                foreach (string path in Directory.GetFileSystemEntries(CheckedPath(Folder, folder))) {
                    if (!files.ContainsKey(path.Substring(Folder.Length + 1)))
                        throw new InvalidDataException("Hay archivos adicionales junto a los ejecutables. Usa Reparar.");
                }
            }
            Process.Start(new ProcessStartInfo(Path.Combine(Folder, Entry)) {
                WorkingDirectory = Path.Combine(Folder, "bin"), UseShellExecute = false
            });
        }

        // ROCLIC
        void Shortcut(bool remove) {
            Directory.CreateDirectory(shortcuts);
            string path = CheckedPath(shortcuts, LinkName);
            if (remove && !File.Exists(path)) return;
            if (Directory.Exists(path)) throw new IOException("El destino del acceso directo ya está ocupado.");
            string executable = Path.Combine(Folder, Entry);
            dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell", true));
            dynamic link = shell.CreateShortcut(path);
            if (File.Exists(path)) {
                if (!String.Equals((string)link.TargetPath, executable, StringComparison.OrdinalIgnoreCase) ||
                    (string)link.Arguments != "" || (string)link.Description != "VIMP Alpha · ROCLIC") {
                    if (remove) return;
                    throw new IOException("Ya existe otro acceso directo con ese nombre.");
                }
                if (remove) File.Delete(path);
                return;
            }
            link.TargetPath = executable;
            link.WorkingDirectory = Path.Combine(Folder, "bin");
            link.Description = "VIMP Alpha · ROCLIC";
            link.Save();
            if (!File.Exists(path)) throw new IOException("No se pudo crear el acceso directo.");
        }

        void CheckIdle() {
            foreach (string name in files.Keys)
                if (name.EndsWith(".exe", StringComparison.OrdinalIgnoreCase))
                    CheckWritable(name);
        }

        void CheckWritable(string name) {
            string path = CheckedPath(Folder, name);
            if (!File.Exists(path)) return;
            try {
                if ((File.GetAttributes(path) & FileAttributes.ReadOnly) != 0)
                    throw new UnauthorizedAccessException();
                using (File.Open(path, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) {}
            } catch (Exception error) {
                if (!(error is IOException || error is UnauthorizedAccessException)) throw;
                throw new IOException("Cierra VIMP y comprueba el bloqueo y los permisos de escritura de " + name, error);
            }
        }

        internal string Install(bool repair) {
            VerifyPackage();
            Directory.CreateDirectory(root);
            Plain(root);
            if (repair) {
                RequireOwned();
                CheckIdle();
            } else if (Present) throw new IOException("Ya existe una instalación. Vuelve a abrir el instalador.");
            string id = Guid.NewGuid().ToString("N");
            string stage = Path.Combine(root, "Nueva-" + id);
            string backup = Path.Combine(root, "Anterior-" + id);
            Directory.CreateDirectory(stage);
            bool moved = false, activated = false;
            try {
                using (var source = Assembly.GetExecutingAssembly().GetManifestResourceStream("VIMP.zip"))
                using (var archive = new ZipArchive(source, ZipArchiveMode.Read)) {
                    foreach (var file in archive.Entries) {
                        string name = file.FullName.Substring(Prefix.Length).Replace('/', '\\');
                        string path = CheckedPath(stage, name);
                        Directory.CreateDirectory(Path.GetDirectoryName(path));
                        using (Stream input = file.Open())
                        using (var output = new FileStream(path, FileMode.CreateNew, FileAccess.Write))
                            input.CopyTo(output);
                    }
                }
                Validate(stage);
                File.WriteAllText(Path.Combine(stage, Marker), Release.Sha256);
                if (repair) {
                    Directory.Move(Folder, backup);
                    moved = true;
                }
                Directory.Move(stage, Folder);
                activated = true;
                Shortcut(false);
                return repair ? "Copia anterior conservada en " + backup : "Todo listo. Pulsa Abrir VIMP y elige Probar Roleplay.";
            } catch {
                if (activated) Directory.Move(Folder, stage);
                if (moved) Directory.Move(backup, Folder);
                throw;
            } finally {
                if (Directory.Exists(stage)) RemoveKnown(stage);
            }
        }

        void RemoveKnown(string directory) {
            var parents = new HashSet<string>();
            foreach (string name in files.Keys) {
                string path = CheckedPath(directory, name);
                if (Matches(directory, name)) File.Delete(path);
                for (string dir = Path.GetDirectoryName(path); dir != directory; dir = Path.GetDirectoryName(dir))
                    parents.Add(dir);
            }
            var ordered = new List<string>(parents);
            ordered.Sort((a, b) => b.Length.CompareTo(a.Length));
            foreach (string dir in ordered)
                if (Directory.Exists(dir) && Directory.GetFileSystemEntries(dir).Length == 0) Directory.Delete(dir);
            string marker = CheckedPath(directory, Marker);
            if (File.Exists(marker) && File.ReadAllText(marker) == Release.Sha256) File.Delete(marker);
            if (Directory.GetFileSystemEntries(directory).Length == 0) Directory.Delete(directory);
        }

        internal string Uninstall() {
            VerifyPackage();
            RequireOwned();
            CheckIdle();
            CheckWritable(Marker);
            foreach (string name in files.Keys) {
                if (Matches(Folder, name)) CheckWritable(name);
            }
            Shortcut(true);
            RemoveKnown(Folder);
            return Present ? "Se conservaron archivos añadidos o modificados en " + Folder :
                "VIMP se ha desinstalado. Se conservan las preferencias de tu perfil.";
        }
    }
}
// ROCLIC
