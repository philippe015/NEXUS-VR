using Microsoft.Win32;
using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Windows.Forms;

internal sealed class NexusLauncher : Form
{
    private readonly ComboBox map = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList };
    private readonly Label status = new Label { AutoSize = true, MaximumSize = new Size(490, 0) };
    private readonly Timer timer = new Timer { Interval = 1000 };
    private readonly string root = AppDomain.CurrentDomain.BaseDirectory;
    private Process game;
    private string logPath;
    private string lastMode;
    private bool observedResult;
    private bool failureObserved;
    private bool timeoutShown;
    private DateTime launchedAt;
    private string attempt;
    private string leftTracking = "en attente";
    private string rightTracking = "en attente";
    private string actualRuntime;

    [STAThread]
    private static void Main(string[] args)
    {
        bool first;
        using (var instance = new System.Threading.Mutex(true, @"Local\NexusVR-Launcher-017", out first))
        {
            if (!first)
            {
                MessageBox.Show("Le lanceur NEXUS VR est déjà ouvert.", "NEXUS VR");
                return;
            }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new NexusLauncher(args));
        }
    }

    private NexusLauncher(string[] args)
    {
        Text = "NEXUS VR";
        StartPosition = FormStartPosition.CenterScreen;
        AutoSize = true;
        AutoSizeMode = AutoSizeMode.GrowAndShrink;
        var layout = new FlowLayoutPanel {
            AutoSize = true, Dock = DockStyle.Fill, FlowDirection = FlowDirection.TopDown,
            WrapContents = false, Padding = new Padding(18), MinimumSize = new Size(530, 340)
        };
        Controls.Add(layout);
        layout.Controls.Add(new Label { Text = "Carte", AutoSize = true });
        map.Items.AddRange(new object[] { "Nexus City", "VRTest" });
        map.SelectedIndex = Array.IndexOf(args, "--vrtest") >= 0 ? 1 : 0;
        layout.Controls.Add(map);
        AddButton(layout, "Jouer sur écran PC", delegate { Launch("PC"); });
        AddButton(layout, "Jouer en VR avec SteamVR", delegate { Launch("SteamVR"); });
        AddButton(layout, "Actualiser le diagnostic OpenXR", ShowDiagnostic);
        AddButton(layout, "Ouvrir le dossier du dernier journal", OpenLogs);
        layout.Controls.Add(status);
        timer.Tick += delegate { CheckGame(); };
        timer.Start();
        FormClosed += delegate { timer.Dispose(); if (game != null) game.Dispose(); };
        ShowDiagnostic();
        if (Array.IndexOf(args, "--desktop") >= 0) Shown += delegate { Launch("PC"); };
    }

    private static void AddButton(FlowLayoutPanel layout, string label, Action action)
    {
        var button = new Button { Text = label, AutoSize = true };
        button.Click += delegate { action(); };
        layout.Controls.Add(button);
    }

    private static string RuntimeManifest(out string source)
    {
        string overridden = Environment.GetEnvironmentVariable("XR_RUNTIME_JSON");
        if (!String.IsNullOrEmpty(overridden))
        {
            source = "XR_RUNTIME_JSON";
            return overridden;
        }
        source = "registre Windows 64 bits";
        return WindowsRuntimeManifest();
    }

    private static string WindowsRuntimeManifest()
    {
        using (var hive = RegistryKey.OpenBaseKey(RegistryHive.LocalMachine, RegistryView.Registry64))
        using (var key = hive.OpenSubKey(@"SOFTWARE\Khronos\OpenXR\1"))
            return key == null ? null : key.GetValue("ActiveRuntime") as string;
    }

    private static string GetRuntime(out string details)
    {
        string source;
        string manifest = RuntimeManifest(out source);
        if (!File.Exists(manifest))
        {
            details = "Manifeste OpenXR introuvable (" + source + ").";
            return "";
        }
        string name = Path.GetFileName(manifest);
        string runtime = "inconnu";
        if (name.Equals("steamxr_win64.json", StringComparison.OrdinalIgnoreCase)) runtime = "SteamVR";
        if (name.Equals("oculus_openxr_64.json", StringComparison.OrdinalIgnoreCase)) runtime = "Meta Quest Link";
        details = "Runtime OpenXR configuré : " + runtime + " (" + source + ", " + name + ").";
        return runtime;
    }

    private static bool IsRunning(string name)
    {
        var processes = Process.GetProcessesByName(name);
        bool running = processes.Length > 0;
        foreach (var process in processes) process.Dispose();
        return running;
    }

    private static string ManifestNearProcess(string processName, string relativePath)
    {
        foreach (var process in Process.GetProcessesByName(processName))
        {
            using (process)
            {
                try
                {
                    var module = process.MainModule;
                    if (module == null) continue;
                    string path = Path.GetFullPath(Path.Combine(Path.GetDirectoryName(module.FileName), relativePath));
                    if (File.Exists(path)) return path;
                }
                catch (System.ComponentModel.Win32Exception) { }
                catch (InvalidOperationException) { }
            }
        }
        return null;
    }

    private static string FindRuntimeManifest()
    {
        string source;
        string configured = RuntimeManifest(out source);
        const string expected = "steamxr_win64.json";
        if (File.Exists(configured) && String.Equals(Path.GetFileName(configured), expected, StringComparison.OrdinalIgnoreCase))
            return Path.GetFullPath(configured);
        string running = ManifestNearProcess("vrserver", @"..\..\steamxr_win64.json");
        if (running != null) return running;
        using (var key = Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam"))
        {
            string steam = key == null ? null : key.GetValue("SteamPath") as string;
            if (!String.IsNullOrEmpty(steam))
            {
                string path = Path.Combine(steam, @"steamapps\common\SteamVR\steamxr_win64.json");
                if (File.Exists(path)) return Path.GetFullPath(path);
            }
        }
        return null;
    }

    private void ShowDiagnostic()
    {
        try
        {
            string details;
            GetRuntime(out details);
            status.Text = details
                + "\nSteamVR : " + (IsRunning("vrserver") ? "processus détecté" : "processus absent")
                + (FindRuntimeManifest() == null ? " · manifeste absent" : " · manifeste trouvé")
                + "\nLe casque et le suivi des manettes sont vérifiés dans le jeu.";
        }
        catch (Exception ex) { status.Text = "Diagnostic OpenXR indisponible : " + ex.Message; }
    }

    private void Launch(string mode)
    {
        try
        {
            bool vr = mode != "PC";
            string manifest = vr ? FindRuntimeManifest() : null;
            if (vr && manifest == null)
            {
                status.Text = "Manifeste OpenXR introuvable pour " + mode
                    + ". Ouvrez ce logiciel, connectez le casque et r?essayez.";
                return;
            }
            if (vr)
            {
                using (var identity = System.Security.Principal.WindowsIdentity.GetCurrent())
                {
                    var principal = new System.Security.Principal.WindowsPrincipal(identity);
                    if (principal.IsInRole(System.Security.Principal.WindowsBuiltInRole.Administrator))
                    {
                        string systemManifest = WindowsRuntimeManifest();
                        if (!String.Equals(Path.GetFileName(systemManifest), "steamxr_win64.json", StringComparison.OrdinalIgnoreCase))
                        {
                            status.Text = "Ouvrez le lanceur sans droits administrateur pour sélectionner SteamVR.";
                            return;
                        }
                    }
                }
            }
            if (game != null && !game.HasExited)
            {
                status.Text = "Fermez le jeu, puis sélectionnez à nouveau le mode voulu.";
                return;
            }
            if (IsRunning("NexusVR") || IsRunning("NexusVR-Win64-Development"))
            {
                status.Text = "Une instance de NEXUS VR est déjà ouverte. Fermez-la avant de relancer.";
                return;
            }
            if (game != null) { game.Dispose(); game = null; }
            string binaryDir = Path.Combine(root, @"NexusVR\Binaries\Win64");
            string executable = Path.Combine(binaryDir, "NexusVR.exe");
            if (!File.Exists(executable))
                executable = Path.Combine(binaryDir, "NexusVR-Win64-Development.exe");
            string mapName = map.SelectedIndex == 1 ? "VRTest" : "NexusCity";
            string userDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "NexusVR-017-Test4");
            logPath = Path.Combine(userDir, "Saved", "Logs", "NexusVR.log");
            Directory.CreateDirectory(Path.GetDirectoryName(logPath));
            attempt = Guid.NewGuid().ToString("N");
            var launch = new ProcessStartInfo(executable,
                "/Game/NexusVR/Maps/" + mapName + (vr ? " -vr" : " -nohmd")
                + " -userdir=\"" + userDir + "\" -NexusLaunchId=" + attempt + " -abslog=\"" + logPath + "\"") { WorkingDirectory = root, UseShellExecute = false };
            if (vr) launch.EnvironmentVariables["XR_RUNTIME_JSON"] = manifest;
            game = Process.Start(launch);
            lastMode = mode;
            observedResult = false;
            leftTracking = rightTracking = "en attente";
            actualRuntime = null;
            failureObserved = false;
            timeoutShown = false;
            launchedAt = DateTime.UtcNow;
            status.Text = vr ? "Démarrage OpenXR. Mettez le casque et ouvrez la session PCVR."
                : "Lancement sur écran PC.";
        }
        catch (Exception ex) { status.Text = "Lancement impossible : " + ex.Message; }
    }

    private void CheckGame()
    {
        if (game == null || lastMode == "PC" || (observedResult && game.HasExited)) return;
        string tail = "";
        try
        {
            if (File.GetLastWriteTimeUtc(logPath) >= launchedAt.AddSeconds(-1))
                using (var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                {
                    stream.Seek(Math.Max(0, stream.Length - 65536), SeekOrigin.Begin);
                    using (var reader = new StreamReader(stream, Encoding.UTF8)) tail = reader.ReadToEnd();
                }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }

        const string runtimeMarker = "Initialized OpenXR on ";
        int runtimeStart = tail.LastIndexOf(runtimeMarker, StringComparison.Ordinal);
        if (runtimeStart >= 0)
        {
            runtimeStart += runtimeMarker.Length;
            int lineEnd = tail.IndexOf('\n', runtimeStart);
            if (lineEnd >= 0) actualRuntime = tail.Substring(runtimeStart, lineEnd - runtimeStart).Trim();
        }
        leftTracking = ReadTracking(tail, "LEFT", leftTracking);
        rightTracking = ReadTracking(tail, "RIGHT", rightTracking);
        if (observedResult || tail.Contains("NEXUS_OPENXR_READY " + attempt))
        {
            observedResult = true;
            if (actualRuntime != null && !actualRuntime.StartsWith("SteamVR", StringComparison.OrdinalIgnoreCase))
            {
                status.Text = "OpenXR a chargé un runtime différent de SteamVR. Fermez le jeu et ouvrez le lanceur sans élévation.";
                return;
            }
            status.Text = (actualRuntime == null ? "Casque détecté · runtime à confirmer dans le journal." : "Casque détecté · SteamVR/OpenXR actif.")
                + "\nSuivi des manettes · gauche : " + leftTracking + " · droite : " + rightTracking;
        }
        else if (game.HasExited)
        {
            observedResult = true;
            status.Text = "OpenXR n'a pas confirme le casque (" + lastMode + "). Le jeu est termine. Consultez le journal.";
        }
        else if (tail.Contains("NEXUS_OPENXR_START_FAILED " + attempt) && !failureObserved)
        {
            failureObserved = true;
            status.Text = "OpenXR non initialise dans le delai initial (" + lastMode + "). Le suivi continue pour detecter un casque tardif. Verifiez le runtime et le journal.";
        }
        else if ((DateTime.UtcNow - launchedAt).TotalSeconds >= 120 && !timeoutShown)
        {
            timeoutShown = true;
            status.Text = "Aucune confirmation de stereo apres 120 secondes (" + lastMode + "). Le suivi continue; un demarrage tardif sera detecte.";
        }
    }

    private static string ReadTracking(string tail, string hand, string previous)
    {
        int seen = tail.LastIndexOf("NEXUS_CONTROLLER_" + hand + "_TRACKED", StringComparison.Ordinal);
        int lost = tail.LastIndexOf("NEXUS_CONTROLLER_" + hand + "_LOST", StringComparison.Ordinal);
        if (seen > lost) return "détectée";
        return lost >= 0 ? "perdue" : previous;
    }

    private void OpenLogs()
    {
        if (String.IsNullOrEmpty(logPath))
        {
            status.Text = "Lancez le jeu pour créer un journal de cette session.";
            return;
        }
        try { Process.Start(Path.GetDirectoryName(logPath)); }
        catch (Exception ex) { status.Text = "Dossier des journaux inaccessible : " + ex.Message; }
    }
}
