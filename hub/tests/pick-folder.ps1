# Phase 6 copy of hub/tests/pick.ps1 for the FOLDER dialog: there the "Folder:" field is an Edit with id 1152 directly
# under the dialog (the file dialog's 1148 is not there), and the button with id 1 is "Select Folder". Only window
# messages to the dialog: no keys are typed and no window is brought to the front.
#   powershell -File pick-folder.ps1 -ProcessId <frg-hub pid> -Folder <full path> [-Title "Choose your course folder"]
param([int]$ProcessId, [string]$Folder, [string]$Title = 'Choose your course folder')
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
Add-Type @"
using System; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Text;
public class DlgF {
  delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, EnumProc f, IntPtr l);
  [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, string l);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public static IntPtr ById(IntPtr p, int id) { IntPtr r = IntPtr.Zero; EnumChildWindows(p, (h, l) => { if (GetDlgCtrlID(h) == id) { r = h; return false; } return true; }, IntPtr.Zero); return r; }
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
for ($i = 0; $i -lt 40 -and $edit -eq [IntPtr]::Zero; $i++) { $edit = [DlgF]::ById($dlg, 1152); if ($edit -eq [IntPtr]::Zero) { Start-Sleep -Milliseconds 250 } }
if ($edit -eq [IntPtr]::Zero) { Write-Output 'no Folder field (1152)'; exit 4 }
[void][DlgF]::SendMessage($edit, 0x000C, [IntPtr]::Zero, $Folder)        # WM_SETTEXT
$ok = [DlgF]::ById($dlg, 1)
if ($ok -eq [IntPtr]::Zero) { Write-Output 'no Select Folder button (1)'; exit 5 }
[void][DlgF]::PostMessage($dlg, 0x0111, [IntPtr]1, $ok)                  # WM_COMMAND: IDOK, BN_CLICKED, from the button
# A typed folder path makes the dialog go INTO that folder (the field empties, the dialog stays open). A second press of
# Select Folder, with the field empty, then picks the folder the dialog shows. Pressed only if the dialog shows it, and
# again each second until the dialog has closed: a press while it is still going into the folder does nothing (the
# dialog opens in the folder it last gave, so a second run of a test is in it already).
$presses = 1
for ($i = 0; $i -lt 40; $i++) {
  Start-Sleep -Milliseconds 250
  $w = $A::RootElement.FindFirst([System.Windows.Automation.TreeScope]::Children, $cond)
  if (-not $w) { Write-Output "picked $Folder ($presses presses)"; exit 0 }
  $addr = $w.FindFirst([System.Windows.Automation.TreeScope]::Descendants,
    (New-Object System.Windows.Automation.PropertyCondition($A::NameProperty, "Address: $Folder")))
  if ($addr -and ($i % 4) -eq 3) {
    [void][DlgF]::PostMessage($dlg, 0x0111, [IntPtr]1, $ok)
    $presses++
  }
}
Write-Output "the dialog is still open and does not show $Folder"; exit 6
