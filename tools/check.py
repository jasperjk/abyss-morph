"""Build and run the headless ABYSS checks with an existing toolchain."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build"
S = ROOT / "firmware/015S-native-morph"
U = ROOT / "firmware/015U-symbiont"
V = ROOT / "firmware/015V-host"


def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    cc = parser.add_mutually_exclusive_group()
    cc.add_argument("--cc", default="cc", help="C11 compiler executable")
    cc.add_argument("--zig", help="Zig executable, tested with 0.13.0")
    parser.add_argument("--soak", action="store_true")
    parser.add_argument("--rv32", action="store_true", help="requires Zig and Unicorn 2.1.4")
    args = parser.parse_args()
    if args.rv32 and not args.zig:
        parser.error("--rv32 requires --zig")
    OUT.mkdir(exist_ok=True)
    compiler = [args.zig, "cc"] if args.zig else [args.cc]
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-ffp-contract=off", "-O2", "-UNDEBUG"]
    common = [U / "src/crush.c", U / "src/bridge.c"]
    host = [V / "src/crush.c", V / "src/host.c"]

    def test(name, folder, source, *files):
        print("Checking", name, flush=True)
        exe = OUT / (name + (".exe" if sys.platform == "win32" else ""))
        run(*compiler, *flags, "-I", folder / "src", folder / "tests" / source,
            *files, "-lm", "-o", exe)
        run(exe)

    test("morph", S, "test_morph.c", "-I", U / "src", *common,
         S / "src/hal.c", S / "src/runtime.c")
    test("symbiont", U, "test.c", *common, U / "src/symbiont.c")
    test("host", V, "test.c", *host)
    test("repeat", V, "test.c", "-DABYSS_EXACT_REPEAT", *host)
    test("compare", V, "compare.c", host[0])
    if args.soak:
        test("soak", V, "soak.c", *host)
    if args.rv32:
        zig = shutil.which(args.zig)
        headers = Path(zig).resolve().parent / "lib/include"
        if not (headers / "stdint.h").exists():
            parser.error("Use the full Zig 0.13.0 distribution with lib/include next to zig")
        for src in host:
            run(zig, "clang", "-cc1", "-triple", "riscv32-unknown-elf",
                *[arg for feature in "mafdc" for arg in ("-target-feature", "+" + feature)],
                "-target-abi", "ilp32d", "-Os", "-ffreestanding", "-fno-builtin",
                "-ffp-contract=off", "-msmall-data-limit", "0", "-ffunction-sections",
                "-fdata-sections", "-isystem", headers, "-emit-llvm-bc",
                "-o", OUT / (src.stem + ".bc"), src)
        if sys.platform == "win32":
            library = OUT / "reference.dll"
            support = OUT / "float.c"
            support.write_text("int _fltused = 0;", encoding="ascii")
            for src in [*host, support]:
                run(zig, "clang", "-cc1", "-triple", "x86_64-pc-windows-msvc",
                    "-O2", "-ffreestanding", "-ffp-contract=off", "-isystem", headers,
                    "-emit-obj", "-o", OUT / (src.stem + ".obj"), src)
            run(zig, "lld-link", "/dll", "/noentry", "/export:abyss_host",
                "/out:" + str(library), OUT / "crush.obj", OUT / "host.obj", OUT / "float.obj")
        else:
            library = OUT / "reference.so"
            run(*compiler, *flags, "-shared", "-fPIC", *host, "-o", library)
        for layout in ("review", "review-align"):
            elf = OUT / (layout + ".elf")
            run(zig, "ld.lld", "--gc-sections", "-T", V / (layout + ".ld"),
                OUT / "crush.bc", OUT / "host.bc", "-o", elf)
            run(sys.executable, V / "tests/review_rv.py", elf, library)


if __name__ == "__main__":
    main()
