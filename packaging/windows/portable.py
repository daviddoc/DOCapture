"""Build the same UCRT64 portable layout on Windows and cross-build hosts."""
import argparse
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile

PLUGINS = """
platforms/qwindows.dll platforms/qoffscreen.dll tls/qschannelbackend.dll
imageformats/qgif.dll imageformats/qico.dll imageformats/qjpeg.dll imageformats/qwebp.dll
multimedia/ffmpegmediaplugin.dll multimedia/windowsmediaplugin.dll
""".split()
TOOLS = "tesseract.exe pdftotext.exe pdftoppm.exe pdfimages.exe".split()
DATA = {
    "spa.traineddata": "6f2e04d02774a18f01bed44b1111f2cd7f3ba7ac9dc4373cd3f898a40ea6b464",
    "eng.traineddata": "7d4322bd2a7749724879683fc3912cb542f19906c83bcc1a52132556427170b2",
    "osd.traineddata": "9cf5d576fcc47564f11265841e5ca839001e7e6f38ff7f7aacf46d15a96b00ff",
    "pdf.ttf": "c7845420925a23d88ed830a63957b8af85a66a8daf8d9fc90e843673b2ef1a59",
}
SYSTEM = set("""
advapi32 authz avrt bcrypt bcryptprimitives comdlg32 crypt32 d3d11 d3d12 d3d9
dbghelp dnsapi dwmapi dwrite dxgi dxva2 evr gdi32 gdiplus imm32 iphlpapi kernel32
mf mfplat mfreadwrite mpr mscms msimg32 msvcrt mswsock ncrypt netapi32 ntdll
ole32 oleaut32 propsys rpcrt4 secur32 setupapi shcore shell32 shlwapi user32
userenv usp10 uxtheme version winhttp winmm wldap32 ws2_32 wsock32 wtsapi32
xmllite comctl32 cryptbase cfgmgr32 d3dcompiler_47 powrprof normaliz wintrust
winspool ws2help ucrtbase wininet winusb hid kernelbase win32u wtsapi32
""".split())


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def assemble(args, root):
    runtime = root / "runtime"
    runtime.mkdir()
    shutil.copyfile(args.launcher, root / "DOCapture.exe")
    info = subprocess.check_output(["objdump", "-p", str(root / "DOCapture.exe")]).decode(errors="replace")
    if "pei-x86-64" not in info or any(
        not (dep.lower().startswith(("api-ms-", "ext-ms-")) or Path(dep.lower()).stem in SYSTEM)
        for dep in re.findall(r"DLL Name:\s+(\S+)", info)
    ):
        raise ValueError("Launcher must only import Windows system libraries")
    (root / "portable.ini").write_text("[DOCapture]\n", encoding="ascii")
    for name in DATA:
        if digest(args.data / name) != DATA[name]:
            raise ValueError(f"OCR data mismatch: {name}")
        target = runtime / "tessdata" / name
        target.parent.mkdir(exist_ok=True)
        shutil.copyfile(args.data / name, target)
    for folder in ("configs", "tessconfigs"):
        shutil.copytree(args.data / folder, runtime / "tessdata" / folder)
    binaries = {p.name.lower(): p for p in args.bin.iterdir() if p.is_file()}
    queue = [(args.exe, "DOCapture-core.exe")]
    queue.extend((args.plugins / name, name) for name in PLUGINS)
    queue.extend((args.bin / name, name) for name in TOOLS)
    copied = set()
    while queue:
        path, name = queue.pop()
        if name.lower() in copied:
            continue
        target = runtime / name
        target.parent.mkdir(exist_ok=True)
        shutil.copyfile(path, target)
        copied.add(name.lower())
        info = subprocess.check_output(["objdump", "-p", str(target)]).decode(errors="replace")
        if "pei-x86-64" not in info:
            raise ValueError(f"Expected Windows x64: {path}")
        for dep in re.findall(r"DLL Name:\s+(\S+)", info):
            key = dep.lower()
            if key.startswith(("api-ms-", "ext-ms-")) or Path(key).stem in SYSTEM:
                continue
            if key not in binaries:
                raise ValueError(f"{name} requires {dep}")
            source = binaries[key]
            queue.append((source, source.name))
    print(f"{len(copied)} PE x64 files, all non-system DLLs resolved")
    for folder in args.licenses:
        shutil.copytree(folder, runtime / "licenses", dirs_exist_ok=True)
    (runtime / "qt.conf").write_text("[Paths]\nPrefix=.\nPlugins=.\n", encoding="utf-8")
    guide = Path(__file__).with_name("LEEME.in").read_text(encoding="utf-8")
    (runtime / "LEEME.txt").write_text(guide.replace("@VERSION@", args.version), encoding="utf-8")
    entries = sorted(p for p in root.rglob("*") if p.is_file())
    (runtime / "SHA256SUMS.txt").write_text("".join(
        f"{digest(p)}  {p.relative_to(root).as_posix()}\n" for p in entries
    ), encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser()
    for arg in ("exe", "launcher", "bin", "plugins", "data", "out"):
        parser.add_argument("--" + arg, required=True, type=Path)
    parser.add_argument("--licenses", type=Path, action="append", required=True)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", args.version):
        parser.error("Expected X.Y.Z")
    args.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.out) as temp:
        root = Path(temp) / "portable"
        root.mkdir()
        assemble(args, root)
        name = f"DOCapture-{args.version}-Windows-Portable-x64.zip"
        archive = Path(temp) / name
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            for path in sorted(root.rglob("*")):
                if path.is_file():
                    z.write(path, path.relative_to(root).as_posix())
        with zipfile.ZipFile(archive) as z:
            if z.testzip() is not None:
                raise ValueError("Invalid ZIP")
        archive.replace(args.out / name)
        (args.out / "SHA256SUMS-windows.txt").write_text(
            f"{digest(args.out / name)}  {name}\n", encoding="ascii")


if __name__ == "__main__":
    main()
