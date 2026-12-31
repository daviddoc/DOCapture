"""Combine the two verified desktop artifacts from one build, without user data."""
import hashlib
from pathlib import Path, PurePosixPath
import re
import sys
import tempfile
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verified(folder, name, platform):
    path = folder / name
    manifest = (folder / f"SHA256SUMS-{platform}.txt").read_text().strip()
    with path.open("rb") as stream:
        actual = hashlib.file_digest(stream, "sha256").hexdigest()
    if manifest != f"{actual}  {name}":
        raise ValueError(f"Incorrect version or digest for {name}")
    return path


def build(linux, windows, output):
    root = Path(__file__).resolve().parents[1]
    version = re.search(r"project\(DOCapture VERSION (\d+\.\d+\.\d+) ", (root / "CMakeLists.txt").read_text())[1]
    base = f"DOCapture-{version}"
    binary = verified(linux, base + "-linux-x86_64", "linux")
    archive = verified(windows, base + "-Windows-Portable-x64.zip", "windows")
    if not binary.read_bytes().startswith(b"\x7fELF"):
        raise ValueError("Invalid Linux executable")
    target = output / (base + "-Linux-Windows-Portable-x64.zip")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output) as temp, zipfile.ZipFile(archive) as src:
        partial = Path(temp) / target.name
        manifest = src.read("runtime/SHA256SUMS.txt")
        rows = manifest.decode().splitlines()
        expected = {name: checksum for checksum, name in (line.split("  ", 1) for line in rows)}
        names = src.namelist()
        if (len(set(n.casefold() for n in names)) != len(names) or len(expected) != len(rows)
                or set(names) != set(expected) | {"runtime/SHA256SUMS.txt"}):
            raise ValueError("Duplicate or unexpected Windows archive members")
        required = {"DOCapture.exe", "portable.ini"} | {"runtime/" + name for name in (
            "DOCapture-core.exe", "platforms/qwindows.dll", "tesseract.exe", "pdftotext.exe",
            "pdfimages.exe", "pdftoppm.exe", "tessdata/spa.traineddata", "tessdata/eng.traineddata")}
        if not required <= set(expected):
            raise ValueError("Missing portable components")
        extras = {binary.name: binary.read_bytes(),
                  "runtime/LEEME-PORTABLE.md": (root / "docs/PORTABLE.md").read_bytes(),
                  "runtime/SHA256SUMS-linux.txt": (linux / "SHA256SUMS-linux.txt").read_bytes()}
        with zipfile.ZipFile(partial, "w", zipfile.ZIP_DEFLATED) as out:
            for name in names:
                path = PurePosixPath(name)
                if (not path.parts or path.is_absolute() or ".." in path.parts or "\\" in name
                        or ":" in name or path.parts[0].lower() in {"config", "captures", "projects"}
                        or name.casefold() in {f.casefold() for f in extras}):
                    raise ValueError(f"Invalid archive entry {name}")
                data = src.read(name)
                if name != "runtime/SHA256SUMS.txt" and digest(data) != expected[name]:
                    raise ValueError(f"Damaged Windows component {name}")
                out.writestr(name, data)
            for name, data in extras.items():
                entry = zipfile.ZipInfo(name)
                entry.create_system = 3
                entry.external_attr = (0o100755 if name == binary.name else 0o100644) << 16
                out.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED)
        with zipfile.ZipFile(partial) as result:
            if result.testzip() or not (result.getinfo(binary.name).external_attr >> 16 & 0o111):
                raise ValueError("Invalid combined ZIP or missing execute bit")
        partial.replace(target)
    with target.open("rb") as stream:
        checksum = hashlib.file_digest(stream, "sha256").hexdigest()
    (output / "SHA256SUMS-combined.txt").write_text(f"{checksum}  {target.name}\n")
    print(f"{version} verified {len(expected)} Windows files and Linux binary. SHA-256 {checksum}")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit("Usage: python3 packaging/combined.py LINUX_DIR WINDOWS_DIR OUTPUT_DIR")
    build(*map(Path, sys.argv[1:]))
