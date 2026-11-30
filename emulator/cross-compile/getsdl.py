#!/usr/bin/env python3
# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		getsdl.py
#		Purpose :	Download the SDL3 MinGW development package used to cross compile
#					the Windows emulator, check it, and unpack x86_64-w64-mingw32/ here.
#					(Replaces the copy that was committed to the repository.)
#
# ***************************************************************************************
# ***************************************************************************************

import hashlib
import os
import shutil
import sys
import tarfile
import tempfile
import urllib.request

VERSION = "3.4.20"
URL = "https://github.com/libsdl-org/SDL/releases/download/release-{0}/SDL3-devel-{0}-mingw.tar.gz".format(VERSION)
SHA256 = "d2d3bf3fb97a90b22e908a306d7362631ef1bab229d988fe6669595dc29cd9ed"
PREFIX = "SDL3-{0}/x86_64-w64-mingw32/".format(VERSION)

here = os.path.dirname(os.path.realpath(__file__))
target = os.path.join(here, "x86_64-w64-mingw32")

if os.path.exists(os.path.join(target, "bin", "SDL3.dll")):
	print("SDL3 {0} already present".format(VERSION))
	sys.exit(0)

with tempfile.TemporaryDirectory() as work:
	archive = os.path.join(work, "sdl3.tar.gz")
	print("Downloading " + URL)
	with urllib.request.urlopen(URL) as response, open(archive, "wb") as f:
		shutil.copyfileobj(response, f)

	digest = hashlib.sha256(open(archive, "rb").read()).hexdigest()
	if digest != SHA256:
		sys.exit("SDL3 download has the wrong SHA-256 ({0}), not using it".format(digest))

	unpacked = os.path.join(work, "unpacked")
	with tarfile.open(archive) as tar:
		members = [m for m in tar.getmembers() if m.name.startswith(PREFIX)]
		if hasattr(tarfile, "data_filter"):
			tar.extractall(unpacked, members=members, filter="data")
		else:
			tar.extractall(unpacked, members=members)

	shutil.rmtree(target, ignore_errors=True)
	shutil.move(os.path.join(unpacked, PREFIX), target)
	print("SDL3 {0} unpacked to {1}".format(VERSION, target))
