$p = 0; $f = 0
foreach ($x in Get-ChildItem 'tests\*.cht') {
  $b = [IO.Path]::ChangeExtension($x.FullName, $null)
  $s = New-Object Diagnostics.ProcessStartInfo
  $s.FileName = (Join-Path (Get-Location) 'chatty.exe')
  $s.Arguments = '"' + $x.FullName + '"'
  $s.UseShellExecute = $false
  $s.RedirectStandardInput = $true
  $s.RedirectStandardOutput = $true
  $s.RedirectStandardError = $true
  $r = New-Object Diagnostics.Process
  $r.StartInfo = $s
  [void]$r.Start()
  if (Test-Path ($b + 'in')) { $r.StandardInput.Write([IO.File]::ReadAllText($b + 'in')) }
  $r.StandardInput.Close()
  $o = $r.StandardOutput.ReadToEnd()
  $e = $r.StandardError.ReadToEnd()
  $r.WaitForExit()
  $a = ((($o + $e) -replace "`r`n", "`n")).TrimEnd("`n")
  $v = ([IO.File]::ReadAllText($b + 'out') -replace "`r`n", "`n").TrimEnd("`n")
  $w = if ($x.Name.StartsWith('err_')) { 1 } else { 0 }
  if ($a -ceq $v -and $r.ExitCode -eq $w) { Write-Host ('PASS  tests/' + $x.Name); $p++ } else { Write-Host ('FAIL  tests/' + $x.Name); $f++ }
}
Write-Host ("$p passed, $f failed")



