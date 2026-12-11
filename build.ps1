# Build sem make (Windows/PowerShell). Uso: .\build.ps1 [build|test|run|clean]
param([string]$Target = "build")

$ErrorActionPreference = "Stop"
$flags = @("-std=gnu11", "-Wall", "-Wextra", "-O2")
$lib = @("src/common.c","src/utf8.c","src/platform.c","src/logger.c","src/greek.c",
         "src/set.c","src/venn.c","src/import.c","src/expr.c","src/relation.c",
         "src/report.c","src/export.c","src/input.c","src/menus.c")

function Invoke-Gcc($gccArgs) {
    & gcc @gccArgs
    if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao" }
}

switch ($Target) {
    "build" { Invoke-Gcc ($flags + $lib + @("src/main.c","-o","calculadora.exe","-lm")); Write-Host "OK: calculadora.exe" }
    "test"  { Invoke-Gcc ($flags + @("-Isrc") + $lib + @("tests/test_main.c","-o","tests/run_tests.exe","-lm"))
              & .\tests\run_tests.exe; exit $LASTEXITCODE }
    "run"   { & $PSCommandPath build; & .\calculadora.exe }
    "clean" { Remove-Item -ErrorAction SilentlyContinue calculadora.exe, tests\run_tests.exe }
    default { Write-Host "Alvos: build | test | run | clean" }
}
