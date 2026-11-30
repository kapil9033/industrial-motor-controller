#!/usr/bin/env python3
"""Build-only evidence collection. Never opens a device or flashes firmware."""
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]

def run(args, output=None, capture=False, input_text=None):
    print("+", " ".join(map(str, args)), flush=True)
    return subprocess.run(list(map(str, args)), cwd=ROOT, check=True,
                          stdout=output if output is not None else (subprocess.PIPE if capture else None),
                          text=True, input=input_text).stdout

def main():
    if run(["git", "status", "--porcelain", "--untracked-files=no"], capture=True).strip():
        raise RuntimeError("Tracked working tree must be clean")
    names = ["gcc", "g++", "size", "nm", "objdump", "readelf", "objcopy"]
    tools = {}
    for name in names:
        path = shutil.which("arm-none-eabi-" + name)
        if not path:
            raise RuntimeError("Missing ARM tool: " + name)
        tools[name] = pathlib.Path(path).resolve()
    if len({p.parent for p in tools.values()}) != 1:
        raise RuntimeError("ARM tools must resolve to one toolchain directory")
    run([tools["g++"], "-std=c++17", "-x", "c++", "-fsyntax-only", "-"],
        input_text="#include <cstdint>\n#include <array>\n")
    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    out = pathlib.Path(tempfile.mkdtemp(prefix="phase23-evidence-", dir=build))
    print("Evidence directory:", out, flush=True)
    head = run(["git", "rev-parse", "HEAD"], capture=True).strip()
    with (out / "manifest.txt").open("w") as f:
        f.write("source_commit=" + head + "\n")
        for name, tool in tools.items():
            f.write(str(tool) + "\n")
            f.write(run([tool, "--version"], capture=True))
    for target in ("inverter_protection", "six_step_control", "commissioning_diagnostics"):
        directory = out / target
        source = ROOT / "firmware/target/stm32g474re" / target
        run(["cmake", "-S", source, "-B", directory])
        run(["cmake", "--build", directory, "--parallel"])
        stem = "stm32g474re_" + target
        elf = directory / (stem + ".elf")
        mapfile = directory / (stem + ".map")
        if not mapfile.is_file():
            raise RuntimeError("Missing linker map: " + str(mapfile))
        with (out / "manifest.txt").open("a") as f:
            f.write("\n" + str(elf.relative_to(out)) + "\n")
            f.write("sha256=" + hashlib.sha256(elf.read_bytes()).hexdigest() + "\n")
            f.write(run([tools["size"], elf], capture=True))
            undefined = run([tools["nm"], "-u", elf], capture=True)
            f.write("undefined_symbols=" + (undefined.strip() or "NONE") + "\n")
            if undefined.strip():
                raise RuntimeError("Undefined symbols in " + stem)
        for suffix, args in (
            ("disassembly.txt", [tools["objdump"], "-d", elf]),
            ("symbols.txt", [tools["nm"], "-n", "-C", elf]),
            ("sections.txt", [tools["readelf"], "-h", "-S", "-l", elf]),
            ("vectors.txt", [tools["objdump"], "-s", "-j", ".isr_vector", elf]),
        ):
            with (directory / (stem + "." + suffix)).open("w") as f:
                run(args, output=f)
    if run(["git", "rev-parse", "HEAD"], capture=True).strip() != head or run(
            ["git", "status", "--porcelain", "--untracked-files=no"], capture=True).strip():
        raise RuntimeError("Source changed during collection")
    archive = shutil.make_archive(str(out), "zip", root_dir=out,
                                  base_dir=".")
    print((out / "manifest.txt").read_text())
    print("Evidence archive:", archive)
    print("BUILD_EVIDENCE_COLLECTED; manual binary review still required; G1 HOLD")

if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as exc:
        print("Evidence collection failed:", exc, file=sys.stderr)
        sys.exit(1)
