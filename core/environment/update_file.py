#!/usr/bin/env python3
# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		update_file.py
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		30th November 2026
#		Reviewed :	No
#		Purpose :	Write a generated file only if its contents have changed, so its
#					timestamp (and so everything that depends on it) is left alone
#					when it is regenerated identically.
#
#		Usage :		<generator> | python update_file.py <target>
#						write standard input to <target>
#					python update_file.py <target> <source>
#						copy <source> to <target>
#					python update_file.py --copy <directory> <pattern> ...
#						copy each file matching a pattern into <directory>
#
# ***************************************************************************************
# ***************************************************************************************

import glob
import os
import sys

def update(target, data):
	if os.path.isfile(target):
		with open(target, "rb") as f:
			if f.read() == data:
				return
	with open(target, "wb") as f:
		f.write(data)

args = sys.argv[1:]
if len(args) >= 3 and args[0] == "--copy":
	sources = [s for pattern in args[2:] for s in sorted(glob.glob(pattern))]
	if not sources:
		sys.exit("update_file.py: nothing matches " + " ".join(args[2:]))
	for source in sources:
		with open(source, "rb") as f:
			update(os.path.join(args[1], os.path.basename(source)), f.read())
elif len(args) == 2:
	with open(args[1], "rb") as f:
		update(args[0], f.read())
elif len(args) == 1:
	update(args[0], sys.stdin.buffer.read())
else:
	sys.exit(__doc__ if __doc__ else "usage: update_file.py <target> [<source>] | --copy <directory> <pattern> ...")
