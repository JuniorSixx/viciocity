// Vicio City - painel de controle (modo historia) para GTA VI "Scarlett 1.0.2.1" rodando no VODKA (vodka.exe). Autor: JuniorSixx.
// O trabalho pesado e feito pela trainervi_v2.dll dentro do jogo; este programa so injeta a DLL e manda comandos
// pela memoria compartilhada "Local\TrainerVI_shm".
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;
using System.Media;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace TrainerVI {

  // ================= Memoria (so leitura, para mostrar a vida) =================
  static class Mem {
    [DllImport("kernel32", SetLastError = true)] static extern IntPtr OpenProcess(int a, bool b, int pid);
    [DllImport("kernel32")] static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32", SetLastError = true)] static extern bool ReadProcessMemory(IntPtr h, IntPtr addr, byte[] buf, IntPtr size, out IntPtr read);
    [DllImport("kernel32", SetLastError = true)] static extern IntPtr VirtualQueryEx(IntPtr h, IntPtr addr, out MBI m, IntPtr len);
    [StructLayout(LayoutKind.Sequential)] struct MBI {
      public IntPtr BaseAddress, AllocationBase; public uint AllocationProtect; public ushort PartitionId;
      public IntPtr RegionSize; public uint State, Protect, Type;
    }
    static IntPtr H = IntPtr.Zero;
    public static Process Proc;

    public static bool Attach() {
      Detach();
      var ps = Process.GetProcessesByName("vodka");
      if (ps.Length == 0) return false;
      Proc = ps[0];
      H = OpenProcess(0x0010 | 0x0400, false, Proc.Id);
      return H != IntPtr.Zero;
    }
    public static void Detach() { if (H != IntPtr.Zero) CloseHandle(H); H = IntPtr.Zero; Proc = null; }
    public static bool Alive { get { try { return Proc != null && !Proc.HasExited; } catch { return false; } } }

    public static byte[] Read(long a, int n) {
      if (a < 0x10000 || a > 0x7FFFFFFFFFFF) return null;
      var b = new byte[n]; IntPtr rd;
      return ReadProcessMemory(H, (IntPtr)a, b, (IntPtr)n, out rd) && rd.ToInt64() == n ? b : null;
    }
    public static long Ptr(long a) { var b = Read(a, 8); return b == null ? 0 : BitConverter.ToInt64(b, 0); }
    public static uint U32(long a) { var b = Read(a, 4); return b == null ? 0 : BitConverter.ToUInt32(b, 0); }
    public static float F32(long a) { var b = Read(a, 4); return b == null ? float.NaN : BitConverter.ToSingle(b, 0); }
    public static int U8(long a) { var b = Read(a, 1); return b == null ? -1 : b[0]; }

    public static long FindImage(uint stamp, uint size) {
      long addr = 0; MBI m;
      while (VirtualQueryEx(H, (IntPtr)addr, out m, (IntPtr)Marshal.SizeOf(typeof(MBI))) != IntPtr.Zero) {
        long b = m.BaseAddress.ToInt64(), s = m.RegionSize.ToInt64();
        if (m.State == 0x1000 && (m.Protect & 0x100) == 0 && (m.Protect & 0x01) == 0) {
          var hdr = Read(b, 0x400);
          if (hdr != null && hdr[0] == 'M' && hdr[1] == 'Z') {
            int pe = BitConverter.ToInt32(hdr, 0x3C);
            if (pe > 0 && pe < 0x3C0 && hdr[pe] == 'P' && hdr[pe + 1] == 'E' &&
                BitConverter.ToUInt32(hdr, pe + 8) == stamp && BitConverter.ToUInt32(hdr, pe + 24 + 56) == size) return b;
          }
        }
        if (s <= 0) break; addr = b + s;
      }
      return 0;
    }
  }

  static class Game {
    const uint STAMP = 0x6AF783D4, IMGSIZE = 0x0B06D000;
    const long LOCAL_PLAYER_PED = 0xAB56E38, ENTITY_TABLE = 0xABBF3B0;
    public static long Base;
    public static bool Init() { Base = Mem.FindImage(STAMP, IMGSIZE); return Base != 0; }
    static long ResolveEntity(uint id) {
      long rdx = Base + ENTITY_TABLE + ((id >> 17) & 0x1F) * 0x238;
      uint slot = id & 0x1FFFF;
      uint cnt = Mem.U32(rdx + 0x14); if (cnt == 0) return 0;
      int b4d = Mem.U8(rdx + 0x4D); if (b4d < 0 || b4d == 0xFF) return 0;
      long r9 = Mem.Ptr(rdx + 0x20);
      uint idx = unchecked(cnt * slot + (uint)b4d);
      var wb = Mem.Read(r9 + (long)idx * 2, 2); if (wb == null) return 0;
      ushort w = BitConverter.ToUInt16(wb, 0); if (w == 0xFFFF) return 0;
      long rcx = Mem.Ptr(rdx + 0x30);
      return Mem.Ptr(rcx + b4d * 16) + w * Mem.Ptr(rcx + b4d * 16 + 8);
    }
    // componente de vida: [[obj+0x20]+0x68], max +0x38, atual +0x40
    public static long HealthComp() {
      long ped = Mem.Ptr(Base + LOCAL_PLAYER_PED); if (ped == 0) return 0;
      uint id = Mem.U32(ped + 0x9C); if (id == 0) return 0;
      long obj = ResolveEntity(id); if (obj == 0) return 0;
      long c = Mem.Ptr(Mem.Ptr(obj + 0x20) + 0x68); if (c == 0) return 0;
      float mx = Mem.F32(c + 0x38), cur = Mem.F32(c + 0x40);
      return (mx >= 50 && mx <= 100000 && cur >= -1 && cur <= mx * 2) ? c : 0;
    }
  }

  // ================= Ponte com a DLL dentro do jogo =================
  static class Bridge {
    public const int Version = 2;
    public const string DllName = "trainervi_v2.dll";
    const int O_VER = 4, O_READY = 8, O_HEART = 16, O_TOG = 20, O_CMD = 84, O_RUN = 212, O_JUMP = 216, O_PED = 220, O_WANTED = 224, O_INVEH = 228, O_FAULTS = 232, O_STATUS = 236, SIZE = 396;
    static System.IO.MemoryMappedFiles.MemoryMappedFile map;
    static System.IO.MemoryMappedFiles.MemoryMappedViewAccessor v;
    public static int InjectedPid;

    public static void Open() {
      if (v != null) return;
      map = System.IO.MemoryMappedFiles.MemoryMappedFile.CreateOrOpen("Local\\TrainerVI_shm", SIZE);
      v = map.CreateViewAccessor(0, SIZE);
    }
    public static bool Ready { get { return v != null && v.ReadInt32(O_READY) == 1 && v.ReadInt32(O_VER) >= Version; } }
    public static bool AnyReady { get { return v != null && v.ReadInt32(O_READY) == 1; } }
    public static bool PedOk { get { return v != null && v.ReadInt32(O_PED) != 0; } }
    public static bool InVehicle { get { return v != null && v.ReadInt32(O_INVEH) != 0; } }
    public static int Wanted { get { return v == null ? 0 : v.ReadInt32(O_WANTED); } }
    public static string Status {
      get {
        if (v == null) return ""; var b = new byte[160]; v.ReadArray(O_STATUS, b, 0, 160);
        int n = Array.IndexOf(b, (byte)0); return System.Text.Encoding.ASCII.GetString(b, 0, n < 0 ? 160 : n);
      }
    }
    public static void SetToggle(int i, bool on) { if (v != null) v.Write(O_TOG + i * 4, on ? 1 : 0); }
    public static void Command(int i) { if (v != null) v.Write(O_CMD + i * 4, v.ReadInt32(O_CMD + i * 4) + 1); }
    public static void SetRun(float m) { if (v != null) v.Write(O_RUN, m); }
    public static void SetJump(float p) { if (v != null) v.Write(O_JUMP, p); }
    public static void ClearToggles() { if (v != null) for (int i = 0; i < 16; i++) v.Write(O_TOG + i * 4, 0); }
    public static void ResetForNewGame() {
      if (v == null) return;
      v.Write(O_READY, 0); v.Write(O_VER, 0); v.Write(O_PED, 0); v.Write(O_INVEH, 0); ClearToggles();
    }

    [DllImport("kernel32", SetLastError = true)] static extern IntPtr OpenProcess(int a, bool b, int pid);
    [DllImport("kernel32")] static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32", SetLastError = true)] static extern IntPtr VirtualAllocEx(IntPtr h, IntPtr a, IntPtr s, int t, int p);
    [DllImport("kernel32", SetLastError = true)] static extern bool WriteProcessMemory(IntPtr h, IntPtr a, byte[] b, IntPtr s, out IntPtr w);
    [DllImport("kernel32", SetLastError = true)] static extern IntPtr CreateRemoteThread(IntPtr h, IntPtr sa, IntPtr ss, IntPtr start, IntPtr p, int f, IntPtr id);
    [DllImport("kernel32", CharSet = CharSet.Unicode)] static extern IntPtr GetModuleHandle(string n);
    [DllImport("kernel32", CharSet = CharSet.Ansi)] static extern IntPtr GetProcAddress(IntPtr m, string n);

    public static string Inject(int pid) {
      string dll = Path.Combine(Path.GetDirectoryName(Application.ExecutablePath), DllName);
      if (!File.Exists(dll)) return DllName + " não está na pasta do programa";
      IntPtr h = OpenProcess(0x043A, false, pid); if (h == IntPtr.Zero) return "Sem acesso ao jogo";
      try {
        byte[] b = System.Text.Encoding.Unicode.GetBytes(dll + "\0");
        IntPtr mem = VirtualAllocEx(h, IntPtr.Zero, (IntPtr)b.Length, 0x3000, 0x04); IntPtr w;
        if (mem == IntPtr.Zero || !WriteProcessMemory(h, mem, b, (IntPtr)b.Length, out w)) return "Falha ao escrever no jogo";
        IntPtr ll = GetProcAddress(GetModuleHandle("kernel32.dll"), "LoadLibraryW");
        IntPtr t = CreateRemoteThread(h, IntPtr.Zero, IntPtr.Zero, ll, mem, 0, IntPtr.Zero);
        if (t == IntPtr.Zero) return "Falha ao carregar a DLL";
        CloseHandle(t); InjectedPid = pid; return null;
      } finally { CloseHandle(h); }
    }
  }

  // ================= Sons (curtos e graves) =================
  static class Sfx {
    static byte[] Tone(double[] freqs, int msEach, double vol) {
      int rate = 44100; var samples = new List<short>();
      foreach (var f in freqs) {
        int n = rate * msEach / 1000;
        for (int i = 0; i < n; i++) {
          double t = (double)i / rate, env = Math.Min(1.0, Math.Min(i / 120.0, (n - i) / 1400.0));
          double s = Math.Sin(2 * Math.PI * f * t) * 0.8 + Math.Sin(4 * Math.PI * f * t) * 0.08;
          samples.Add((short)(s * env * vol));
        }
      }
      var ms = new MemoryStream(); var w = new BinaryWriter(ms);
      int data = samples.Count * 2;
      w.Write(new[] { 'R', 'I', 'F', 'F' }); w.Write(36 + data); w.Write(new[] { 'W', 'A', 'V', 'E' });
      w.Write(new[] { 'f', 'm', 't', ' ' }); w.Write(16); w.Write((short)1); w.Write((short)1);
      w.Write(rate); w.Write(rate * 2); w.Write((short)2); w.Write((short)16);
      w.Write(new[] { 'd', 'a', 't', 'a' }); w.Write(data);
      foreach (var s in samples) w.Write(s);
      return ms.ToArray();
    }
    static readonly byte[] OnWav = Tone(new[] { 392.0, 587.33 }, 60, 7000);
    static readonly byte[] OffWav = Tone(new[] { 587.33, 293.66 }, 60, 6500);
    static readonly byte[] ClickWav = Tone(new[] { 440.0 }, 45, 6000);
    static readonly byte[] DenyWav = Tone(new[] { 196.0 }, 90, 6000);
    static void Play(byte[] wav) { try { new SoundPlayer(new MemoryStream(wav)).Play(); } catch { } }
    public static bool Enabled = true;
    public static void On() { if (Enabled) Play(OnWav); }
    public static void Off() { if (Enabled) Play(OffWav); }
    public static void Click() { if (Enabled) Play(ClickWav); }
    public static void Deny() { if (Enabled) Play(DenyWav); }
  }

  // ================= Tema escuro e sobrio =================
  static class Th {
    public static Color Bg = Color.FromArgb(10, 10, 11);
    public static Color Side = Color.FromArgb(14, 14, 15);
    public static Color Row = Color.FromArgb(17, 17, 19);
    public static Color RowHi = Color.FromArgb(23, 23, 26);
    public static Color Line = Color.FromArgb(32, 32, 36);
    public static Color Text = Color.FromArgb(226, 226, 228);
    public static Color Sub = Color.FromArgb(150, 150, 156);
    public static Color Muted = Color.FromArgb(98, 98, 104);
    public static Color Accent = Color.FromArgb(178, 34, 44);     // vermelho escuro
    public static Color AccentDim = Color.FromArgb(70, 20, 24);
    public static Color Good = Color.FromArgb(92, 160, 110);
    public static Color Bad = Color.FromArgb(178, 34, 44);
    public static Color Warn = Color.FromArgb(190, 150, 70);
    public static Font F(float s, bool bold) { return new Font("Segoe UI", s, bold ? FontStyle.Bold : FontStyle.Regular); }
    public static Font Mono(float s) { return new Font("Consolas", s); }
    public static GraphicsPath Round(RectangleF r, float rad) {
      var p = new GraphicsPath(); float d = rad * 2;
      if (d <= 0) { p.AddRectangle(r); return p; }
      p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
      p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90); p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
      p.CloseFigure(); return p;
    }
    public static void Hq(Graphics g) { g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit; g.PixelOffsetMode = PixelOffsetMode.HighQuality; }
  }

  enum Kind { Toggle, Button }

  class Cheat {
    public string Cat, Name, Desc, Key; public int Vk; public Kind Kind; public bool NeedsCar, Beta;
    public bool On; public float Anim; public bool Available = true; public int Idx = -1;
    public Action<bool> Toggled; public Action Pressed; public DateTime Flash;
  }

  // Lista de opcoes da categoria atual, com rolagem
  class CheatList : Control {
    public List<Cheat> Items = new List<Cheat>();
    int hover = -1; float scroll, scrollTarget; const int H = 62;
    public event Action<Cheat> Activated;
    public CheatList() { DoubleBuffered = true; SetStyle(ControlStyles.ResizeRedraw | ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.Selectable, true); }
    public int ContentHeight { get { return Items.Count * H; } }
    float MaxScroll { get { return Math.Max(0, ContentHeight - Height); } }
    public void ResetScroll() { scroll = scrollTarget = 0; }
    public bool Animate() {
      if (scrollTarget > MaxScroll) scrollTarget = MaxScroll; if (scrollTarget < 0) scrollTarget = 0;
      if (Math.Abs(scroll - scrollTarget) < 0.5f) { if (scroll != scrollTarget) { scroll = scrollTarget; return true; } return false; }
      scroll += (scrollTarget - scroll) * 0.3f; return true;
    }
    int HitRow(int y) { int i = (int)((y + scroll) / H); return (i >= 0 && i < Items.Count) ? i : -1; }
    protected override void OnMouseEnter(EventArgs e) { Focus(); base.OnMouseEnter(e); }
    protected override void OnMouseWheel(MouseEventArgs e) { scrollTarget -= e.Delta / 120f * H * 1.5f; }
    protected override void OnMouseMove(MouseEventArgs e) {
      if (dragging) { float k = ContentHeight / (float)Height; scrollTarget = scroll = dragStart + (e.Y - dragY) * k; Animate(); Invalidate(); return; }
      int h = HitRow(e.Y); if (OnScrollbar(e.X)) h = -1;
      if (h != hover) { hover = h; Cursor = h >= 0 ? Cursors.Hand : Cursors.Default; Invalidate(); }
    }
    bool dragging; int dragY; float dragStart;
    bool OnScrollbar(int x) { return MaxScroll > 0 && x >= Width - 12; }
    protected override void OnMouseDown(MouseEventArgs e) { if (OnScrollbar(e.X)) { dragging = true; dragY = e.Y; dragStart = scroll; } }
    protected override void OnMouseUp(MouseEventArgs e) { dragging = false; }
    protected override void OnMouseLeave(EventArgs e) { hover = -1; Invalidate(); }
    protected override void OnMouseClick(MouseEventArgs e) { if (!OnScrollbar(e.X) && hover >= 0 && Activated != null) Activated(Items[hover]); }

    protected override void OnPaint(PaintEventArgs e) {
      var g = e.Graphics; Th.Hq(g); g.Clear(Th.Bg);
      using (var fName = Th.F(10.5f, false)) using (var fDesc = Th.F(8.5f, false)) using (var fKey = Th.Mono(8.5f)) using (var fTag = Th.F(7f, true)) using (var fBtn = Th.F(8f, true))
      for (int i = 0; i < Items.Count; i++) {
        float y = i * H - scroll; if (y + H < 0 || y > Height) continue;
        var c = Items[i]; var r = new RectangleF(0, y, Width - 16, H - 1);
        using (var b = new SolidBrush(i == hover && c.Available ? Th.RowHi : Th.Bg)) g.FillRectangle(b, r);
        using (var pen = new Pen(Th.Line)) g.DrawLine(pen, r.X, r.Bottom, r.Right, r.Bottom);
        // barra fina a esquerda quando ligado
        if (c.Kind == Kind.Toggle && c.Anim > 0.01f) using (var b = new SolidBrush(Color.FromArgb((int)(255 * c.Anim), Th.Accent))) g.FillRectangle(b, r.X, r.Y + 14, 2, H - 29);
        bool flash = (DateTime.Now - c.Flash).TotalMilliseconds < 350;
        float tx = r.X + 18;
        using (var b = new SolidBrush(c.Available ? Th.Text : Th.Muted)) g.DrawString(c.Name, fName, b, tx, r.Y + 11);
        float nameW = g.MeasureString(c.Name, fName).Width;
        if (c.Beta) {
          var tr = new RectangleF(tx + nameW + 4, r.Y + 14, 40, 15);
          using (var pen = new Pen(Th.Warn)) g.DrawRectangle(pen, tr.X, tr.Y, tr.Width, tr.Height);
          using (var b = new SolidBrush(Th.Warn)) { var s = g.MeasureString("TESTE", fTag); g.DrawString("TESTE", fTag, b, tr.X + (tr.Width - s.Width) / 2, tr.Y + 1); }
        }
        string desc = c.Available ? c.Desc : (c.NeedsCar && Bridge.Ready && Bridge.PedOk ? "Entre num veículo para usar" : "Aguardando o jogo");
        using (var b = new SolidBrush(c.Available ? Th.Sub : Th.Muted)) g.DrawString(desc, fDesc, b, tx + 1, r.Y + 34);

        // tecla
        float right = r.Right - (c.Kind == Kind.Toggle ? 74 : 104);
        if (!string.IsNullOrEmpty(c.Key)) {
          var ksz = g.MeasureString(c.Key, fKey);
          var kr = new RectangleF(right - ksz.Width - 14, r.Y + (H - 24) / 2f, ksz.Width + 12, 22);
          using (var pen = new Pen(Th.Line)) g.DrawRectangle(pen, kr.X, kr.Y, kr.Width, kr.Height);
          using (var b = new SolidBrush(Th.Sub)) g.DrawString(c.Key, fKey, b, kr.X + 6, kr.Y + 4);
        }
        if (c.Kind == Kind.Toggle) {
          var tr = new RectangleF(r.Right - 58, r.Y + (H - 20) / 2f, 40, 20);
          using (var p = Th.Round(tr, 10)) {
            Color track = Blend(Th.Line, Th.Accent, c.Anim);
            using (var b = new SolidBrush(c.Available || c.On ? track : Color.FromArgb(24, 24, 27))) g.FillPath(b, p);
          }
          float kx = tr.X + 3 + (tr.Width - 20) * c.Anim;
          using (var b = new SolidBrush(c.Available || c.On ? Th.Text : Th.Muted)) g.FillEllipse(b, kx, tr.Y + 3, 14, 14);
        } else {
          var br = new RectangleF(r.Right - 94, r.Y + (H - 26) / 2f, 76, 26);
          using (var b = new SolidBrush(flash ? Th.Accent : Th.Bg)) g.FillRectangle(b, br);
          using (var pen = new Pen(c.Available ? (flash ? Th.Accent : Th.Sub) : Th.Line)) g.DrawRectangle(pen, br.X, br.Y, br.Width, br.Height);
          using (var b = new SolidBrush(c.Available ? Th.Text : Th.Muted)) { var s = g.MeasureString("USAR", fBtn); g.DrawString("USAR", fBtn, b, br.X + (br.Width - s.Width) / 2, br.Y + (br.Height - s.Height) / 2); }
        }
      }
      // barra de rolagem
      if (MaxScroll > 0) {
        float vis = Height / (float)ContentHeight, th = Math.Max(30, Height * vis), ty = (Height - th) * (scroll / MaxScroll);
        using (var b = new SolidBrush(Th.Row)) g.FillRectangle(b, Width - 6, 0, 4, Height);
        using (var b = new SolidBrush(dragging ? Th.Sub : Th.Muted)) g.FillRectangle(b, Width - 6, ty, 4, th);
      }
    }
    static Color Blend(Color a, Color b, float t) { return Color.FromArgb((int)(a.R + (b.R - a.R) * t), (int)(a.G + (b.G - a.G) * t), (int)(a.B + (b.B - a.B) * t)); }
  }

  class MainForm : Form {
    [DllImport("user32")] static extern short GetAsyncKeyState(int vk);
    [DllImport("user32")] static extern bool ReleaseCapture();
    [DllImport("user32")] static extern IntPtr SendMessage(IntPtr h, int msg, int w, int l);
    protected override CreateParams CreateParams { get { var cp = base.CreateParams; cp.ClassStyle |= 0x20000; return cp; } } // sombra

    const int W = 900, Hh = 600, SideW = 210;
    readonly Timer timer = new Timer { Interval = 16 };
    readonly List<Cheat> all = new List<Cheat>();
    readonly string[] cats = { "Jogador", "Armas", "Veículo", "Polícia", "Mundo" };
    string cat = "Jogador";
    CheatList list; Panel side; Label header, headerSub;
    bool attached; string statusLine = "Procurando o jogo...", statusTitle = "Desconectado"; Color statusColor = Th.Bad;
    DateTime lastResolve = DateTime.MinValue, lastAttachTry = DateTime.MinValue;
    long hp;

    public MainForm() {
      Text = "Vicio City"; FormBorderStyle = FormBorderStyle.None; BackColor = Th.Bg;
      ClientSize = new Size(W, Hh); StartPosition = FormStartPosition.CenterScreen; DoubleBuffered = true;
      KeyPreview = true;
      try { using (var st = typeof(MainForm).Assembly.GetManifestResourceStream("VicioCity.ico")) if (st != null) Icon = new Icon(st); } catch { }

      Bridge.Open();
      BuildCheats();

      side = new Panel { Bounds = new Rectangle(0, 0, SideW, Hh), BackColor = Th.Side };
      typeof(Panel).GetProperty("DoubleBuffered", System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic).SetValue(side, true, null);
      side.Paint += PaintSide; side.MouseDown += Drag; side.MouseClick += SideClick;
      side.MouseMove += (s, e) => side.Cursor = (SideIndex(e.Location) >= 0 || SoundRect.Contains(e.Location)) ? Cursors.Hand : Cursors.Default;
      Controls.Add(side);

      header = new Label { Text = cat.ToUpper(), Font = Th.F(15f, true), ForeColor = Th.Text, AutoSize = true, Location = new Point(SideW + 28, 30), BackColor = Th.Bg };
      headerSub = new Label { Font = Th.F(8.5f, false), ForeColor = Th.Muted, AutoSize = true, Location = new Point(SideW + 30, 62), BackColor = Th.Bg };
      header.MouseDown += Drag; headerSub.MouseDown += Drag; MouseDown += Drag;
      Controls.Add(header); Controls.Add(headerSub);

      Controls.Add(MakeTopButton("✕", W - 44, () => Close()));
      Controls.Add(MakeTopButton("—", W - 84, () => WindowState = FormWindowState.Minimized));

      list = new CheatList { Bounds = new Rectangle(SideW + 12, 96, W - SideW - 24, Hh - 108), BackColor = Th.Bg };
      list.Activated += Activate;
      Controls.Add(list);
      ShowCat(cat);

      foreach (var c in all) if (c.Vk != 0) GetAsyncKeyState(c.Vk);
      timer.Tick += Tick; timer.Start();
    }

    Label MakeTopButton(string t, int x, Action a) {
      var l = new Label { Text = t, Font = Th.F(10f, false), ForeColor = Th.Muted, BackColor = Th.Bg, Bounds = new Rectangle(x, 10, 36, 30), TextAlign = ContentAlignment.MiddleCenter, Cursor = Cursors.Hand };
      l.MouseEnter += (s, e) => l.ForeColor = Th.Text; l.MouseLeave += (s, e) => l.ForeColor = Th.Muted; l.Click += (s, e) => a();
      return l;
    }
    void Drag(object s, MouseEventArgs e) { if (e.Button == MouseButtons.Left && (s != side || (SideIndex(e.Location) < 0 && !SoundRect.Contains(e.Location)))) { ReleaseCapture(); SendMessage(Handle, 0xA1, 0x2, 0); } }

    Cheat Add(string cat, string name, string desc, string key, int vk, Kind k) {
      var c = new Cheat { Cat = cat, Name = name, Desc = desc, Key = key, Vk = vk, Kind = k }; all.Add(c); return c;
    }
    Cheat Tog(string cat, string name, string desc, string key, int vk, int idx) {
      var c = Add(cat, name, desc, key, vk, Kind.Toggle); c.Toggled = on => Bridge.SetToggle(idx, on); c.Idx = idx; return c;
    }
    Cheat Btn(string cat, string name, string desc, string key, int vk, int cmd) {
      var c = Add(cat, name, desc, key, vk, Kind.Button); c.Pressed = () => Bridge.Command(cmd); return c;
    }

    // indices iguais ao trainervi.c (T_* e C_*)
    void BuildCheats() {
      Tog("Jogador", "Invencibilidade", "Tiro, queda, explosão e batida não tiram vida", "Insert", 0x2D, 0);
      Btn("Jogador", "Recuperar tudo", "Enche vida, colete e fôlego e limpa sangue e roupa molhada", "Home", 0x24, 0);
      Tog("Jogador", "Correr mais rápido", "Anda e corre com o dobro da velocidade", "Num 1", 0x61, 1);
      Tog("Jogador", "Super pulo", "Com isto ligado, aperte Espaço a pé para pular muito alto", "Num 2", 0x62, 2);
      Tog("Jogador", "Fôlego infinito", "Corre e nada sem cansar e não se afoga debaixo d'água", "Num 3", 0x63, 5);
      Tog("Jogador", "Não cai no chão", "Não é derrubado por batidas, tiros ou explosões", "", 0, 8);
      Tog("Jogador", "Invisível", "Seu personagem some da tela", "Num /", 0x6F, 7);
      Btn("Jogador", "Lançar para cima", "Joga você para o alto (ou o veículo, se estiver dirigindo)", "Num 7", 0x67, 6);
      Btn("Jogador", "Ir para o ponto do mapa", "Teleporta até o ponto marcado no mapa (20 s sem tomar dano)", "F6", 0x75, 7);
      Btn("Jogador", "Avançar 8 metros", "Teleporte curto para frente, atravessa paredes", "Num *", 0x6A, 20);

      Tog("Armas", "Munição infinita", "Não gasta bala e não precisa recarregar", "Num 8", 0x68, 3);
      Btn("Armas", "Encher munição", "Munição máxima de todos os tipos de arma", "Num 9", 0x69, 3);

      Car(Tog("Veículo", "Veículo indestrutível", "O veículo em que você estiver não amassa, não fura pneu e não explode", "Num 4", 0x64, 6), false);
      Car(Btn("Veículo", "Consertar veículo", "Deixa o veículo atual novo na hora", "Num 5", 0x65, 4), true);
      Car(Tog("Veículo", "Motor turbinado", "Muito mais força e aceleração", "Num 6", 0x66, 10), false);
      Car(Btn("Veículo", "Arrancada", "Empurrão para frente a 250 km/h", "Num +", 0x6B, 8), true);
      Car(Btn("Veículo", "Parar na hora", "Para o veículo instantaneamente", "Num -", 0x6D, 19), true);
      Car(Btn("Veículo", "Desvirar", "Coloca o veículo de pé sobre as rodas", "Num .", 0x6E, 9), true);
      Car(Tog("Veículo", "Cinto de segurança", "Não é arremessado do veículo nem cai da moto", "", 0, 9), false);
      Car(Tog("Veículo", "Veículo sem gravidade", "O veículo flutua", "", 0, 14), false);

      Btn("Polícia", "Aumentar procurado", "Mais uma estrela", "Page Up", 0x21, 1);
      Btn("Polícia", "Diminuir procurado", "Uma estrela a menos", "Page Down", 0x22, 2);
      Tog("Polícia", "Nunca procurado", "A polícia nunca vem atrás de você", "Delete", 0x2E, 4);

      Tog("Mundo", "Câmera lenta", "O jogo inteiro roda a 35% da velocidade", "F8", 0x77, 12);
      Btn("Mundo", "Manhã", "Muda a hora para 8:00", "", 0, 10);
      Btn("Mundo", "Tarde", "Muda a hora para 13:00", "", 0, 11);
      Btn("Mundo", "Pôr do sol", "Muda a hora para 19:00", "", 0, 12);
      Btn("Mundo", "Noite", "Muda a hora para 23:30", "", 0, 13);
      Btn("Mundo", "Sol", "Céu limpo", "", 0, 14);
      Btn("Mundo", "Chuva", "Tempo chuvoso", "", 0, 15);
      Btn("Mundo", "Neblina", "Neblina densa", "", 0, 16);
      Btn("Mundo", "Clima normal", "Devolve o clima para o jogo controlar", "", 0, 17);
    }
    static void Car(Cheat c, bool needsCar) { c.NeedsCar = needsCar; }

    void Activate(Cheat c) {
      if (!c.Available) { Sfx.Deny(); return; }
      if (c.Kind == Kind.Toggle) {
        c.On = !c.On; if (c.On) Sfx.On(); else Sfx.Off();
        if (c.Toggled != null) c.Toggled(c.On);
      } else { Sfx.Click(); c.Flash = DateTime.Now; if (c.Pressed != null) c.Pressed(); }
      UpdateHeader(); side.Invalidate(); list.Invalidate();
    }

    void ShowCat(string name) {
      cat = name; header.Text = name.ToUpper();
      list.Items = all.FindAll(c => c.Cat == name); list.ResetScroll();
      UpdateHeader(); list.Invalidate(); side.Invalidate();
    }
    void UpdateHeader() {
      int on = list.Items.FindAll(c => c.On).Count;
      headerSub.Text = list.Items.Count + " opções" + (on > 0 ? "   ·   " + on + " ligada" + (on > 1 ? "s" : "") : "");
    }

    Rectangle CatRect(int i) { return new Rectangle(0, 120 + i * 40, SideW, 38); }
    Rectangle SoundRect { get { return new Rectangle(16, Hh - 44, SideW - 32, 28); } }
    int SideIndex(Point p) { for (int i = 0; i < cats.Length; i++) if (CatRect(i).Contains(p)) return i; return -1; }
    void SideClick(object s, MouseEventArgs e) {
      int i = SideIndex(e.Location); if (i >= 0) { Sfx.Click(); ShowCat(cats[i]); return; }
      if (SoundRect.Contains(e.Location)) { Sfx.Enabled = !Sfx.Enabled; Sfx.Click(); side.Invalidate(); }
    }

    void PaintSide(object s, PaintEventArgs e) {
      var g = e.Graphics; Th.Hq(g);
      using (var pen = new Pen(Th.Line)) g.DrawLine(pen, SideW - 1, 0, SideW - 1, Hh);
      using (var f = Th.F(13f, true)) using (var b = new SolidBrush(Th.Text)) g.DrawString("VICIO", f, b, 22, 28);
      using (var f = Th.F(13f, true)) using (var b = new SolidBrush(Th.Accent)) g.DrawString("CITY", f, b, 22 + g.MeasureString("VICIO", Th.F(13f, true)).Width - 4, 28);
      using (var f = Th.F(8f, false)) using (var b = new SolidBrush(Th.Muted)) g.DrawString("GTA VI  ·  modo história", f, b, 24, 54);
      using (var f = Th.F(7.5f, true)) using (var b = new SolidBrush(Th.Muted)) g.DrawString("CATEGORIAS", f, b, 24, 98);
      for (int i = 0; i < cats.Length; i++) {
        var r = CatRect(i); bool sel = cats[i] == cat;
        if (sel) { using (var b = new SolidBrush(Th.RowHi)) g.FillRectangle(b, r); using (var b = new SolidBrush(Th.Accent)) g.FillRectangle(b, r.X, r.Y + 8, 3, r.Height - 16); }
        using (var f = Th.F(10f, sel)) using (var b = new SolidBrush(sel ? Th.Text : Th.Sub)) g.DrawString(cats[i], f, b, r.X + 24, r.Y + 9);
        int n = all.FindAll(c => c.Cat == cats[i] && c.On).Count;
        if (n > 0) using (var f = Th.Mono(8.5f)) using (var b = new SolidBrush(Th.Accent)) g.DrawString(n.ToString(), f, b, r.Right - 30, r.Y + 11);
      }
      // status do jogo
      float sy = Hh - 150;
      using (var pen = new Pen(Th.Line)) g.DrawLine(pen, 16, sy, SideW - 16, sy);
      using (var b = new SolidBrush(statusColor)) g.FillEllipse(b, 24, sy + 20, 7, 7);
      using (var f = Th.F(9f, true)) using (var b = new SolidBrush(Th.Text)) g.DrawString(statusTitle, f, b, 38, sy + 14);
      using (var f = Th.F(8f, false)) using (var b = new SolidBrush(Th.Sub)) g.DrawString(statusLine, f, b, new RectangleF(22, sy + 38, SideW - 40, 52));
      using (var pen = new Pen(Th.Line)) g.DrawLine(pen, 16, Hh - 54, SideW - 16, Hh - 54);
      using (var f = Th.F(8.5f, false)) using (var b = new SolidBrush(Th.Sub)) g.DrawString("Sons", f, b, SoundRect.X + 6, SoundRect.Y + 5);
      using (var f = Th.F(8.5f, true)) using (var b = new SolidBrush(Sfx.Enabled ? Th.Text : Th.Muted)) g.DrawString(Sfx.Enabled ? "LIGADOS" : "DESLIGADOS", f, b, SoundRect.Right - (Sfx.Enabled ? 58 : 76), SoundRect.Y + 5);
    }

    protected override void OnPaint(PaintEventArgs e) {
      base.OnPaint(e);
      using (var pen = new Pen(Th.Line)) e.Graphics.DrawRectangle(pen, 0, 0, Width - 1, Height - 1);
    }

    void SetStatus(string title, Color col, string line) {
      if (title == statusTitle && line == statusLine && col == statusColor) return;
      statusTitle = title; statusColor = col; statusLine = line; side.Invalidate();
    }

    void Tick(object s, EventArgs e) {
      foreach (var c in all) if (c.Vk != 0 && (GetAsyncKeyState(c.Vk) & 1) != 0) Activate(c);

      bool changed = list.Animate();
      foreach (var c in all) {
        float target = c.On ? 1f : 0f;
        if (Math.Abs(c.Anim - target) > 0.001f) { c.Anim += (target - c.Anim) * 0.3f; if (Math.Abs(c.Anim - target) < 0.01f) c.Anim = target; changed = true; }
        if ((DateTime.Now - c.Flash).TotalMilliseconds < 400) changed = true;
      }
      if (changed) list.Invalidate();

      if (!attached || !Mem.Alive) {
        if (attached) {
          attached = false; hp = 0;
          foreach (var c in all) c.On = false; Bridge.ResetForNewGame(); UpdateHeader(); list.Invalidate();
          SetStatus("Desconectado", Th.Bad, "O jogo fechou. Abra de novo pelo VODKA.");
        }
        if ((DateTime.Now - lastAttachTry).TotalSeconds < 2) return;
        lastAttachTry = DateTime.Now;
        if (!Mem.Attach()) { SetStatus("Desconectado", Th.Bad, "Abra o jogo pelo VODKA."); return; }
        if (!Game.Init()) { SetStatus("Aguardando", Th.Warn, "O jogo está carregando."); Mem.Detach(); return; }
        attached = true;
      }

      if ((DateTime.Now - lastResolve).TotalMilliseconds > 400) {
        lastResolve = DateTime.Now;
        // injeta (ou atualiza) a DLL uma vez por processo do jogo
        if (!Bridge.Ready && Bridge.InjectedPid != Mem.Proc.Id) {
          if (!Bridge.AnyReady) Bridge.ClearToggles();
          string err = Bridge.Inject(Mem.Proc.Id);
          if (err != null) { SetStatus("Erro", Th.Bad, err); return; }
        }
        foreach (var c in all) if (c.Idx >= 0) Bridge.SetToggle(c.Idx, c.On);
        bool ready = Bridge.Ready, ped = ready && Bridge.PedOk, veh = ped && Bridge.InVehicle;
        foreach (var c in all) c.Available = c.NeedsCar ? veh : ped;
        hp = Game.HealthComp();
        if (!ready) SetStatus("Carregando", Th.Warn, Bridge.Status.Length > 0 ? Bridge.Status : "Preparando os cheats dentro do jogo...");
        else if (!ped) SetStatus("Pronto", Th.Warn, "Esperando o personagem aparecer.");
        else {
          string l = hp != 0 ? string.Format("Vida {0:0} de {1:0}", Mem.F32(hp + 0x40), Mem.F32(hp + 0x38)) : "Personagem encontrado";
          int wl = Bridge.Wanted; l += "\n" + (wl == 0 ? "Sem estrelas" : wl + (wl == 1 ? " estrela" : " estrelas"));
          if (veh) l += "  ·  no veículo";
          SetStatus("Conectado", Th.Good, l);
        }
        list.Invalidate();
      }
    }

    protected override void OnFormClosing(FormClosingEventArgs e) {
      // desliga tudo: a DLL desfaz cada cheat no proximo quadro
      try { Bridge.ClearToggles(); System.Threading.Thread.Sleep(150); } catch { }
      base.OnFormClosing(e);
    }

    [STAThread] static void Main() { Application.EnableVisualStyles(); Application.Run(new MainForm()); }
  }
}

