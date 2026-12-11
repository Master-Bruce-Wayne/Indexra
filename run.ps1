param(
    [switch]$BuildOnly
)

$ErrorActionPreference = 'Stop'
$projectDirectory = $PSScriptRoot
$buildDirectory = Join-Path $projectDirectory 'build'
$executable = Join-Path $buildDirectory 'indexra.exe'

if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    throw 'g++ was not found on PATH. Install a C++23-capable compiler before building Indexra.'
}

New-Item -ItemType Directory -Path $buildDirectory -Force | Out-Null
Push-Location $projectDirectory
try {
    $sources = @(
        'src/main.cpp',
        'src/tokenizer.cpp',
        'src/stemmer.cpp',
        'src/inverted_index.cpp',
        'src/query_processor.cpp',
        'src/ranking_engine.cpp',
        'src/semantic_index.cpp',
        'src/embedder.cpp',
        'src/trie.cpp'
    )

    Write-Host 'Building Indexra...'
    & g++ -std=c++23 -O3 -Wall -Wextra -Wpedantic @sources -o $executable
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed with exit code $LASTEXITCODE."
    }

    if (-not $BuildOnly) {
        Write-Host 'Starting Indexra...'
        & $executable
        if ($LASTEXITCODE -ne 0) {
            exit $LASTEXITCODE
        }
    }
} finally {
    Pop-Location
}
