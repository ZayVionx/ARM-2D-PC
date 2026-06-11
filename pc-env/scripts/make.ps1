$ErrorActionPreference = 'Stop'

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$pcenv = Split-Path -Parent $scriptRoot
$root = Split-Path -Parent $pcenv
$target = if ($args.Count -gt 0) { $args[0].ToLowerInvariant() } else { 'help' }

$arm2dSrc = Join-Path $root 'Arm-2D'
$srcTemplate = Join-Path $arm2dSrc 'examples\[template][pc][vscode]'
$mingw32Bin = Join-Path $pcenv 'tools\mingw32\bin'
$makeExe = Join-Path $mingw32Bin 'mingw32-make.exe'
$workRoot = Join-Path $pcenv 'work'
$workArm2d = Join-Path $workRoot 'Arm-2D'
$workBuild = Join-Path $workRoot 'build'
$workObj = Join-Path $workRoot 'obj'
$workBuildMake = '../../../pc-env/work/build'
$workObjMake = '../../../pc-env/work/obj'
$pcenvTmp = Join-Path $pcenv 'tmp'

$env:ROOT = $root
if (-not $env:ComSpec) {
    $env:ComSpec = Join-Path $env:SystemRoot 'System32\cmd.exe'
}

function Initialize-Environment {
    New-Item -ItemType Directory -Force -Path $pcenvTmp | Out-Null
    $env:TEMP = $pcenvTmp
    $env:TMP = $pcenvTmp
    $env:TMPDIR = $pcenvTmp
    $env:PATH = "$mingw32Bin;$env:PATH"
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

function Invoke-Check {
    Initialize-Environment

    Write-Host "PCENV=$pcenv"
    Write-Host "ROOT=$root"
    Write-Host "ARM2D_SRC=$arm2dSrc"
    Write-Host "MINGW32_BIN=$mingw32Bin"
    Write-Host ''

    if (-not (Test-Path -LiteralPath (Join-Path $arm2dSrc 'README.md'))) {
        Write-Host 'ERROR: Arm-2D not found. Keep pc-env and Arm-2D as sibling folders.'
        exit 1
    }

    if (-not (Test-Path -LiteralPath (Join-Path $srcTemplate 'Makefile'))) {
        Write-Host 'ERROR: ARM-2D PC template Makefile not found.'
        exit 1
    }

    if (-not (Test-Path -LiteralPath (Join-Path $mingw32Bin 'gcc.exe'))) {
        Write-Host 'ERROR: gcc.exe not found.'
        exit 1
    }

    if (-not (Test-Path -LiteralPath $makeExe)) {
        Write-Host 'ERROR: mingw32-make.exe not found.'
        exit 1
    }

    where.exe gcc
    where.exe i686-w64-mingw32-gcc
    where.exe mingw32-make

    Write-Host ''
    Write-Host 'PC environment OK.'
}

function Invoke-Build {
    Initialize-Environment

    $templateMakefile = Join-Path $srcTemplate 'Makefile'
    if (-not (Test-Path -LiteralPath $templateMakefile)) {
        Write-Host 'ERROR: source template Makefile not found.'
        Write-Host "Expected: $templateMakefile"
        exit 1
    }

    New-Item -ItemType Directory -Force -Path $workRoot | Out-Null
    New-Item -ItemType Directory -Force -Path $workBuild | Out-Null
    New-Item -ItemType Directory -Force -Path $workObj | Out-Null

    $env:SHELL = $env:ComSpec
    Push-Location -LiteralPath $srcTemplate
    try {
        Invoke-Tool $makeExe "SHELL=$($env:ComSpec)" "BUILD_DIR=$workBuildMake" "OBJ_DIR=$workObjMake"
    }
    finally {
        Pop-Location
    }
}

function Remove-Tree {
    param([Parameter(Mandatory = $true)][string]$Path)

    if (Test-Path -LiteralPath $Path) {
        Remove-Item -LiteralPath $Path -Recurse -Force
    }
}

function Invoke-Clean {
    Initialize-Environment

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
    Invoke-Build

    $exe = Join-Path $workBuild 'arm_2d.exe'
    if (-not (Test-Path -LiteralPath $exe)) {
        Write-Host ''
        Write-Host "ERROR: $exe not found."
        exit 1
    }

    & $exe
    exit $LASTEXITCODE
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
        $makefile = Join-Path $root 'Makefile'
        Invoke-Tool $makeExe --no-print-directory -f $makefile @args
    }
}
