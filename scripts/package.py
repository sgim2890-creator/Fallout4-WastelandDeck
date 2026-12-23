"""Create or verify the MO2 archive from an explicit Release tree, never a live mod folder."""
from __future__ import annotations

import argparse
import configparser
import hashlib
import json
import struct
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
VERSION = "0.4.1-beta"
NAME = "WastelandDeck-v" + VERSION
MCM = "MCM/Config/WastelandDeck/"
PLUGIN = "F4SE/Plugins/"
DOCS = "Docs/WastelandDeck/"
NOTICES = ("LICENSE", "CREDITS.md", "THIRD_PARTY_NOTICES.md",
           "DISCLAIMER_KR.txt", "DISCLAIMER_EN.txt", "licenses/CommonLibF4-MIT.txt")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def configuration():
    path = ROOT / "resources"
    ini = configparser.ConfigParser(interpolation=None)
    ini.read(path / PLUGIN / "WastelandDeck.ini", encoding="utf-8-sig")
    require(ini["General"]["Debug"] == ini["General"]["DiagnosticKeys"] == "0",
            "Disable diagnostic keys and verbose logging")
    defaults = configparser.ConfigParser(interpolation=None)
    defaults.optionxform = str
    defaults.read(path / MCM / "settings.ini", encoding="utf-8-sig")
    config = json.loads((path / MCM / "config.json").read_text(encoding="utf-8-sig"))
    require(config["modName"] == "WastelandDeck", "MCM identity")
    controls = [c["id"] for page in config["pages"] for c in page["content"] if "id" in c]
    require(len(set(controls)) == len(controls), "duplicate MCM controls")
    for item in controls:
        key, section = item.split(":")
        require(defaults.has_option(section, key), f"missing MCM setting {item}")
    for i in range(1, 121):
        require(ini[f"Card{i}"]["Enabled"] == "1", f"check default INI for {i}")
        require(f"bCard{i}:Cards" in controls and defaults["Cards"][f"bCard{i}"] == "1",
                f"check MCM for {i}")
    require(len(defaults["Cards"]) == 120, "card count")
    return len(controls)


def payload(build):
    files = {PLUGIN + "WastelandDeck.dll": build / "Release" / "WastelandDeck.dll"}
    for path in (PLUGIN + "WastelandDeck.ini", MCM + "config.json", MCM + "settings.ini"):
        files[path] = ROOT / "resources" / path
    files.update({DOCS + key: ROOT / key for key in NOTICES})
    data = {key: path.read_bytes() for key, path in files.items()}
    dll = data[PLUGIN + "WastelandDeck.dll"]
    offset = struct.unpack_from("<I", dll, 60)[0]
    require(dll[:2] == b"MZ" and dll[offset:offset+6] == b"PE\0\0\x64\x86", "expected PE x64")
    require(VERSION.encode("utf-16le") in dll and b"F4SEPlugin_Load\0" in dll
            and b"F4SEPlugin_Version\0" in dll, "unexpected version or F4SE exports")
    return data


def archive(out, files):
    out.parent.mkdir(exist_ok=True, parents=True)
    with ZipFile(out, "w") as z:
        for name, data in sorted(files.items()):
            info = ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            z.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(out) as z:
        require(not z.testzip() and sorted(z.namelist()) == sorted(files), "archive mismatch")
        for name, data in files.items():
            require(data and z.read(name) == data, f"empty or changed file {name}")
    print(hashlib.sha256(out.read_bytes()).hexdigest(), out.name)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--build", type=Path, default=ROOT / "build")
    cli.add_argument("--out", type=Path, default=ROOT / "dist")
    args = cli.parse_args()
    print(configuration(), "MCM controls checked")
    archive(args.out / (NAME + "-MO2.zip"), payload(args.build))
    archive(args.out / (NAME + "-Disclaimers.zip"),
            {k: (ROOT / k).read_bytes() for k in NOTICES if k.startswith("DISCLAIMER_")})
