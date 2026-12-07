# Picks a file in FRG Hub's open dialog. It finds the dialog by its title and process, puts the path into the
# File name field (control 1148) with WM_SETTEXT and presses Open (control 1) with WM_COMMAND. Only window messages
# to the dialog: no keys are typed and no window is brought to the front, so no other program is touched.
# (.NET UI Automation does not see the File name field of this dialog, so it is not used for that part.)
#   powershell -File pick.ps1 -ProcessId <frg-hub pid> -File <full path> [-Title "Choose your shader file"]
param([int]$ProcessId, [string]$File, [string]$Title = 'Choose your shader file')
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
Add-Type @"
using System; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Text;
public class Dlg {
  delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, EnumProc f, IntPtr l);
  [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, string l);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public static List<IntPtr> Under(IntPtr p) { var r = new List<IntPtr>(); EnumChildWindows(p, (h, l) => { r.Add(h); return true; }, IntPtr.Zero); return r; }
  public static IntPtr ById(IntPtr p, int id) { foreach (var h in Under(p)) if (GetDlgCtrlID(h) == id) return h; return IntPtr.Zero; }
  public static IntPtr EditIn(IntPtr p) { var s = new StringBuilder(64);
    foreach (var h in Under(p)) { s.Clear(); GetClassName(h, s, 64); if (s.ToString() == "Edit") return h; } return IntPtr.Zero; }
}
"@
$A = [System.Windows.Automation.AutomationElement]
$cond = New-Object System.Windows.Automation.AndCondition(
  (New-Object System.Windows.Automation.PropertyCondition($A::NameProperty, $Title)),
  (New-Object System.Windows.Automation.PropertyCondition($A::ProcessIdProperty, $ProcessId)))
$win = $null
for ($i = 0; $i -lt 80 -and -not $win; $i++) {
  $win = $A::RootElement.FindFirst([System.Windows.Automation.TreeScope]::Children, $cond)
  if (-not $win) { Start-Sleep -Milliseconds 250 }
}
if (-not $win) { Write-Output "no dialog '$Title' of process $ProcessId"; exit 3 }
$dlg = [IntPtr]$win.Current.NativeWindowHandle
$edit = [IntPtr]::Zero
for ($i = 0; $i -lt 40 -and $edit -eq [IntPtr]::Zero; $i++) {   # the dialog builds its controls after it shows
  $box = [Dlg]::ById($dlg, 1148)
  if ($box -ne [IntPtr]::Zero) { $edit = [Dlg]::EditIn($box) }
  if ($edit -eq [IntPtr]::Zero) { Start-Sleep -Milliseconds 250 }
}
if ($edit -eq [IntPtr]::Zero) { Write-Output 'no File name field (1148)'; exit 4 }
[void][Dlg]::SendMessage($edit, 0x000C, [IntPtr]::Zero, $File)          # WM_SETTEXT
$ok = [Dlg]::ById($dlg, 1)
if ($ok -eq [IntPtr]::Zero) { Write-Output 'no Open button (1)'; exit 5 }
[void][Dlg]::PostMessage($dlg, 0x0111, [IntPtr]1, $ok)                   # WM_COMMAND: IDOK, BN_CLICKED, from the Open button
Write-Output "picked $File"
