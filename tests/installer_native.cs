// SPDX-License-Identifier: GPL-3.0-or-later
// Only empty layouts and marker text. No runner, proxy or plugin is loaded.
using System;
using System.IO;
using System.Linq;
using Modmee.Setup;

class NativeLayouts
{
    static int checks;
    static Payload payload;

    static void Check(bool ok, string label)
    {
        if (!ok) throw new Exception(label);
        ++checks;
    }

    static void Put(string path, string content = "unchanged")
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        File.WriteAllText(path, content);
    }

    static void Vise(string dir, string version = "1.1.0")
    {
        Put(dir + "/vise_core.dll");
        Put(dir + "/xinput1_4.dll");
        Put(dir + "/plugins/vise-menu.asi");
        Put(dir + "/plugins/modmee_character_2.asi");
        Put(dir + "/vise-bundle.json", "{\"schema\":\"vise.bundle_manifest.v1\",\"platform\":\"windows-x64\"," +
            "\"target_build\":\"1.0.2.1\",\"core_library\":\"vise_core.dll\",\"version\":\"" + version + "\"}");
    }

    static Installation Only(string folder, string expected, string kind)
    {
        string error;
        var found = Installation.Find(folder, out error);
        Check(error == null && found.Count == 1 && found[0].Root == Path.GetFullPath(expected) &&
              found[0].Kind == kind, folder + " should select " + expected + " (" + kind + ") " + error);
        return found[0];
    }

    static void Refuse(string path)
    {
        string error;
        var before = Directory.GetFiles(path, "*", SearchOption.AllDirectories).ToDictionary(p => p, Files.Hash);
        Check(Installation.Find(path, out error).Count == 0 && !String.IsNullOrEmpty(error), "picker accepted " + path);
        try { new Transaction(payload, path).Install(); }
        catch (Exception ex)
        {
            if (!(ex is IOException || ex is InvalidDataException)) throw;
            Check(Directory.GetFiles(path, "*", SearchOption.AllDirectories).Length == before.Count &&
                  before.All(p => Files.Hash(p.Key) == p.Value), "write in " + path);
            return;
        }
        throw new Exception("direct install accepted " + path);
    }

    static void Exercise(string package, string dir, string kind)
    {
        var t = Only(package, dir, kind);
        Only(dir + "/plugins", dir, kind);
        Check(t.IsLmb == (kind == "LMB Native") && t.LmbRoot == null && !String.IsNullOrEmpty(t.NativeNotice),
              "native runner identity and no legacy launcher root in " + package);
        var plan = LmbConfig.Inspect(t);
        Check(!plan.Changed && plan.Dest == null && t.LmbRoot == null && t.HasSlots && t.VersionText == "1.1.0",
              "no legacy settings in " + package);
        var before = Directory.GetFiles(package, "*", SearchOption.AllDirectories).ToDictionary(p => p, Files.Hash);
        var tx = new Transaction(payload, t.Root);
        string backup = tx.Install();
        Check(File.ReadAllText(dir + "/plugins/modmee.asi") == "fixture" &&
              File.ReadAllText(dir + "/plugins/modmee_core/modmee_core.dll") == "fixture", "editor in " + dir);
        Check(tx.Install() == null && tx.Last() == backup, "repeat " + package);
        Check(before.All(p => Files.Hash(p.Key) == p.Value), "modified an existing file under " + package);
        tx.Undo(backup);
        Check(!File.Exists(dir + "/plugins/modmee.asi") && !File.Exists(dir + "/plugins/modmee_core/modmee_core.dll") &&
              before.All(p => Files.Hash(p.Key) == p.Value), "undo " + dir);
    }

    static void Main()
    {
        payload = new Payload("payload");
        Directory.SetCurrentDirectory(Directory.CreateDirectory("fixtures-" + Guid.NewGuid().ToString("N")).FullName);
        Put("fresh/larp.exe");
        Put("fresh/larp_runtime.dll");
        Put("fresh/larp_hal.dll");
        Vise("fresh");
        Put("fresh/env.ini", "KEEP=1\r\n");
        Put("fresh/lmb.toml", "# custom launcher settings\r\n");
        Exercise("fresh", "fresh", "LMB Native");

        Put("upgrade/larp-launcher.exe");
        Put("upgrade/bin/larp.exe");
        Put("upgrade/bin/version.json", "{\"version\":\"0.6.3\"}");
        Put("upgrade/larp_runtime.dll");
        Put("upgrade/larp_hal.dll");
        Put("upgrade/larp-manifest.json");
        Put("upgrade/lmb.toml");
        Vise("upgrade/bin", "0.8.0");
        var old = Only("upgrade", "upgrade/bin", "LMB");
        Check(LmbConfig.Inspect(old).Changed, "hosted overrides still available");
        var tx = new Transaction(payload, old.Root);
        Put("upgrade/larp.exe");
        try { tx.Install(); throw new Exception("installation moved after preview"); } catch (IOException) { }
        Check(!File.Exists("upgrade/env.ini") && !Directory.Exists("upgrade/bin/Modmee-backups"), "stale preview wrote files");
        Refuse("upgrade/bin");
        Put("upgrade/bin/mods/vise_loader.dll");
        Vise("upgrade/bin/vise", "0.3.1");
        Refuse("upgrade/bin/vise");
        string error;
        Check(!Installation.Find("upgrade", out error).Any() && error != null, "no stale fallback");
        Vise("upgrade", "1.0.1");
        Check(Only("upgrade", "upgrade", "LMB Native").Note.Contains("1.1.0"), "older VISE needs native guidance");
        Vise("upgrade");
        Exercise("upgrade", "upgrade", "LMB Native");
        Check(!File.Exists("upgrade/env.ini"), "did not apply old settings");
        File.Move("upgrade/xinput1_4.dll", "upgrade/xinput1_4.dll.off");
        Refuse("upgrade");

        Put("games/darner/darner.exe");
        Put("games/darner/native/darner.exe");
        Put("games/darner/native/darner-native.exe");
        Vise("games/darner");
        Exercise("games/darner", "games/darner", "Darner");
        Put("games/darner/native/xinput1_4.dll");
        Check(!Installation.Find("games/darner", out error).Any(), "no fallback behind an incomplete native proxy");
        try { new Transaction(payload, "games/darner").Install(); throw new Exception("used shadowed outer proxy"); }
        catch (IOException) { Check(!File.Exists("games/darner/plugins/modmee.asi"), "shadowed proxy received files"); }
        Vise("games/darner/native");
        Exercise("games/darner", "games/darner/native", "Darner");
        Check(Only("games", "games/darner/native", "Darner").NativeNotice.Contains("Both"), "competing proxies");
        File.Move("games/darner/native/xinput1_4.dll", "games/darner/native/xinput1_4.dll.off");
        Only("games/darner", "games/darner", "Darner");
        File.Move("games/darner/xinput1_4.dll", "games/darner/xinput1_4.dll.off");
        Check(!Installation.Find("games/darner", out error).Any() && error.Contains("disabled in native"), "disabled proxies");

        Put("child/darner.exe");
        Vise("child/native");
        Exercise("child", "child/native", "Darner");
        Put("standalone/native/darner.exe");
        Put("standalone/native/darner_native.dll");
        Vise("standalone/native");
        Exercise("standalone", "standalone/native", "Darner");
        Put("orphan/native/darner-native.exe");
        Put("orphan/native/darner.exe");
        Vise("orphan/native");
        Refuse("orphan/native");
        Put("mixed/larp-launcher.exe");
        Vise("mixed");
        Refuse("mixed");
        Put("mixed/larp.exe");
        Put("mixed/darner.exe");
        Refuse("mixed");
        Put("broken/larp-launcher.exe");
        Put("broken/larp.exe");
        Vise("broken");
        Put("broken/vise-bundle.json", "{\"platform\":\"linux-x64\",\"core_library\":\"vise_core.dll\"}");
        Refuse("broken");
        Vise("broken/bin");
        Check(!Installation.Find("broken", out error).Any(), "no hosted fallback behind a wrong manifest");

        Vise("legacy/bin/vise", "0.3.1");
        Put("legacy/larp-launcher.exe");
        Refuse("legacy/bin/vise");
        Put("legacy/bin/mods/vise_loader.dll");
        Only("legacy", "legacy/bin/vise", "LMB");
        Vise("other");
        Vise("other/bin");
        Vise("other/native");
        Check(Installation.Find("other", out error).Count == 2, "independent copies still require a choice");
        Console.WriteLine("PASS " + checks + " native and hosted installer checks");
    }
}
