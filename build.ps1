# Biên dịch trên Windows không cần make:  .\build.ps1   (thêm -Test để chạy kiểm thử)
param([switch]$Test)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
$flags = '-std=c++17', '-O3', '-march=native', '-fopenmp', '-Wall', '-Wextra'
$targets = [ordered]@{
    dot         = 'src/dot/main.cpp', 'src/dot/dot.cpp'
    search      = , 'src/search/main.cpp'
    test_dot    = 'tests/test_dot.cpp', 'src/dot/dot.cpp'
    test_search = , 'tests/test_search.cpp'
}
foreach ($t in $targets.Keys) {
    Write-Host "Bien dich $t"
    & g++ @flags @($targets[$t]) -o "build/$t.exe" -static -lpsapi
    if ($LASTEXITCODE) { throw "Loi bien dich $t" }
}
if ($Test) {
    foreach ($t in 'test_dot', 'test_search') {
        & "./build/$t.exe"
        if ($LASTEXITCODE) { throw "$t khong dat" }
    }
}
