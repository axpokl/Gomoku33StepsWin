param([switch]$Check)
$ErrorActionPreference='Stop'
$base=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Add-Type -AssemblyName System.IO.Compression.FileSystem
$z=[IO.Compression.ZipFile]::OpenRead((Join-Path $base 'map/original/rapfi_raw.zip'))
try {
    $entry=$z.GetEntry('map/history/00_rapfi_raw.csv')
    if (!$entry) { throw 'Missing original CSV' }
    $s=$entry.Open()
    $proc=[Diagnostics.Process]::new()
    $proc.StartInfo.WorkingDirectory=$base
    $proc.StartInfo.FileName=Join-Path $base 'prune85.exe'
    if ($Check) { $proc.StartInfo.Arguments='--check' }
    $proc.StartInfo.UseShellExecute=$false
    $proc.StartInfo.RedirectStandardInput=$true
    [void]$proc.Start()
    try { $s.CopyTo($proc.StandardInput.BaseStream) }
    finally { $proc.StandardInput.Close(); $s.Dispose(); $proc.WaitForExit() }
    if ($proc.ExitCode) { throw "prune85 failed with exit code $($proc.ExitCode)" }
} finally { $z.Dispose() }
