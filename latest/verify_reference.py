"""Read-only comparison of extracted RHB factory files or a factory ZIP."""
import hashlib
import json
import sys
from pathlib import Path
from zipfile import ZipFile

def digest(stream):
    value = hashlib.sha256()
    for part in iter(lambda: stream.read(1024 * 1024), b""):
        value.update(part)
    return value.hexdigest()

def verify(location):
    manifest = json.loads(Path(__file__).with_name("reference-hashes.json").read_text())
    versions = {"50.00.07", "50.01.01"}
    archive = None if location.is_dir() else ZipFile(location)
    try:
        names = archive.namelist() if archive else [
            p.relative_to(location).as_posix() for p in location.rglob("*") if p.is_file()
        ]
        for target, hashes in manifest.items():
            matches = [n for n in names if n.casefold() == target.casefold()]
            if len(matches) != 1:
                print(target, "missing or ambiguous")
                versions.clear()
                continue
            name = matches[0]
            with (archive.open(name) if archive else (location / name).open("rb")) as stream:
                actual = digest(stream)
            found = {v for v in ("50.00.07", "50.01.01") if hashes[v] == actual}
            versions.intersection_update(found)
            print(target, ", ".join(sorted(found)) or "unknown content")
    finally:
        if archive:
            archive.close()
    print("Reference match for listed files only:", sorted(versions) or "NONE")
    print("Board compatibility, boot recovery and install acceptance require separate verification.")
    return 0 if versions else 1

if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python verify_reference.py FACTORY_ZIP_OR_EXTRACTED_DIRECTORY")
    sys.exit(verify(Path(sys.argv[1])))
