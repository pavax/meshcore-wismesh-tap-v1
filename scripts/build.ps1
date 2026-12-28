# Builds the firmware into out\ with the local Docker image and its PlatformIO cache.
$ErrorActionPreference = 'Stop'

$envName = 'tap_touch_ble'
$image = 'meshcore-tap-pio:local'
$cache = Join-Path $env:LOCALAPPDATA 'meshcore-tap-build'
$root = Split-Path -Parent $PSScriptRoot
$sub = Join-Path (Join-Path $root 'external') 'MeshCore'

function Assert-LastExit($what) {
    if ($LASTEXITCODE -ne 0) { throw "$what failed with exit code $LASTEXITCODE" }
}

$imageId = docker images -q $image
Assert-LastExit 'docker images'
if (-not $imageId) { throw "Docker image $image is missing. Build it from the Dockerfile in $cache" }
foreach ($dir in 'platformio', 'pip-cache') {
    if (-not (Test-Path (Join-Path $cache $dir))) { throw "Cache folder is missing: $(Join-Path $cache $dir)" }
}

git -C $root submodule sync --quiet
Assert-LastExit 'git submodule sync'
git -C $root submodule update --init
Assert-LastExit 'git submodule update'

# Same checks as check-submodule.sh. They run here and not in the container,
# because Git for Windows may have checked the files out with CRLF.
$status = git -C $root submodule status -- external/MeshCore
Assert-LastExit 'git submodule status'
if ("$status" -match '^[-+]') { throw 'external/MeshCore is not on the recorded commit' }
$changes = git -C $sub status --porcelain --untracked-files=all
Assert-LastExit 'git status'
if ($changes) { throw "external/MeshCore has local changes:`n$($changes -join "`n")" }
if (Test-Path (Join-Path $sub 'platformio.local.ini')) {
    throw 'external/MeshCore/platformio.local.ini changes the build, remove it'
}

# PlatformIO reports success even if the UF2 step fails, so never reuse an old file
$build = Join-Path $sub ".pio/build/$envName"
if (Test-Path "$build/firmware.uf2") { Remove-Item "$build/firmware.uf2" }

$pio = "pio run -c ../../envs/tap-touch.ini -e $envName"
docker run --rm `
    -v "${root}:/workspace" `
    -v "$(Join-Path $cache 'platformio'):/root/.platformio" `
    -v "$(Join-Path $cache 'pip-cache'):/root/.cache/pip" `
    -e PLATFORMIO_CORE_DIR=/root/.platformio `
    -e PIP_CACHE_DIR=/root/.cache/pip `
    -w /workspace/external/MeshCore `
    $image `
    bash -lc "$pio && $pio -t create_uf2"
Assert-LastExit 'Build'

$out = Join-Path $root 'out'
New-Item -ItemType Directory -Force $out | Out-Null
foreach ($ext in 'zip', 'uf2') {
    Copy-Item "$build/firmware.$ext" (Join-Path $out "$envName.$ext") -Force
}
Write-Host "Done: out\$envName.zip and out\$envName.uf2"
