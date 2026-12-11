# Build e empacotamento (Windows/PowerShell). Uso: .\build.ps1 [build|test|run|clean|zip]
# Se o PowerShell bloquear scripts locais, execute:
#   powershell -ExecutionPolicy Bypass -File .\build.ps1 build
param([string]$Target = "build")

$ErrorActionPreference = "Stop"
$flags = @("-std=gnu11", "-Wall", "-Wextra", "-O2")
$lib = @(
    "src/common.c", "src/utf8.c", "src/platform.c", "src/logger.c", "src/greek.c",
    "src/set.c", "src/venn.c", "src/import.c", "src/expr.c", "src/relation.c",
    "src/report.c", "src/export.c", "src/input.c", "src/menus.c"
)

$blockedExt = @(
    ".exe", ".dll", ".so", ".dylib", ".o", ".obj", ".a", ".lib",
    ".ps1", ".psm1", ".psd1", ".bat", ".cmd", ".vbs", ".vbe",
    ".js", ".jse", ".wsf", ".wsh", ".sh", ".jar", ".com", ".scr",
    ".msi", ".msix", ".msixbundle", ".lnk", ".hta", ".reg", ".pyc",
    ".apk", ".dmg", ".iso", ".cpl", ".sys", ".pif", ".zip"
)

function Resolve-Gcc {
    $cmd = Get-Command gcc -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($cmd) { return $cmd.Source }

    $candidates = @(
        "C:\msys64\ucrt64\bin\gcc.exe",
        "C:\msys64\mingw64\bin\gcc.exe",
        "C:\msys64\mingw32\bin\gcc.exe",
        "C:\mingw64\bin\gcc.exe",
        "C:\MinGW\bin\gcc.exe"
    )
    if ($env:LOCALAPPDATA) {
        $candidates += (Join-Path $env:LOCALAPPDATA "Programs\mingw64\bin\gcc.exe")
    }

    foreach ($cand in $candidates) {
        if (Test-Path -LiteralPath $cand) {
            $binDir = Split-Path -Parent $cand
            if ($env:PATH -notlike "*$binDir*") {
                $env:PATH = "$binDir;$env:PATH"
            }
            return $cand
        }
    }

    throw "Compilador 'gcc' nao encontrado no PATH nem em caminhos padrao (MSYS2/MinGW). Instale o GCC e adicione ao PATH."
}

function Invoke-Gcc([string[]]$GccArgs, [string]$OutputPath) {
    $gccExe = Resolve-Gcc
    & $gccExe @GccArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Falha na compilacao (gcc retornou codigo $LASTEXITCODE)."
    }
    if (-not (Test-Path -LiteralPath $OutputPath)) {
        throw "Compilacao terminou sem gerar '$OutputPath'. Verifique antivirus, Windows Defender ou sincronizacao do OneDrive."
    }
}

function New-EmailSafeZip([string]$ZipPath) {
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem

    $rootPath = (Get-Location).Path
    $rootFolderName = "Calculadora-de-Conjuntos"
    $entries = New-Object System.Collections.Generic.List[object]

    $rootAllowed = @("README.md", "TODO.md", "AGENTS.md", "LICENSE", "Makefile")
    foreach ($name in $rootAllowed) {
        $full = Join-Path $rootPath $name
        if (Test-Path -LiteralPath $full -PathType Leaf) {
            $entries.Add([pscustomobject]@{ FullPath = $full; RelPath = $name })
        }
    }

    $dirRules = @(
        @{ Dir = "src";   Exts = @(".c", ".h") },
        @{ Dir = "tests"; Exts = @(".c", ".h") },
        @{ Dir = "docs";  Exts = @(".md", ".txt") }
    )

    foreach ($rule in $dirRules) {
        $dirPath = Join-Path $rootPath $rule.Dir
        if (-not (Test-Path -LiteralPath $dirPath -PathType Container)) { continue }

        $files = Get-ChildItem -LiteralPath $dirPath -File -Recurse | Sort-Object FullName
        foreach ($f in $files) {
            $ext = $f.Extension.ToLowerInvariant()
            if ($blockedExt -contains $ext) { continue }
            if ($rule.Exts -notcontains $ext) { continue }

            $rel = $f.FullName.Substring($rootPath.Length).TrimStart('\', '/').Replace('\', '/')
            $entries.Add([pscustomobject]@{ FullPath = $f.FullName; RelPath = $rel })
        }
    }

    if ($entries.Count -eq 0) {
        throw "Nenhum arquivo elegivel encontrado para empacotar."
    }

    if (Test-Path -LiteralPath $ZipPath) {
        Remove-Item -LiteralPath $ZipPath -Force
    }

    $zip = [System.IO.Compression.ZipFile]::Open($ZipPath, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($item in $entries) {
            $entryName = "$rootFolderName/$($item.RelPath)"
            [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $zip,
                $item.FullPath,
                $entryName,
                [System.IO.Compression.CompressionLevel]::Optimal
            ) | Out-Null
        }
    }
    finally {
        $zip.Dispose()
    }

    $verify = [System.IO.Compression.ZipFile]::OpenRead($ZipPath)
    try {
        foreach ($e in $verify.Entries) {
            $ext = [System.IO.Path]::GetExtension($e.FullName).ToLowerInvariant()
            if ($blockedExt -contains $ext) {
                throw "Arquivo bloqueado detectado no zip: $($e.FullName)"
            }
        }
        $count = $verify.Entries.Count
    }
    finally {
        $verify.Dispose()
    }

    $sizeKb = [Math]::Round((Get-Item -LiteralPath $ZipPath).Length / 1KB, 1)
    Write-Host "OK: $ZipPath ($count arquivos, $sizeKb KB)"
    Write-Host "Arquivos incluidos (sem .exe, .o, .ps1 ou .git):"
    foreach ($item in $entries) {
        Write-Host "  - $rootFolderName/$($item.RelPath)"
    }
}

$cmd = $Target.Trim().ToLowerInvariant()
if (-not $cmd) { $cmd = "build" }

Push-Location -LiteralPath $PSScriptRoot
try {
    switch ($cmd) {
        "build" {
            Invoke-Gcc ($flags + $lib + @("src/main.c", "-o", "calculadora.exe", "-lm")) "calculadora.exe"
            Write-Host "OK: calculadora.exe"
        }
        "test" {
            Invoke-Gcc ($flags + @("-Isrc") + $lib + @("tests/test_main.c", "-o", "tests/run_tests.exe", "-lm")) "tests/run_tests.exe"
            & .\tests\run_tests.exe
            exit $LASTEXITCODE
        }
        "run" {
            Invoke-Gcc ($flags + $lib + @("src/main.c", "-o", "calculadora.exe", "-lm")) "calculadora.exe"
            & .\calculadora.exe
        }
        "clean" {
            Remove-Item -ErrorAction SilentlyContinue calculadora.exe, tests\run_tests.exe, src\*.o, tests\*.o, tests\out_test.*
            Write-Host "OK: limpeza concluida"
        }
        "zip" {
            New-EmailSafeZip (Join-Path $PSScriptRoot "Calculadora-de-Conjuntos-envio.zip")
        }
        default {
            Write-Host "Alvos: build | test | run | clean | zip"
        }
    }
}
finally {
    Pop-Location
}
