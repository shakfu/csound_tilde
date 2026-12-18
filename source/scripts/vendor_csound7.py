#!/usr/bin/env python3
"""vendor_csound7.py - stage the Csound 7 macOS framework in vendor/.

A package-manager or /Library/Frameworks Csound is usually Csound 6, so the
build uses the official Csound 7 release instead, without installing it.

Steps:
  1. Fetch csound-macos-<TAG>.zip (or use --zip) and check its SHA-256.
  2. Extract CsoundLib64.framework from the .pkg into vendor/.
  3. Set its install id to @rpath/CsoundLib64.framework/..., so csound~.mxo
     can embed it under Contents/Frameworks.
  4. Remove the driver plugins that need the release's libs/ (PortAudio,
     PortMidi, liblo). Those libs require macOS 26; csound~ does its own
     audio and MIDI I/O, so it needs none of them.

Usage: source/scripts/vendor_csound7.py [--zip PATH]
"""

import argparse
import glob
import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request

TAG = "7.0.0"
SHA256 = "a3fc98b7b5e4bf40de10a904977991ea20f97686e7207c0105e6e91a0f0fce67"
URL = f"https://github.com/csound/csound/releases/download/{TAG}/csound-macos-{TAG}.zip"

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VENDOR = os.path.join(ROOT, "vendor")
FRAMEWORK = os.path.join(VENDOR, "CsoundLib64.framework")
INSTALL_ID = "@rpath/CsoundLib64.framework/Versions/7.0/CsoundLib64"

# Plugins linked against the framework's libs/, removed with it.
DROP_PLUGINS = ("libosc.dylib", "libpmidi.dylib", "librtpa.dylib")


def die(msg):
    sys.exit(f"error: {msg}")


def run(*cmd):
    subprocess.run(cmd, check=True)


def rmtree(path):
    if os.path.islink(path) or os.path.isfile(path):
        os.remove(path)
    elif os.path.isdir(path):
        shutil.rmtree(path)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    if sys.platform != "darwin":
        die("only macOS is vendored; on Windows install Csound 7 and set CSOUND_ROOT")
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--zip", help=f"local copy of csound-macos-{TAG}.zip")
    args = ap.parse_args()

    os.makedirs(VENDOR, exist_ok=True)
    archive = args.zip or os.path.join(VENDOR, f"csound-macos-{TAG}.zip")
    if not os.path.exists(archive):
        print(f">> downloading {URL}", flush=True)
        with urllib.request.urlopen(URL) as resp, open(archive, "wb") as f:
            shutil.copyfileobj(resp, f)
    if sha256(archive) != SHA256:
        die(f"checksum mismatch for {archive}")

    work = os.path.join(VENDOR, "_work")
    for d in (work, FRAMEWORK):
        rmtree(d)
    os.makedirs(work)
    run("unzip", "-q", "-o", archive, "-d", work)
    pkgs = glob.glob(os.path.join(work, "**", "*.pkg"), recursive=True)
    if not pkgs:
        die(f"no .pkg in {archive}")
    pkgdir = os.path.join(work, "pkg")
    payload = os.path.join(work, "payload")
    run("pkgutil", "--expand", pkgs[0], pkgdir)
    os.makedirs(payload)
    run("tar", "xzf", os.path.join(pkgdir, "Payload"), "-C", payload)
    found = glob.glob(os.path.join(payload, "**", "CsoundLib64.framework"), recursive=True)
    if not found:
        die("CsoundLib64.framework not in the package payload")
    shutil.move(found[0], FRAMEWORK)
    rmtree(work)

    rmtree(os.path.join(FRAMEWORK, "libs"))
    for name in DROP_PLUGINS:
        rmtree(os.path.join(FRAMEWORK, "Resources", "Opcodes64", name))

    binary = os.path.join(FRAMEWORK, "Versions", "Current", "CsoundLib64")
    run("install_name_tool", "-id", INSTALL_ID, binary)
    # Ad-hoc: plugins first, then the framework, whose seal covers them.
    for so in glob.glob(os.path.join(FRAMEWORK, "Resources", "Opcodes64", "*.dylib")):
        run("codesign", "--force", "--sign", "-", so)
    run("codesign", "--force", "--sign", "-", FRAMEWORK)

    with open(os.path.join(VENDOR, ".tag"), "w") as f:
        f.write(TAG + "\n")
    print(f">> vendored Csound {TAG}: {FRAMEWORK}")


if __name__ == "__main__":
    main()
