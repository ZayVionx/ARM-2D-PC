$ErrorActionPreference = 'Stop'

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$pcenv      = Split-Path -Parent $scriptRoot
$root       = Split-Path -Parent $pcenv
$target     = if ($args.Count -gt 0) { $args[0].ToLowerInvariant() } else { 'help' }
$project    = if ($args.Count -gt 1) { $args[1].ToLowerInvariant() } else { 'example' }

$arm2dSrc             = Join-Path $root 'Arm-2D'
$srcTemplate          = Join-Path $arm2dSrc 'examples\[template][pc][vscode]'
$hostRoot             = Join-Path $pcenv 'arm2d_host'
$hostMakefile         = Join-Path $hostRoot 'Makefile'
$offlineRoot          = Join-Path $pcenv 'offline'
$runtimeRoot          = Join-Path $pcenv 'runtime'
$workRoot             = Join-Path $runtimeRoot 'work'
$workArm2d            = Join-Path $workRoot 'Arm-2D'
$workBuild            = Join-Path $workRoot 'build'
$workObj              = Join-Path $workRoot 'obj'
$workBuildMake        = '../../../pc-env/runtime/work/build'
$workObjMake          = '../../../pc-env/runtime/work/obj'
$pcenvTmp             = Join-Path $runtimeRoot 'tmp'
$wslDistroName        = 'Arm2D-PC'
$wslInstaller         = Join-Path $offlineRoot 'wsl\wsl.2.7.8.0.x64.msi'
$wslImage             = Join-Path $offlineRoot 'wsl\arm2d-ubuntu-24.04.tar'
$wslDistroDir         = Join-Path $runtimeRoot 'wsl-distro'
$workBuildProject     = Join-Path $workBuild $project
$workObjProject       = Join-Path $workObj $project
$workBuildMakeProject = "../../../pc-env/runtime/work/build/$project"
$workObjMakeProject   = "../../../pc-env/runtime/work/obj/$project"

$env:ROOT = $root
if (-not $env:ComSpec) {
    $env:ComSpec = Join-Path $env:SystemRoot 'System32\cmd.exe'
}

function Initialize-Environment {
    New-Item -ItemType Directory -Force -Path $pcenvTmp | Out-Null
    $env:TEMP = $pcenvTmp
    $env:TMP = $pcenvTmp
    $env:TMPDIR = $pcenvTmp
}

function Invoke-Tool {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [Parameter(ValueFromRemainingArguments = $true)][string[]]$ToolArgs
    )

    & $FilePath @ToolArgs
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

function ConvertTo-WslPath {
    param([Parameter(Mandatory = $true)][string]$Path)

    $resolved = (Resolve-Path -LiteralPath $Path).Path -replace '\\','/'
    if ($resolved -match '^([A-Za-z]):/(.*)$') {
        return "/mnt/$($Matches[1].ToLowerInvariant())/$($Matches[2])"
    }

    return $resolved
}

function Quote-Bash {
    param([Parameter(Mandatory = $true)][string]$Text)
    return "'" + $Text.Replace("'", "'\''") + "'"
}

function Ensure-WslDistro {
    if (-not (Get-Command wsl.exe -ErrorAction SilentlyContinue)) {
        Write-Host "ERROR: wsl.exe not found. Install $wslInstaller first."
        exit 1
    }

    if (-not (Test-Path -LiteralPath $wslImage)) {
        Write-Host "ERROR: $wslImage not found."
        exit 1
    }

    $distros = @(& wsl.exe --list --quiet) |
        ForEach-Object { ($_ -replace "`0", '').Trim() } |
        Where-Object { $_ }

    if ($distros -contains $wslDistroName) {
        return
    }

    Write-Host "Importing WSL distro: $wslDistroName"
    New-Item -ItemType Directory -Force -Path $wslDistroDir | Out-Null

    & wsl.exe --import $wslDistroName $wslDistroDir $wslImage --version 2
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

function Invoke-WslCommand {
    param([Parameter(Mandatory = $true)][string]$Command)

    Ensure-WslDistro
    & wsl.exe -d $wslDistroName -- bash -lc $Command
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

function Invoke-WslExampleBuild {
    $template = Quote-Bash (ConvertTo-WslPath $srcTemplate)
    Invoke-WslCommand "cd $template && rm -rf obj build && make"
}

function Invoke-WslExampleRun {
    $template = Quote-Bash (ConvertTo-WslPath $srcTemplate)
    Invoke-WslCommand "cd $template && rm -rf obj build && make && ./build/arm_2d"
}

function Invoke-WslGuiBuild {
    $template = Quote-Bash (ConvertTo-WslPath $srcTemplate)
    $hostMakefileWsl = ConvertTo-WslPath $hostMakefile
    $buildDir = '../../../pc-env/runtime/work/build/gui'
    $objDir = '../../../pc-env/runtime/work/obj/gui'

    Invoke-WslCommand "cd $template && rm -rf $buildDir $objDir && mkdir -p $buildDir $objDir && make -f '$hostMakefileWsl' BUILD_DIR=$buildDir OBJ_DIR=$objDir"
}

function Invoke-WslGuiRun {
    $template = Quote-Bash (ConvertTo-WslPath $srcTemplate)
    $hostMakefileWsl = ConvertTo-WslPath $hostMakefile
    $buildDir = '../../../pc-env/runtime/work/build/gui'
    $objDir = '../../../pc-env/runtime/work/obj/gui'

    Invoke-WslCommand "cd $template && rm -rf $buildDir $objDir && mkdir -p $buildDir $objDir && make -f '$hostMakefileWsl' BUILD_DIR=$buildDir OBJ_DIR=$objDir && ../../../pc-env/runtime/work/build/gui/arm_2d"
}

function Invoke-Check {
    Initialize-Environment

    Write-Host "PCENV=$pcenv"
    Write-Host "ROOT=$root"
    Write-Host "ARM2D_SRC=$arm2dSrc"
    Write-Host ''

    if (-not (Test-Path -LiteralPath (Join-Path $arm2dSrc 'README.md'))) {
        Write-Host 'ERROR: Arm-2D not found. Keep pc-env and Arm-2D as sibling folders.'
        exit 1
    }

    if (-not (Test-Path -LiteralPath (Join-Path $srcTemplate 'Makefile'))) {
        Write-Host 'ERROR: ARM-2D PC template Makefile not found.'
        exit 1
    }

    if (-not (Get-Command wsl.exe -ErrorAction SilentlyContinue)) {
        Write-Host 'ERROR: wsl.exe not found.'
        exit 1
    }

    Ensure-WslDistro

    Write-Host ''
    Write-Host 'WSL build environment OK.'
}

function Invoke-Build {
    if ($project -eq 'example') {
        Invoke-WslExampleBuild
        return
    }

    if ($project -eq 'gui') {
        Invoke-WslGuiBuild
        return
    }

    Write-Host "ERROR: unknown project '$project'. Use 'example' or 'gui'."
    exit 1
}

function Remove-Tree {
    param([Parameter(Mandatory = $true)][string]$Path)

    if (Test-Path -LiteralPath $Path) {
        Remove-Item -LiteralPath $Path -Recurse -Force
    }
}

function Invoke-Clean {
    Write-Host 'Cleaning PC environment build outputs...'

    Remove-Tree $workBuild
    Remove-Tree $workObj
    Remove-Tree $workArm2d
    Remove-Tree (Join-Path $srcTemplate 'build')
    Remove-Tree (Join-Path $srcTemplate 'obj')

    Write-Host 'Clean done.'
}

function Invoke-Sync {
    Initialize-Environment
    New-Item -ItemType Directory -Force -Path $workRoot | Out-Null
    robocopy $arm2dSrc $workArm2d /E /XD documentation .git
    if ($LASTEXITCODE -ge 8) {
        exit $LASTEXITCODE
    }
    exit 0
}

function Invoke-Run {
    if ($project -eq 'example') {
        Invoke-WslExampleRun
        return
    }

    if ($project -eq 'gui') {
        Invoke-WslGuiRun
        return
    }

    Write-Host "ERROR: unknown project '$project'. Use 'example' or 'gui'."
    exit 1
}

Set-Location -LiteralPath $root

switch ($target) {
    'check' { Invoke-Check }
    'build' { Invoke-Build }
    'run' { Invoke-Run }
    'clean' { Invoke-Clean }
    'sync' { Invoke-Sync }
    'rebuild' {
        Invoke-Clean
        Invoke-Build
    }
    default {
        Write-Host 'Available commands:'
        Write-Host '  make check'
        Write-Host '  make build [example|gui]'
        Write-Host '  make run [example|gui]'
        Write-Host '  make clean'
        Write-Host '  make rebuild [example|gui]'
        exit 0
    }
}
