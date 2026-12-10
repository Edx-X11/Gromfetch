<#
  gromfetch installer for Windows / Windows Terminal (no admin needed)

  What it does:
    1. Copies gromfetch.exe to %LOCALAPPDATA%\Programs\gromfetch and adds that folder to your PATH
    2. Shows gromfetch when a PowerShell tab opens (only for PowerShell versions allowed to load a profile)
    3. Adds a "gromfetch" profile with a Blood Moon colour scheme to Windows Terminal

  Run it by double-clicking install.cmd, or from PowerShell:
    irm https://github.com/Edx-X11/Gromfetch/releases/latest/download/install.ps1 | iex
  Remove it with uninstall.cmd, or:  .\install.ps1 -Uninstall
#>
param([switch]$Uninstall, [switch]$NoProfile)

$ErrorActionPreference = 'Stop'
$Dir      = Join-Path $env:LOCALAPPDATA 'Programs\gromfetch'
$Exe      = Join-Path $Dir 'gromfetch.exe'
$Url      = 'https://github.com/Edx-X11/Gromfetch/releases/latest/download/gromfetch-windows-x86_64.exe'
$FragDir  = Join-Path $env:LOCALAPPDATA 'Microsoft\Windows Terminal\Fragments\gromfetch'
$Docs     = [Environment]::GetFolderPath('MyDocuments')   # follows OneDrive folder redirection
$Marker   = '# gromfetch: added by the gromfetch installer'
$HookLine = 'if (Get-Command gromfetch -ErrorAction SilentlyContinue) { gromfetch }'

# PowerShell 7 (pwsh) and Windows PowerShell 5.1 keep separate profiles
$Shells = @(
    @{ Name = 'PowerShell 7';       Exe = 'pwsh.exe';       Profile = Join-Path $Docs 'PowerShell\Microsoft.PowerShell_profile.ps1' },
    @{ Name = 'Windows PowerShell'; Exe = 'powershell.exe'; Profile = Join-Path $Docs 'WindowsPowerShell\Microsoft.PowerShell_profile.ps1' }
)

function Say($msg) { Write-Host "  $msg" }

function Remove-Hook($path) {
    if (-not (Test-Path $path)) { return }
    $lines = @(Get-Content -LiteralPath $path)
    $kept  = @($lines | Where-Object { $_ -ne $Marker -and $_ -ne $HookLine })
    if ($kept.Count -ne $lines.Count) {
        Set-Content -LiteralPath $path -Value $kept
        Say "Removed the gromfetch line from $path"
    }
}

function Set-UserPath([string[]]$parts) {
    [Environment]::SetEnvironmentVariable('Path', (($parts | Where-Object { $_ }) -join ';'), 'User')
}

Write-Host ""
Write-Host "  gromfetch for Windows" -ForegroundColor Magenta
Write-Host ""

# ------------------------------------------------------------------ uninstall
if ($Uninstall) {
    foreach ($s in $Shells) { Remove-Hook $s.Profile }
    $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
    if ($userPath) { Set-UserPath ($userPath -split ';' | Where-Object { $_.TrimEnd('\') -ne $Dir }) }
    if (Test-Path $FragDir) { Remove-Item -LiteralPath $FragDir -Recurse -Force; Say 'Removed the Windows Terminal profile' }
    if (Test-Path $Dir)     { Remove-Item -LiteralPath $Dir -Recurse -Force;     Say "Removed $Dir" }
    Write-Host ""; Say 'gromfetch is uninstalled.'
    return
}

# --------------------------------------------------------------- 1. the .exe
New-Item -ItemType Directory -Force -Path $Dir | Out-Null
$local = $null
if ($PSScriptRoot) {
    foreach ($n in 'gromfetch.exe', 'gromfetch-windows-x86_64.exe') {
        $p = Join-Path $PSScriptRoot $n
        if (Test-Path $p) { $local = $p; break }
    }
}
if ($local) {
    Copy-Item -LiteralPath $local -Destination $Exe -Force
    Say "Installed gromfetch.exe to $Dir"
} else {
    Say 'Downloading the latest gromfetch.exe from GitHub...'
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest -Uri $Url -OutFile $Exe -UseBasicParsing
    Say "Installed gromfetch.exe to $Dir"
}
Unblock-File -LiteralPath $Exe -ErrorAction SilentlyContinue

# --------------------------------------------------------------- 2. the PATH
$userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
$parts = @(); if ($userPath) { $parts = $userPath -split ';' }
if (-not ($parts | Where-Object { $_.TrimEnd('\') -eq $Dir })) {
    Set-UserPath ($parts + $Dir)
    Say 'Added gromfetch to your PATH (new terminals will see it)'
}
if (-not (($env:Path -split ';') -contains $Dir)) { $env:Path = "$env:Path;$Dir" }

# ------------------------------------------- 3. show gromfetch in new tabs
if (-not $NoProfile) {
    # install.cmd's one-run "-ExecutionPolicy Bypass" is passed to child processes through this
    # variable; clear it so each shell reports the policy it really uses when a tab opens
    Remove-Item Env:PSExecutionPolicyPreference -ErrorAction SilentlyContinue
    foreach ($s in $Shells) {
        $shellExe = Get-Command $s.Exe -ErrorAction SilentlyContinue
        if (-not $shellExe) { continue }
        # Only touch a profile that this shell is actually allowed to run; never change the policy
        $policy = (& $shellExe.Source -NoLogo -NoProfile -Command 'Get-ExecutionPolicy' 2>$null | Out-String).Trim()
        if ($policy -in 'Restricted', 'AllSigned') {
            Say "$($s.Name): skipped the startup line (its script policy is '$policy'); the Windows Terminal profile below still works"
            continue
        }
        Remove-Hook $s.Profile   # no duplicates when re-installing
        New-Item -ItemType Directory -Force -Path (Split-Path $s.Profile) | Out-Null
        Add-Content -LiteralPath $s.Profile -Value @('', $Marker, $HookLine)
        Say "$($s.Name): gromfetch will show when a new tab opens"
    }
}

# ------------------------------------- 4. Windows Terminal profile + scheme
$shellForProfile = if (Get-Command pwsh.exe -ErrorAction SilentlyContinue) { 'pwsh.exe' } else { 'powershell.exe' }
$fragment = [ordered]@{
    profiles = @([ordered]@{
        guid        = '{6f0d6d2e-5b4a-4c1e-9d3f-2a7e0b9c1d42}'
        name        = 'gromfetch'
        commandline = "$shellForProfile -NoLogo -NoExit -Command `"& '%LOCALAPPDATA%\Programs\gromfetch\gromfetch.exe'`""
        colorScheme = 'Blood Moon'
        icon        = "$([char]0xD83C)$([char]0xDF15)"   # full moon emoji
        hidden      = $false
    })
    schemes = @([ordered]@{
        name = 'Blood Moon'
        background = '#1B1418'; foreground = '#E8D3D6'; cursorColor = '#E6A3A0'; selectionBackground = '#D98A8F'
        black  = '#2A1F25'; brightBlack  = '#5A4550'
        red    = '#C9545D'; brightRed    = '#E07A82'
        green  = '#8FAE8B'; brightGreen  = '#A9C7A4'
        yellow = '#D8A66A'; brightYellow = '#ECC48E'
        blue   = '#8A8FB8'; brightBlue   = '#A9ADD0'
        purple = '#B88CAA'; brightPurple = '#D4A9C6'
        cyan   = '#8FB3B0'; brightCyan   = '#ACD0CC'
        white  = '#E8D3D6'; brightWhite  = '#F6EBEC'
    })
}
New-Item -ItemType Directory -Force -Path $FragDir | Out-Null
$json = $fragment | ConvertTo-Json -Depth 5
[IO.File]::WriteAllText((Join-Path $FragDir 'gromfetch.json'), $json, (New-Object Text.UTF8Encoding $false))
Say 'Added a "gromfetch" profile + Blood Moon colours to Windows Terminal (open the tab dropdown)'

# ------------------------------------------------------------------- done
Write-Host ""
& $Exe
Write-Host ""
Say 'Done! Open a new Windows Terminal tab to see it, or just type: gromfetch'
Say 'To remove it later, run uninstall.cmd'
