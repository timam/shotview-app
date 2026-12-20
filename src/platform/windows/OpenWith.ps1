# Opt-in, per-user development registration. Leave the default handler untouched.
param(
    [Parameter(Mandatory)][string]$Executable,
    [switch]$Unregister
)

$ErrorActionPreference = 'Stop'
$path = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Executable)
if ([IO.Path]::GetFileName($path) -ne 'ShotView.exe' -or
    (!$Unregister -and !(Test-Path -LiteralPath $path -PathType Leaf))) {
    throw 'Specify the full path to ShotView.exe.'
}
$command = '"{0}" -- "%1"' -f $path
$classes = 'HKCU:\Software\Classes'
$id = 'SyncShot.ShotView.Photo'
$handler = "$classes\$id"
$extensions = 'jpg jpeg jpe jfif png apng bmp gif webp tif tiff avif heic heif hif arw cr2 cr3 dng nef nrw orf pef raf raw rw2 sr2 srw 3fr erf iiq kdc mos mrw x3f crw dcr fff mdc ori rwl srf sti gpr' -split ' '

if (Test-Path -LiteralPath $handler) {
    $current = (Get-Item -LiteralPath "$handler\shell\open\command").GetValue('')
    if ($current -ne $command) {
        throw 'Another ShotView installation owns this handler. Unregister that installation first.'
    }
} elseif ($Unregister) {
    return
} else {
    New-Item -Path "$handler\shell\open\command" -Force -Value $command | Out-Null
    Set-Item -LiteralPath $handler -Value 'ShotView Photo'
}

foreach ($ext in $extensions) {
    $key = "$classes\.$ext\OpenWithProgids"
    if ($Unregister) {
        if ((Test-Path -LiteralPath $key) -and (Get-Item -LiteralPath $key).GetValueNames().Contains($id)) {
            Remove-ItemProperty -LiteralPath $key -Name $id
        }
    } else {
        if (!(Test-Path -LiteralPath $key)) {
            New-Item -Path $key -Force | Out-Null
        }
        New-ItemProperty -LiteralPath $key -Name $id -PropertyType String -Value '' -Force | Out-Null
    }
}
if ($Unregister) {
    Remove-Item -LiteralPath $handler -Recurse
}
