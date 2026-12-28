# Runs inside the build container for scripts/build.ps1.
# /src is the Windows checkout (read-only), /workspace is the project volume,
# /out is the out folder of the checkout.
import filecmp
import os
import shutil
import subprocess
import sys

SRC = '/src'
DST = '/workspace'
OUT = '/out'
SKIP = {'.git', '.pio'}
SKIP_TOP = {'out', '.vscode'}


def skipped(rel, name):
    return name in SKIP or (not rel and name in SKIP_TOP)


def sync(rel=''):
    src_dir = os.path.join(SRC, rel)
    dst_dir = os.path.join(DST, rel)
    os.makedirs(dst_dir, exist_ok=True)

    wanted = {}
    with os.scandir(src_dir) as entries:
        for entry in entries:
            if not skipped(rel, entry.name):
                wanted[entry.name] = entry.is_dir()

    with os.scandir(dst_dir) as entries:
        for entry in list(entries):
            if entry.name == '.pio':
                continue
            is_dir = entry.is_dir(follow_symlinks=False)
            if entry.name not in wanted or wanted[entry.name] != is_dir:
                if is_dir:
                    shutil.rmtree(entry.path)
                else:
                    os.remove(entry.path)

    for name, is_dir in wanted.items():
        if is_dir:
            sync(os.path.join(rel, name))
            continue
        src = os.path.join(src_dir, name)
        dst = os.path.join(dst_dir, name)
        # Leave unchanged files alone so their timestamps stay the same.
        if os.path.isfile(dst) and filecmp.cmp(src, dst, shallow=False):
            continue
        shutil.copyfile(src, dst)


def main():
    env = sys.argv[1]
    sync()

    project = os.path.join(DST, 'external', 'MeshCore')
    build = os.path.join(project, '.pio', 'build', env)
    uf2 = os.path.join(build, 'firmware.uf2')
    # PlatformIO reports success even if the UF2 step fails, so never reuse an old file
    if os.path.exists(uf2):
        os.remove(uf2)

    pio = ['pio', 'run', '-c', '../../envs/tap-touch.ini', '-e', env]
    for args in (pio, pio + ['-t', 'create_uf2']):
        code = subprocess.call(args, cwd=project)
        if code:
            sys.exit(code)

    for ext in ('zip', 'uf2'):
        path = os.path.join(build, f'firmware.{ext}')
        if not os.path.isfile(path) or os.path.getsize(path) == 0:
            sys.exit(f'firmware.{ext} was not created')
    for ext in ('zip', 'uf2'):
        shutil.copyfile(os.path.join(build, f'firmware.{ext}'), os.path.join(OUT, f'{env}.{ext}'))


if __name__ == '__main__':
    main()
