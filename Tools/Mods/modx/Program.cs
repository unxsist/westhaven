// modx: decode GTA V mod archives (RPF7 / loose RSC7) into plain files for the Blender stage.
//   modx <inputDir> <outputDir>
// Finds every .rpf (nested ones too) and loose .yft/.ytd/.meta under inputDir and writes
//   <out>/<model>/<model>[_hi].yft.xml      CodeWalker XML of the fragment
//   <out>/<model>/tex/<texture>.png|.dds    textures from <model>.ytd, <model>+hi.ytd and embedded dictionaries
//   <out>/_shared/<ytd>/<texture>.png|.dds  every other texture dictionary in the mod
//   <out>/_meta/<n>_<file>                  vehicles.meta, handling.meta, carcols.meta, ... as text
//   <out>/index.json                        what was found
// Only OpenIV-style unencrypted archives decode (no GTA keys are used or needed).
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text;
using CodeWalker.GameFiles;
using CodeWalker.Utils;

namespace Modx
{
    class Found
    {
        public string Name;      // file name, lower case
        public string Where;     // archive path for the log
        public Func<byte[]> Read; // decompressed payload (resource) or raw bytes (loose / binary)
        public RpfFileEntry Entry; // null for loose files
        public long Size;
    }

    static class Program
    {
        static readonly List<string> Log = new List<string>();
        static void Say(string s) { Console.WriteLine(s); Log.Add(s); }

        static int Main(string[] args)
        {
            if (args.Length < 2) { Console.Error.WriteLine("usage: modx <inputDir> <outputDir>"); return 2; }
            CultureInfo.DefaultThreadCurrentCulture = CultureInfo.InvariantCulture;
            CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;
            string inDir = Path.GetFullPath(args[0]), outDir = Path.GetFullPath(args[1]);
            Directory.CreateDirectory(outDir);
            RegisterNames();

            var found = new List<Found>();
            var archives = new List<string>();
            foreach (var path in Directory.EnumerateFiles(inDir, "*", SearchOption.AllDirectories))
            {
                string lower = Path.GetFileName(path).ToLowerInvariant();
                string rel = path.Substring(inDir.Length).TrimStart('\\', '/');
                if (lower.EndsWith(".rpf"))
                {
                    try { ScanRpf(path, rel, found, archives); }
                    catch (Exception ex) { Say("RPF-ERROR " + rel + ": " + ex.Message); }
                }
                else if (Wanted(lower))
                {
                    string p = path;
                    found.Add(new Found { Name = lower, Where = rel, Read = () => File.ReadAllBytes(p), Size = new FileInfo(p).Length });
                }
            }

            // Group fragments by model name (<name>.yft and <name>_hi.yft belong together).
            var models = new SortedDictionary<string, List<Found>>();
            foreach (var f in found.Where(f => f.Name.EndsWith(".yft")))
            {
                string b = Path.GetFileNameWithoutExtension(f.Name);
                if (b.EndsWith("_hi")) b = b.Substring(0, b.Length - 3);
                if (!models.TryGetValue(b, out var list)) models[b] = list = new List<Found>();
                list.Add(f);
            }

            var json = new StringBuilder();
            json.Append("{\n \"archives\": [" + string.Join(", ", archives.Select(Q)) + "],\n \"models\": [\n");
            bool firstModel = true;
            var texLog = new Dictionary<string, List<string>>();

            // Texture dictionaries first (so embedded fragment textures can override them afterwards).
            foreach (var f in found.Where(f => f.Name.EndsWith(".ytd")).OrderBy(f => f.Name.Contains("+hi") ? 1 : 0))
            {
                string b = Path.GetFileNameWithoutExtension(f.Name);
                string owner = b.EndsWith("+hi") ? b.Substring(0, b.Length - 3) : b;
                string dir = models.ContainsKey(owner) ? Path.Combine(outDir, owner, "tex") : Path.Combine(outDir, "_shared", Safe(owner));
                try
                {
                    var data = f.Read();
                    var ytd = new YtdFile();
                    if (f.Entry != null) ytd = RpfFile.GetFile<YtdFile>(f.Entry, data); else ytd.Load(data);
                    int n = WriteTextures(ytd?.TextureDict, dir, texLog);
                    Say("YTD " + f.Where + " -> " + n + " textures");
                }
                catch (Exception ex) { Say("YTD-ERROR " + f.Where + ": " + ex.Message); }
            }

            foreach (var kv in models)
            {
                string dir = Path.Combine(outDir, kv.Key);
                Directory.CreateDirectory(dir);
                var files = new List<string>();
                foreach (var f in kv.Value.OrderBy(f => f.Name.Contains("_hi.") ? 1 : 0))
                {
                    try
                    {
                        var data = f.Read();
                        var yft = new YftFile();
                        if (f.Entry != null) yft = RpfFile.GetFile<YftFile>(f.Entry, data); else yft.Load(data);
                        if (yft?.Fragment == null) { Say("YFT-EMPTY " + f.Where); continue; }
                        string xml = YftXml.GetXml(yft, "");
                        string xmlName = f.Name + ".xml";
                        File.WriteAllText(Path.Combine(dir, xmlName), xml, new UTF8Encoding(false));
                        files.Add(xmlName);
                        int n = WriteTextures(yft.Fragment.Drawable?.ShaderGroup?.TextureDictionary, Path.Combine(dir, "tex"), texLog);
                        Say("YFT " + f.Where + " -> " + xmlName + " (" + (xml.Length / 1048576) + " MB xml, " + n + " embedded textures)");
                    }
                    catch (Exception ex) { Say("YFT-ERROR " + f.Where + ": " + ex.GetType().Name + " " + ex.Message); }
                }
                if (files.Count == 0) continue;
                if (!firstModel) json.Append(",\n");
                firstModel = false;
                long size = kv.Value.Max(f => f.Size);
                json.Append("  {\"name\": " + Q(kv.Key) + ", \"files\": [" + string.Join(", ", files.Select(Q)) + "], \"bytes\": " + size
                    + ", \"where\": " + Q(kv.Value[0].Where) + "}");
            }
            json.Append("\n ],\n \"textures\": {\n");
            json.Append(string.Join(",\n", texLog.Select(kv => "  " + Q(kv.Key) + ": [" + string.Join(", ", kv.Value) + "]")));
            json.Append("\n },\n \"meta\": [");

            // Meta files as text.
            string metaDir = Path.Combine(outDir, "_meta");
            int mi = 0;
            var metaNames = new List<string>();
            foreach (var f in found.Where(f => f.Name.EndsWith(".meta") || f.Name == "content.xml" || f.Name == "setup2.xml"))
            {
                try
                {
                    Directory.CreateDirectory(metaDir);
                    var data = f.Read();
                    if (data == null) continue;
                    string n = (mi++).ToString("00") + "_" + f.Name;
                    File.WriteAllBytes(Path.Combine(metaDir, n), data);
                    metaNames.Add(n);
                }
                catch (Exception ex) { Say("META-ERROR " + f.Where + ": " + ex.Message); }
            }
            json.Append(string.Join(", ", metaNames.Select(Q)) + "],\n \"log\": [\n");
            json.Append(string.Join(",\n", Log.Select(l => "  " + Q(l))));
            json.Append("\n ]\n}\n");
            File.WriteAllText(Path.Combine(outDir, "index.json"), json.ToString(), new UTF8Encoding(false));
            Say("models: " + string.Join(" ", models.Keys));
            return 0;
        }

        static bool Wanted(string lower)
        {
            return lower.EndsWith(".yft") || lower.EndsWith(".ytd") || lower.EndsWith(".meta") || lower == "content.xml" || lower == "setup2.xml";
        }

        static void ScanRpf(string path, string rel, List<Found> found, List<string> archives)
        {
            var rpf = new RpfFile(path, rel);
            string error = null;
            rpf.ScanStructure(null, e => error = e);
            if (error != null || rpf.AllEntries == null)
            {
                Say("RPF-LOCKED " + rel + " (" + rpf.Encryption + "): " + (error ?? "no entries").Split('\n')[0]);
                return;
            }
            var stack = new Stack<RpfFile>();
            stack.Push(rpf);
            while (stack.Count > 0)
            {
                var r = stack.Pop();
                archives.Add(r.Path + " [" + r.Encryption + "]");
                if (r.Children != null) foreach (var c in r.Children) stack.Push(c);
                if (r.AllEntries == null) continue;
                foreach (var e in r.AllEntries)
                {
                    var fe = e as RpfFileEntry;
                    if (fe == null || !Wanted(fe.NameLower)) continue;
                    var entry = fe;
                    found.Add(new Found { Name = fe.NameLower, Where = fe.Path, Entry = fe, Size = fe.FileSize, Read = () => entry.File.ExtractFile(entry) });
                }
            }
        }

        static int WriteTextures(TextureDictionary dict, string dir, Dictionary<string, List<string>> texLog)
        {
            var items = dict?.Textures?.data_items;
            if (items == null) return 0;
            Directory.CreateDirectory(dir);
            int n = 0;
            foreach (var tex in items)
            {
                if (tex == null || string.IsNullOrEmpty(tex.Name)) continue;
                string name = Safe(tex.Name.ToLowerInvariant());
                string info = "{\"name\": " + Q(name) + ", \"w\": " + tex.Width + ", \"h\": " + tex.Height + ", \"format\": " + Q(tex.Format.ToString());
                try
                {
                    byte[] px = null;
                    try { px = DDSIO.GetPixels(tex, 0); } catch { px = null; }
                    if (px != null && px.Length >= tex.Width * tex.Height * 4)
                    {
                        // GetPixels gives BGRA; PNG wants RGBA.
                        int count = tex.Width * tex.Height;
                        int minA = 255; long sumA = 0;
                        for (int i = 0; i < count; i++)
                        {
                            int o = i * 4; byte b = px[o]; px[o] = px[o + 2]; px[o + 2] = b;
                            if (tex.Format == TextureFormat.D3DFMT_A8) px[o] = px[o + 1] = px[o + 2] = 0;      // only clearness: its colour is black, not white
                            int a = px[o + 3]; if (a < minA) minA = a; sumA += a;
                        }
                        File.Delete(Path.Combine(dir, name + ".dds"));
                        WritePng(Path.Combine(dir, name + ".png"), px, tex.Width, tex.Height);
                        info += ", \"file\": " + Q(name + ".png") + ", \"minA\": " + minA + ", \"avgA\": " + (sumA / Math.Max(1, count));
                    }
                    else
                    {
                        File.Delete(Path.Combine(dir, name + ".png"));
                        File.WriteAllBytes(Path.Combine(dir, name + ".dds"), DDSIO.GetDDSFile(tex));
                        info += ", \"file\": " + Q(name + ".dds");
                    }
                    n++;
                }
                catch (Exception ex) { info += ", \"error\": " + Q(ex.Message); }
                info += "}";
                string key = dir.Replace('\\', '/');
                if (!texLog.TryGetValue(key, out var list)) texLog[key] = list = new List<string>();
                list.Add(info);
            }
            return n;
        }

        static string Safe(string s)
        {
            var sb = new StringBuilder();
            foreach (char c in s) sb.Append(char.IsLetterOrDigit(c) || c == '_' || c == '-' || c == '+' || c == '.' ? c : '_');
            return sb.ToString();
        }

        static string Q(string s)
        {
            var sb = new StringBuilder("\"");
            foreach (char c in s ?? "")
            {
                if (c == '"' || c == '\\') sb.Append('\\').Append(c);
                else if (c < 32) sb.Append("\\u" + ((int)c).ToString("x4"));
                else sb.Append(c);
            }
            return sb.Append('"').ToString();
        }

        // ---- minimal PNG writer (RGBA8) ----
        static readonly uint[] Crc = MakeCrc();
        static uint[] MakeCrc()
        {
            var t = new uint[256];
            for (uint n = 0; n < 256; n++) { uint c = n; for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[n] = c; }
            return t;
        }
        static void Chunk(Stream s, string type, byte[] data)
        {
            var len = new byte[] { (byte)(data.Length >> 24), (byte)(data.Length >> 16), (byte)(data.Length >> 8), (byte)data.Length };
            s.Write(len, 0, 4);
            var t = Encoding.ASCII.GetBytes(type);
            uint c = 0xFFFFFFFFu;
            foreach (byte b in t) c = Crc[(c ^ b) & 0xFF] ^ (c >> 8);
            foreach (byte b in data) c = Crc[(c ^ b) & 0xFF] ^ (c >> 8);
            c ^= 0xFFFFFFFFu;
            s.Write(t, 0, 4); s.Write(data, 0, data.Length);
            s.Write(new byte[] { (byte)(c >> 24), (byte)(c >> 16), (byte)(c >> 8), (byte)c }, 0, 4);
        }
        static void WritePng(string path, byte[] rgba, int w, int h)
        {
            using (var fs = File.Create(path))
            {
                fs.Write(new byte[] { 137, 80, 78, 71, 13, 10, 26, 10 }, 0, 8);
                var hdr = new byte[13];
                hdr[0] = (byte)(w >> 24); hdr[1] = (byte)(w >> 16); hdr[2] = (byte)(w >> 8); hdr[3] = (byte)w;
                hdr[4] = (byte)(h >> 24); hdr[5] = (byte)(h >> 16); hdr[6] = (byte)(h >> 8); hdr[7] = (byte)h;
                hdr[8] = 8; hdr[9] = 6;
                Chunk(fs, "IHDR", hdr);
                using (var ms = new MemoryStream())
                {
                    using (var z = new ZLibStream(ms, CompressionLevel.Fastest, true))
                    {
                        var zero = new byte[1];
                        for (int y = 0; y < h; y++) { z.Write(zero, 0, 1); z.Write(rgba, y * w * 4, w * 4); }
                    }
                    Chunk(fs, "IDAT", ms.ToArray());
                }
                Chunk(fs, "IEND", new byte[0]);
            }
        }

        static void RegisterNames()
        {
            // Shader names are stored as hashes; make them resolve to text in the XML.
            string dir = AppContext.BaseDirectory;
            string conv = Path.Combine(dir, "ShadersGen9Conversion.xml");
            if (File.Exists(conv))
            {
                foreach (var line in File.ReadLines(conv))
                {
                    string t = line.Trim();
                    foreach (var tag in new[] { "Name", "FileName" })
                    {
                        if (t.StartsWith("<" + tag + ">") && t.EndsWith("</" + tag + ">"))
                        {
                            string v = t.Substring(tag.Length + 2, t.Length - 2 * tag.Length - 5);
                            JenkIndex.Ensure(v); JenkIndex.Ensure(v.ToLowerInvariant());
                        }
                    }
                }
            }
            string strings = Path.Combine(dir, "strings.txt");
            if (File.Exists(strings)) foreach (var l in File.ReadLines(strings)) { var s = l.Trim(); if (s.Length > 0 && !s.StartsWith("//")) JenkIndex.Ensure(s); }
            var names = new List<string> { "vehicle_mesh", "vehicle_mesh_enveff", "vehicle_mesh2_enveff", "vehicle_tire", "vehicle_tire_emissive", "vehicle_vehglass",
                "vehicle_vehglass_inner", "vehicle_interior", "vehicle_interior2", "vehicle_badges", "vehicle_lightsemissive", "vehicle_lightsemissive_siren",
                "vehicle_licenseplate", "vehicle_shuts", "vehicle_decal", "vehicle_decal2", "vehicle_detail", "vehicle_detail2", "vehicle_dash_emissive",
                "vehicle_dash_emissive_opaque", "vehicle_emissive_opaque", "vehicle_emissive_alpha", "vehicle_blurredrotor", "vehicle_blurredrotor_emissive",
                "vehicle_generic", "vehicle_basic", "vehicle_cutout", "vehicle_nosplash", "vehicle_nowater", "vehicle_cloth", "vehicle_cloth2", "vehicle_track",
                "vehicle_track2", "vehicle_track_emissive", "vehicle_track_ammo", "vehicle_track_siren", "vehicle_tire_emissive", "vehicle_paint_generic",
                "vehicle_lights", "vehicle_disc", "vehicle_rims1", "vehicle_rims2", "vehicle_rims3", "vehicle_rubber", "vehicle_chrome", "vehicle_water",
                "default", "default_spec", "normal", "normal_spec", "emissive", "emissivestrong", "emissivenight", "cutout", "decal", "glass", "glass_spec",
                "spec", "alpha", "normal_decal", "normal_spec_decal", "cutout_fence", "mirror_default", "reflect" };
            for (int i = 1; i <= 9; i++) foreach (var suffix in new[] { "", "_enveff" }) names.Add("vehicle_paint" + i + suffix);
            foreach (var n in names) { JenkIndex.Ensure(n); JenkIndex.Ensure(n + ".sps"); }
        }
    }
}
