$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class Awake100B {
    private const uint ES_CONTINUOUS = 0x80000000u;
    private const uint ES_SYSTEM_REQUIRED = 0x00000001u;

    [DllImport("kernel32.dll")]
    private static extern uint SetThreadExecutionState(uint esFlags);

    public static void KeepSystemAwake() {
        SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
    }

    public static void RestoreDefault() {
        SetThreadExecutionState(ES_CONTINUOUS);
    }
}
"@

function Get-ClangPath([string]$Root) {
    $item = Get-ChildItem -Path $Root -Filter "clang++.exe" -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match "\\bin\\clang\+\+\.exe$" } |
        Select-Object -First 1
    if ($null -eq $item) { return $null }
    return $item.FullName
}

function Ensure-Toolchain {
    param(
        [string]$ToolRoot,
        [string]$Archive,
        [string]$Url,
        [string]$ExpectedHash
    )

    $existing = Get-ClangPath $ToolRoot
    if ($existing) { return $existing }

    if (Test-Path $ToolRoot) {
        Remove-Item -Recurse -Force $ToolRoot
    }

    $needDownload = $true
    if (Test-Path $Archive) {
        $actual = (Get-FileHash -Algorithm SHA256 $Archive).Hash.ToLowerInvariant()
        if ($actual -eq $ExpectedHash.ToLowerInvariant()) {
            $needDownload = $false
        } else {
            Remove-Item -Force $Archive
        }
    }

    if ($needDownload) {
        Write-Host "Downloading the portable Windows compiler (about 179 MB)..."
        Write-Host "This happens only on the first run."
        Invoke-WebRequest -UseBasicParsing -Uri $Url -OutFile $Archive
    }

    $actual = (Get-FileHash -Algorithm SHA256 $Archive).Hash.ToLowerInvariant()
    if ($actual -ne $ExpectedHash.ToLowerInvariant()) {
        Remove-Item -Force $Archive -ErrorAction SilentlyContinue
        throw "Compiler download failed SHA-256 verification. Run START_100B_NATIVE.bat again."
    }

    Write-Host "Extracting the portable compiler..."
    New-Item -ItemType Directory -Path $ToolRoot -Force | Out-Null
    Expand-Archive -Path $Archive -DestinationPath $ToolRoot -Force

    $clang = Get-ClangPath $ToolRoot
    if (-not $clang) {
        throw "The compiler archive extracted, but clang++.exe was not found."
    }
    return $clang
}

[Awake100B]::KeepSystemAwake()

try {
    Set-Location $PSScriptRoot

    $source = Join-Path $PSScriptRoot "mobius_prime_100b_runner_native.cpp"
    $exe = Join-Path $PSScriptRoot "mobius_prime_100b_runner.exe"
    $log = Join-Path $PSScriptRoot "mobius_prime_100b_run.log"
    $summary = Join-Path $PSScriptRoot "mobius_prime_100b_summary.txt"
    $checkpoint = Join-Path $PSScriptRoot "mobius_prime_100b_checkpoint.txt"

    $toolRoot = Join-Path $PSScriptRoot "_llvm_mingw"
    $archive = Join-Path $PSScriptRoot "_llvm_mingw.zip"
    $toolUrl = "https://github.com/mstorsjo/llvm-mingw/releases/download/20260616/llvm-mingw-20260616-ucrt-x86_64.zip"
    $toolSha256 = "b9b68a4d276e16fa25802aaba458e4638f64b3884c290aaccdc2d87083b6ca35"

    Write-Host "Mobius-prime N=100,000,000,000 native Windows continuation - corrected v3"
    Write-Host "No WSL, Linux distribution, administrator access, or manual compiler installation is required."
    Write-Host "The run resumes from the last completed verified block."
    Write-Host ""

    $clang = Ensure-Toolchain -ToolRoot $toolRoot -Archive $archive -Url $toolUrl -ExpectedHash $toolSha256
    $clangBin = Split-Path -Parent $clang
    $env:PATH = $clangBin + ";" + $env:PATH

    $compileNeeded = -not (Test-Path $exe)
    if (-not $compileNeeded) {
        $compileNeeded = (Get-Item $source).LastWriteTimeUtc -gt (Get-Item $exe).LastWriteTimeUtc
    }

    if ($compileNeeded) {
        Write-Host "Compiling the native Windows runner..."
        if (Test-Path $exe) { Remove-Item -Force $exe }

        & $clang "-O3" "-std=c++17" "-DNDEBUG" "-pthread" "-static" $source "-o" $exe
        $staticExit = $LASTEXITCODE

        if ($staticExit -ne 0 -or -not (Test-Path $exe)) {
            Write-Host "Static build was unavailable; compiling with the portable runtime..."
            if (Test-Path $exe) { Remove-Item -Force $exe }
            & $clang "-O3" "-std=c++17" "-DNDEBUG" "-pthread" $source "-o" $exe
            if ($LASTEXITCODE -ne 0 -or -not (Test-Path $exe)) {
                throw "Native Windows compilation failed."
            }
        }

        Write-Host "Checking the executable with a real 100,000-index verified block..."
        $testPrefix = Join-Path $PSScriptRoot "_native_build_test"
        $testCheckpoint = Join-Path $PSScriptRoot "_native_build_test_checkpoint.txt"
        Remove-Item "$testPrefix`_summary.txt" -Force -ErrorAction SilentlyContinue
        Remove-Item $testCheckpoint -Force -ErrorAction SilentlyContinue
        & $exe "10000100000" $testPrefix "100000" $testCheckpoint *> $null
        $testExit = $LASTEXITCODE
        if ($testExit -ne 0) {
            throw "The executable compiled but failed its verified computation test (exit code $testExit)."
        }
        Remove-Item "$testPrefix`_summary.txt" -Force -ErrorAction SilentlyContinue
        Remove-Item $testCheckpoint -Force -ErrorAction SilentlyContinue
        Write-Host "Executable check passed."
    }

    if (Test-Path $archive) {
        Remove-Item -Force $archive -ErrorAction SilentlyContinue
    }

    Write-Host ""
    Write-Host "Starting computation. Keep this window open and keep the computer plugged in."
    Write-Host "Windows will be prevented from sleeping while this process is running."
    Write-Host "Progress is also appended to mobius_prime_100b_run.log."
    Write-Host ""

    "`r`n===== RUN START $(Get-Date -Format o) =====" | Add-Content $log

    # Windows PowerShell 5.1 converts native stderr lines into ErrorRecord objects.
    # With ErrorActionPreference=Stop, the first normal progress line used to abort the run.
    # Temporarily allow the native stream, flatten it to ordinary text, and preserve the exit code.
    $savedPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = "Continue"
        & $exe "100000000000" "mobius_prime_100b" "20000000" $checkpoint 2>&1 |
            ForEach-Object {
                if ($_ -is [System.Management.Automation.ErrorRecord]) {
                    $_.Exception.Message
                } else {
                    $_.ToString()
                }
            } | Tee-Object -FilePath $log -Append
        $runExit = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $savedPreference
    }

    if ($runExit -ne 0) {
        throw "The computation stopped with an error. Rerun START_100B_NATIVE.bat to resume from the last verified block."
    }

    if (-not (Test-Path $summary)) {
        throw "The run ended without creating mobius_prime_100b_summary.txt."
    }

    $hash = (Get-FileHash -Algorithm SHA256 $summary).Hash.ToLowerInvariant()
    "SHA256  mobius_prime_100b_summary.txt  $hash" |
        Set-Content (Join-Path $PSScriptRoot "mobius_prime_100b_summary.sha256.txt")

    Write-Host ""
    Write-Host "COMPLETED."
    Write-Host "Upload mobius_prime_100b_summary.txt and mobius_prime_100b_run.log."
}
catch {
    Write-Host ""
    $message = $_.Exception.Message
    Write-Host "ERROR: $message" -ForegroundColor Red
    "$(Get-Date -Format o) ERROR: $message" | Add-Content (Join-Path $PSScriptRoot "mobius_prime_100b_error.log")
    Write-Host "No completed verified checkpoint was lost."
    exit 1
}
finally {
    [Awake100B]::RestoreDefault()
}
