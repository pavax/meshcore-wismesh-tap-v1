# MeshCore touch UI for the RAK WisMesh TAP V1

A touch UI for the [MeshCore](https://github.com/meshcore-dev/MeshCore) companion firmware on the RAK WisMesh TAP V1.

MeshCore is included as an unmodified submodule. The touch UI, the display driver and the touch driver are in `app/`.

## Build

Windows, with my local Docker image `meshcore-tap-pio:local`:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1
```

The Windows build keeps the project and the PlatformIO cache in the Docker volumes `meshcore-tap-project` and `meshcore-tap-platformio`. It copies your current files into the project volume before each build. The first run fills the cache volume from `%LOCALAPPDATA%\meshcore-tap-build\platformio`.

Linux, with PlatformIO installed:

```bash
scripts/build.sh
```

Both check out MeshCore, make sure it is unchanged, and put the firmware into `out/`: the `.zip` is for https://flasher.meshcore.io (RAK4631, Custom Firmware), the `.uf2` for the USB drive.

## Update MeshCore

```bash
git -C external/MeshCore fetch
git -C external/MeshCore checkout <commit>
git add external/MeshCore
```

Never edit files in `external/MeshCore`, the build stops if something changed there.

## License

MIT, see [LICENSE](LICENSE). MeshCore is also MIT, see [LICENSES/MeshCore.txt](LICENSES/MeshCore.txt).
