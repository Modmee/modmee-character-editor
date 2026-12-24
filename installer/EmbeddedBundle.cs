// SPDX-License-Identifier: GPL-3.0-or-later
// Single-file support: extracts the embedded payload + previews ZIP once to %LOCALAPPDATA%\Modmee\SetupBundle\
// when payload\ is not already beside the executable.
using System;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Security.Cryptography;

namespace Modmee.Setup
{
    public static class EmbeddedBundle
    {
        public static bool HasEmbedded()
        {
            return Assembly.GetExecutingAssembly().GetManifestResourceInfo("bundle.zip") != null;
        }

        public static string ResolvePackageDir()
        {
            string exeDir = AppDomain.CurrentDomain.BaseDirectory;
            if (File.Exists(Path.Combine(exeDir, "payload", "files.sha256")))
                return exeDir;
            if (!HasEmbedded())
                return exeDir;

            string stamp;
            using (Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream("bundle.zip"))
            using (var sha = SHA256.Create())
            {
                byte[] h = sha.ComputeHash(s);
                stamp = BitConverter.ToString(h).Replace("-", "").Substring(0, 12).ToLowerInvariant();
            }

            string root = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "Modmee", "SetupBundle-" + stamp);

            if (File.Exists(Path.Combine(root, "payload", "files.sha256")) &&
                File.Exists(Path.Combine(root, "previews.sha256")))
                return root;

            string tmp = root + ".tmp-" + Guid.NewGuid().ToString("N").Substring(0, 8);
            try
            {
                Directory.CreateDirectory(tmp);
                using (Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream("bundle.zip"))
                using (var archive = new ZipArchive(s, ZipArchiveMode.Read))
                {
                    foreach (var entry in archive.Entries)
                    {
                        if (String.IsNullOrEmpty(entry.Name)) continue;
                        string dest = Path.GetFullPath(Path.Combine(tmp, entry.FullName.Replace('/', Path.DirectorySeparatorChar)));
                        if (!dest.StartsWith(tmp.TrimEnd('\\') + "\\", StringComparison.OrdinalIgnoreCase))
                            throw new IOException("Unsafe embedded path.");
                        Directory.CreateDirectory(Path.GetDirectoryName(dest));
                        using (var src = entry.Open())
                        using (var dst = File.Create(dest))
                            src.CopyTo(dst);
                    }
                }
                if (Directory.Exists(root)) Directory.Delete(root, true);
                Directory.Move(tmp, root);
                return root;
            }
            finally
            {
                try { if (Directory.Exists(tmp)) Directory.Delete(tmp, true); } catch { }
            }
        }
    }
}
