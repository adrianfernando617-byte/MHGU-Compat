#!/usr/bin/env python3
"""Build the MHGU-Compat motion logger as a freestanding AArch32 Forge NRO.

Linux/macOS/Windows. Needs:
  - ld.lld (LLVM) on PATH or in LLVM_LLD env var
  - zig >= 0.13 (pip install ziglang works; auto-detected)
  - pyelftools (pip install pyelftools)

Output: mhgu_motionlog.nro next to this script.
"""
from pathlib import Path
import hashlib, json, os, shutil, struct, subprocess, sys

HERE = Path(__file__).resolve().parent

def find_zig():
    env_zig = os.environ.get('ZIG')
    if env_zig and Path(env_zig).is_file():
        return env_zig
    # pip ziglang package
    try:
        import ziglang
        cand = Path(ziglang.__file__).parent / ('zig.exe' if os.name == 'nt' else 'zig')
        if cand.is_file():
            return str(cand)
    except ImportError:
        pass
    w = shutil.which('zig')
    return w

def build():
    linker = os.environ.get('LLVM_LLD') or shutil.which('ld.lld')
    if not linker:
        raise RuntimeError('ld.lld not found: set LLVM_LLD or install LLVM lld')
    zig = find_zig()
    if not zig:
        raise RuntimeError('zig not found: pip install ziglang==0.13.0')
    sys.path.insert(0, str(HERE))
    try:
        from elftools.elf.elffile import ELFFile
    except ImportError:
        raise RuntimeError('pyelftools not found: pip install pyelftools')

    flags = ['-target', 'arm-freestanding-eabi', '-mcpu=cortex_a9', '-marm',
             '-mfloat-abi=softfp', '-mfpu=neon-vfpv3', '-O2', '-ffreestanding',
             '-I' + str(HERE), '-fPIC', '-fvisibility=hidden',
             '-fno-stack-protector', '-fno-unwind-tables',
             '-fno-asynchronous-unwind-tables', '-fno-builtin',
             '-Wall', '-Wextra', '-Wno-unused-function']

    for source in ['plugin.c', 'bridge.S']:
        out = HERE / (source + '.o')
        subprocess.run([zig, 'cc', *flags, '-c', source, '-o', str(out)],
                       cwd=HERE, check=True)

    elf = HERE / 'mhgu_motionlog.elf'
    subprocess.run([linker, '-m', 'armelf', '-shared', '--hash-style=sysv',
                    '--build-id=none', '-T', str(HERE / 'plugin.ld'),
                    '-o', str(elf),
                    str(HERE / 'plugin.c.o'), str(HERE / 'bridge.S.o'),
                    '-Bsymbolic', '--gc-sections',
                    '--version-script=' + str(HERE / 'exports.map')], check=True)

    with elf.open('rb') as f:
        e = ELFFile(f)
        symbols = {s.name: s['st_value'] for s in e.get_section_by_name('.symtab').iter_symbols()}
        ro = symbols['__ro_start']; data = symbols['__data_start']; end = symbols['__data_end']
        bss_end = symbols['__bss_end']; image = (end + 0xfff) & ~0xfff
        raw = bytearray(image)
        for s in e.iter_segments():
            if s['p_type'] == 'PT_LOAD':
                a = s['p_vaddr']; raw[a:a + s['p_filesz']] = s.data()
        struct.pack_into('<4sIII', raw, 0x10, b'NRO0', 0, image, 0)
        struct.pack_into('<6I', raw, 0x20, 0, ro, ro, data - ro, data, image - data)
        struct.pack_into('<I', raw, 0x38, max(0, bss_end - image))
        raw[0x40:0x60] = hashlib.sha256(elf.read_bytes()).digest()
        imports = [s.name for s in e.get_section_by_name('.dynsym').iter_symbols()
                   if s['st_shndx'] == 'SHN_UNDEF' and s.name]
        exports = [s.name for s in e.get_section_by_name('.dynsym').iter_symbols()
                   if s['st_shndx'] != 'SHN_UNDEF' and s.name]
        assert set(exports) == {'forge_onLoad', 'forge_onInit'}, exports
        allowed = {'forge_log_trace', 'forge_hook_create'}
        assert set(imports) <= allowed, imports
        for s in e.iter_sections():
            if s['sh_type'] == 'SHT_REL':
                assert all(r['r_info_type'] in {2, 21, 22, 23} for r in s.iter_relocations()), s.name
        assert struct.unpack_from('<I', raw, 4)[0] == symbols['__mod0']
        assert raw[symbols['__mod0']:symbols['__mod0'] + 4] == b'MOD0'
        out = HERE / 'mhgu_motionlog.nro'
        out.write_bytes(raw)
        details = {'format': 'AArch32 Forge NRO', 'plugin_file': out.name,
                   'exports': exports, 'imports': imports, 'size': len(raw),
                   'sha256': hashlib.sha256(raw).hexdigest()}
        (HERE / 'build.json').write_text(json.dumps(details, indent=2) + '\n', encoding='utf-8')
        print(json.dumps(details, indent=2))
    return out

if __name__ == '__main__':
    build()
