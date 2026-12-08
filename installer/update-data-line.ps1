# Merge rules for the DOS folder line in open-yeager.cfg.
# installer/openyeager.iss WriteDataConfig and RememberedDataPath follow these rules.
# Run: pwsh installer/update-data-line.ps1

function Get-RememberedDataPath {
    param([string[]]$Lines)
    $found = ''
    foreach ($raw in $Lines) {
        $line = $raw.Trim()
        if ($line.Length -eq 0 -or $line.StartsWith('#')) { continue }
        $eq = $line.IndexOf('=')
        if ($eq -lt 1) { continue }
        $key = $line.Substring(0, $eq).Trim()
        if ($key -ne 'data') { continue }
        $value = $line.Substring($eq + 1).Trim()
        if ($value.Length -ge 2 -and $value.StartsWith('"') -and $value.EndsWith('"')) {
            $value = $value.Substring(1, $value.Length - 2)
        }
        $found = $value
    }
    return $found
}

function Update-DataLine {
    param([string[]]$Lines, [string]$DataPath)
    $replaced = $false
    $out = New-Object System.Collections.Generic.List[string]
    foreach ($raw in $Lines) {
        $trimmed = $raw.Trim()
        $eq = $trimmed.IndexOf('=')
        $isData = $false
        if ($trimmed.Length -gt 0 -and $eq -gt 0 -and -not $trimmed.StartsWith('#')) {
            $key = $trimmed.Substring(0, $eq).Trim()
            if ($key -eq 'data') { $isData = $true }
        }
        if ($isData) {
            $out.Add("data=$DataPath")
            $replaced = $true
        } else {
            $out.Add($raw)
        }
    }
    if (-not $replaced) {
        if ($out.Count -eq 0) {
            $out.Add('# Open Yeager data folder. Leave data empty to fly the built-in Arrow.')
        }
        $out.Add("data=$DataPath")
    }
    return ,$out.ToArray()
}

function Assert-Same {
    param($Actual, $Expected, [string]$Name)
    $left = ($Actual -join "`n")
    $right = ($Expected -join "`n")
    if ($left -ne $right) {
        Write-Error "$Name`n--- actual ---`n$left`n--- expected ---`n$right"
        exit 1
    }
}

$sample = @(
    '# Open Yeager settings. data is your DOS v1.0 folder. invert_pitch 1 flips stick-back.',
    'data=C:\Games\Old',
    'invert_pitch=1',
    'invert_pitch_keyboard=1',
    'invert_pitch_gamepad=0',
    'invert_pitch_stick=1',
    'future_key=keep-me'
)
$updated = Update-DataLine -Lines $sample -DataPath 'D:\Yeager\DOS v1.0'
Assert-Same $updated @(
    '# Open Yeager settings. data is your DOS v1.0 folder. invert_pitch 1 flips stick-back.',
    'data=D:\Yeager\DOS v1.0',
    'invert_pitch=1',
    'invert_pitch_keyboard=1',
    'invert_pitch_gamepad=0',
    'invert_pitch_stick=1',
    'future_key=keep-me'
) 'replace data and keep every other line'

$noData = @(
    'invert_pitch=1',
    'invert_pitch_keyboard=1'
)
$appended = Update-DataLine -Lines $noData -DataPath 'C:\Games\Yeager'
Assert-Same $appended @(
    'invert_pitch=1',
    'invert_pitch_keyboard=1',
    'data=C:\Games\Yeager'
) 'append data when the key is missing'

$fresh = Update-DataLine -Lines @() -DataPath 'C:\Games\Yeager'
if ($fresh.Length -ne 2 -or $fresh[1] -ne 'data=C:\Games\Yeager') {
    Write-Error 'a new file should be a comment plus data='
    exit 1
}

if ((Get-RememberedDataPath -Lines $sample) -ne 'C:\Games\Old') {
    Write-Error 'remembered path should be the last data= value'
    exit 1
}
$quoted = @('data="C:\Games\Yeager"')
if ((Get-RememberedDataPath -Lines $quoted) -ne 'C:\Games\Yeager') {
    Write-Error 'quoted data path should be unwrapped for the edit box'
    exit 1
}
$later = @('data=C:\First', 'data=C:\Second')
if ((Get-RememberedDataPath -Lines $later) -ne 'C:\Second') {
    Write-Error 'the last data= line is the one the game reads'
    exit 1
}

Write-Output 'update-data-line: ok'
