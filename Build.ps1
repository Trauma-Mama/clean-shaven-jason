#Requires -Version 7.2
[CmdletBinding()]
param([string]$SdkArchive)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows) { throw 'This build targets Windows x64.' }

# Never compile an old extracted SDK. Verify the bytes in memory, then extract
# that exact snapshot to a new build directory, even for an offline rebuild.
$work = Join-Path $PSScriptRoot "build\$([guid]::NewGuid().ToString('N'))"
[void][IO.Directory]::CreateDirectory($work)
$sdkName = 'VISE-Developer-SDK-0.6.0-windows-x64.zip'
$sdkDigest = '7ece31d5791ce8e9f3e96a7349664ed2c00cbfe01741afbfb09cf6820911b494'
if (-not $SdkArchive) {
    $SdkArchive = Join-Path $work $sdkName
    Invoke-WebRequest -Uri "https://github.com/letilav0/VISE/releases/download/v0.6.0/$sdkName" `
        -OutFile $SdkArchive -TimeoutSec 120
}
$bytes = [IO.File]::ReadAllBytes((Get-Item -LiteralPath $SdkArchive).FullName)
if ([Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes)) -ne $sdkDigest) {
    throw "VISE SDK checksum mismatch. Expected $sdkDigest."
}
$stream = [IO.MemoryStream]::new($bytes, $false)
try {
    [IO.Compression.ZipFile]::ExtractToDirectory($stream, $work)
} finally {
    $stream.Dispose()
}
$headers = Join-Path $work 'VISE-Offline-Luau-0.1.0-windows-x64\include'
$build = Join-Path $work 'obj'
cmake -S $PSScriptRoot -B $build -G 'Visual Studio 17 2022' -A x64 "-DVISE_HEADERS:PATH=$headers"
if ($LASTEXITCODE) { throw 'CMake configuration failed.' }
cmake --build $build --config Release --parallel 4
if ($LASTEXITCODE) { throw 'Compilation failed.' }
ctest --test-dir $build -C Release --no-tests=error --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed.' }

# Only these seven regular files can enter a release. Do not zip an output folder.
$version = (Get-Content -LiteralPath (Join-Path $build 'version.txt') -Raw).Trim()
if ($version -cnotmatch '^\d+\.\d+\.\d+(?:-[a-z]+\.\d+)?$') { throw 'Invalid project version.' }
$name = "Clean-Shaven-Jason-v$version-Windows-x64.zip"
$archive = Join-Path $work $name
$inputs = [ordered]@{
    'plugins/CleanShavenJason.asi' = Join-Path $build 'Release\CleanShavenJason.asi'
    'plugins/CleanShavenJason.ini' = Join-Path $PSScriptRoot 'CleanShavenJason.ini'
}
foreach ($doc in 'README.txt', 'INSTALL.txt', 'CHANGELOG.md', 'LICENSE', 'THIRD-PARTY-NOTICES.txt') {
    $inputs[$doc] = Join-Path $PSScriptRoot $doc
}
$zip = [IO.Compression.ZipFile]::Open($archive, 'Create')
try {
    foreach ($pair in $inputs.GetEnumerator()) {
        $file = Get-Item -LiteralPath $pair.Value -Force
        if ($file.PSIsContainer -or -not $file.Length -or $file.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
            throw "Missing, empty or linked input $($pair.Key)."
        }
        $entry = $zip.CreateEntry($pair.Key)
        $entry.LastWriteTime = [DateTimeOffset]::UnixEpoch.AddYears(10)
        $destination = $entry.Open()
        try {
            $source = $file.OpenRead()
            try { $source.CopyTo($destination) } finally { $source.Dispose() }
        } finally {
            $destination.Dispose()
        }
    }
} finally {
    $zip.Dispose()
}

# Reopen and read every entry. Check exact names, duplicates, contents, plugin
# version and common private build path leaks in ANSI and UTF-16 strings.
$zip = [IO.Compression.ZipFile]::OpenRead($archive)
try {
    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($entry in $zip.Entries) {
        $key = $entry.FullName
        if ($key -cnotin $inputs.Keys -or -not $seen.Add($key)) { throw "Unexpected ZIP entry $key." }
        $content = [IO.MemoryStream]::new()
        $source = $entry.Open()
        try {
            $source.CopyTo($content)
            $data = $content.ToArray()
        } finally {
            $source.Dispose()
            $content.Dispose()
        }
        $digest = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($data))
        if ($digest -ne (Get-FileHash -Algorithm SHA256 -LiteralPath $inputs[$key]).Hash) {
            throw "ZIP verification failed for $key."
        }
        $text = [Text.Encoding]::ASCII.GetString($data).Replace([string][char]0, '')
        if ($text -match '(?i)[a-z]:[\\/](?:users|documents and settings)[\\/]|\.pdb\b' -or
            $text.Contains($PSScriptRoot, [StringComparison]::OrdinalIgnoreCase)) {
            throw "Private build path or debug reference detected in $key."
        }
        if ($key.EndsWith('.asi') -and (-not $text.StartsWith('MZ') -or -not $text.Contains($version))) {
            throw 'Missing Windows plugin header or version metadata.'
        }
    }
    if ($seen.Count -ne $inputs.Count) { throw 'Incomplete ZIP.' }
} finally {
    $zip.Dispose()
}

$dist = Join-Path $PSScriptRoot 'dist'
[void][IO.Directory]::CreateDirectory($dist)
$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::Move($archive, (Join-Path $dist $name), $true)
[IO.File]::WriteAllText((Join-Path $dist 'SHA256SUMS.txt'), "$hash  $name`n")
Write-Output "Verified $name ($($inputs.Count) files). SHA-256 $hash"
