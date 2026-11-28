param([ValidateSet('verifier','candidate')][string]$Target = 'verifier')
$ErrorActionPreference = 'Stop'
$toolbin = 'C:/msys64/ucrt64/bin'
$env:PATH = "$toolbin;$env:PATH"
Push-Location -LiteralPath $PSScriptRoot
try {
    [void](New-Item -ItemType Directory -Force -Path build)
    $fp = @('-O3','-fno-fast-math','-mfma')
    if ($Target -eq 'verifier') {
        & "$toolbin/gcc.exe" @fp -shared baseline/erff.c -o build/coremath.dll
        if ($LASTEXITCODE) { throw 'Official baseline build failed' }
        & "$toolbin/g++.exe" @fp -std=c++20 verify_erff.cpp -o build/verify_erff.exe -lmpfr -lgmp
        if ($LASTEXITCODE) { throw 'Verifier build failed' }
    } else {
        & "$toolbin/gcc.exe" @fp -shared fast_erff.c -o build/candidate.dll
        if ($LASTEXITCODE) { throw 'Candidate build failed' }
    }
} finally {
    Pop-Location
}
