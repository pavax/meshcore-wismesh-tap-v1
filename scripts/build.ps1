# Builds the firmware into out\ with the local Docker image.
# The project and the PlatformIO cache live in Docker volumes, because
# building from a mounted Windows folder is very slow.
$ErrorActionPreference = 'Stop'

$envName = 'tap_touch_ble'
$image = 'meshcore-tap-pio:local'
$cache = Join-Path $env:LOCALAPPDATA 'meshcore-tap-build'
$cacheVolume = 'meshcore-tap-platformio'
$projectVolume = 'meshcore-tap-project'
$root = Split-Path -Parent $PSScriptRoot
$sub = Join-Path (Join-Path $root 'external') 'MeshCore'

function Assert-LastExit($what) {
    if ($LASTEXITCODE -ne 0) { throw "$what failed with exit code $LASTEXITCODE" }
}

$imageId = docker images -q $image
Assert-LastExit 'docker images'
if (-not $imageId) { throw "Docker image $image is missing. Build it from the Dockerfile in $cache" }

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

# Fill the cache volume once from the old cache folder, which stays untouched.
$seeded = docker run --rm -v "${cacheVolume}:/root/.platformio" $image `
    bash -c 'test -f /root/.platformio/.meshcore-tap-seeded && echo yes || echo no'
Assert-LastExit 'Cache check'
if ($seeded -ne 'yes') {
    $seed = Join-Path $cache 'platformio'
    if (-not (Test-Path $seed)) { throw "Cache folder is missing: $seed" }
    Write-Host "Copying $seed into the Docker volume $cacheVolume"
    docker run --rm -v "${seed}:/seed:ro" -v "${cacheVolume}:/root/.platformio" $image `
        bash -c 'cp -a /seed/. /root/.platformio/ && touch /root/.platformio/.meshcore-tap-seeded'
    Assert-LastExit 'Cache copy'
}

$out = Join-Path $root 'out'
New-Item -ItemType Directory -Force $out | Out-Null
$oldUf2 = Join-Path $out "$envName.uf2"
if (Test-Path $oldUf2) { Remove-Item $oldUf2 }

docker run --rm `
    -v "${root}:/src:ro" `
    -v "${projectVolume}:/workspace" `
    -v "${cacheVolume}:/root/.platformio" `
    -v "${out}:/out" `
    -e PLATFORMIO_CORE_DIR=/root/.platformio `
    $image `
    python3 /src/scripts/docker-build.py $envName
Assert-LastExit 'Build'

Write-Host "Done: out\$envName.zip and out\$envName.uf2"
