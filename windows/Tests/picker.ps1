param([Parameter(Mandatory)][string]$Exe)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class Picker {
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr window, int id);
  [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr window, int command);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)]
  public static extern IntPtr FindWindowEx(IntPtr parent, IntPtr after, string name, string title);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)]
  public static extern IntPtr SendMessage(IntPtr window, int msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr window, int msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, IntPtr process);
  [DllImport("user32.dll")] static extern bool GetGUIThreadInfo(uint thread, ref GuiInfo info);
  [StructLayout(LayoutKind.Sequential)] struct GuiInfo {
    public int size, flags;
    public IntPtr active, focus, capture, menuOwner, moveSize, caret;
    public int left, top, right, bottom;
  }
  public static bool InMenu(IntPtr window) {
    var info = new GuiInfo { size = Marshal.SizeOf(typeof(GuiInfo)) };
    return GetGUIThreadInfo(GetWindowThreadProcessId(window, IntPtr.Zero), ref info)
      && (info.flags & 4) != 0 && info.menuOwner == window;
  }
  public static IntPtr OwnedWindow(IntPtr owner, string name) {
    IntPtr child = IntPtr.Zero;
    while ((child = FindWindowEx(IntPtr.Zero, child, name, null)) != IntPtr.Zero)
      if (GetWindow(child, 4) == owner) return child;
    return IntPtr.Zero;
  }
}
"@
$picker = Start-Process $Exe -ArgumentList 'https://example.org/' -WindowStyle Hidden -PassThru
try {
  if (!$picker.WaitForInputIdle(10000)) { throw 'Picker startup timed out' }
  $picker.Refresh()
  $window = $picker.MainWindowHandle
  if (!$window.ToInt64()) { throw 'Missing picker' }
  $tip = [Picker]::OwnedWindow($window, 'tooltips_class32')
  # TTM_GETTOOLCOUNT
  if ([Picker]::SendMessage($tip, 0x40d, 0, 0).ToInt64() -lt 1) { throw 'No browser tooltips' }
  $edit = [Picker]::GetDlgItem($window, 12)
  [void][Picker]::SendMessage($edit, 0xb1, 2, 5) # EM_SETSEL
  [void][Picker]::SendMessage($window, 0x7e, 0, 0) # WM_DISPLAYCHANGE
  $edit = [Picker]::GetDlgItem($window, 12)
  if ([Picker]::SendMessage($edit, 0xb0, 0, 0).ToInt64() -ne 0x50002) { throw 'Selection lost' }
  [void][Picker]::PostMessage($window, 0x104, 0x79, 0) # WM_SYSKEYDOWN, F10
  $opened = [Threading.SpinWait]::SpinUntil([Func[bool]]{
    [Picker]::InMenu($window)
  }, 3000)
  if (!$opened) { throw 'F10 menu missing' }
  'Picker checks passed'
} finally {
  if (!$picker.HasExited) {
    [void][Picker]::PostMessage($picker.MainWindowHandle, 0x1f, 0, 0) # WM_CANCELMODE
    [void]$picker.CloseMainWindow()
    if (!$picker.WaitForExit(3000)) { $picker.Kill() }
  }
}
