#!/usr/bin/env python3
# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		check_api_include.py
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		30th November 2026
#		Reviewed :	No
#		Purpose :	Check that examples/assembly/neo6502.asm.inc matches the API.
#
#					Every API_GROUP_xxx / API_FN_xxx constant must be a real group and
#					function, and every function in the API definitions (the files
#					dispatch.config includes) must have a constant. Exits with status 1
#					and lists the differences if not.
#
#		Usage :		python3 core/tests/check_api_include.py
#
# ***************************************************************************************
# ***************************************************************************************

import os
import re
import sys

ROOT = os.path.realpath(os.path.join(os.path.dirname(__file__), "..", ".."))
CONFIG = os.path.join(ROOT, "core", "firmware", "common", "config")
INCLUDE = os.path.join(ROOT, "examples", "assembly", "neo6502.asm.inc")

#
#		Read the API definitions : group -> (name, {function number : name})
#
def readAPI():
	groups = {}
	current = [None]
	def parse(fileName):
		for line in open(os.path.join(CONFIG, fileName), encoding="utf-8"):
			line = line.strip()
			if line.startswith("include "):
				parse(line.split()[1])
				continue
			m = re.match(r"GROUP\s+(\d+)\s+(.*)", line)
			if m:
				current[0] = int(m.group(1))
				groups.setdefault(current[0], (m.group(2), {}))
				continue
			m = re.match(r"FUNCTION\s+(\d+)\s+(.*)", line)
			if m:
				groups[current[0]][1][int(m.group(1))] = m.group(2)
	parse("dispatch.config")
	return groups

#
#		Read the include file : [(group constant, group number, [(function constant, number)])]
#
def readInclude():
	sections = []
	for line in open(INCLUDE, encoding="utf-8"):
		m = re.match(r"(API_GROUP_\w+)\s*=\s*#\$([0-9A-Fa-f]+)\s*;\s*API function group", line)
		if m:
			sections.append((m.group(1), int(m.group(2), 16), []))
			continue
		m = re.match(r"(API_FN_\w+)\s*=\s*#\$([0-9A-Fa-f]+)\s*;\s*API function\b", line)
		if m and sections:
			sections[-1][2].append((m.group(1), int(m.group(2), 16)))
	return sections

api = readAPI()
errors = []
covered = {}
for groupName, group, functions in readInclude():
	if group not in api:
		errors.append("{0} = ${1:02X} : there is no group {1}".format(groupName, group))
		continue
	covered.setdefault(group, set())
	for fnName, fn in functions:
		if fn not in api[group][1]:
			errors.append("{0} = ${1:02X} : group {2} ({3}) has no function {1}".format(fnName, fn, group, api[group][0]))
		covered[group].add(fn)
for group in sorted(api):
	for fn in sorted(api[group][1]):
		if fn not in covered.get(group, set()):
			errors.append("no constant for group {0} ({1}) function {2} ({3})".format(group, api[group][0], fn, api[group][1][fn]))

if errors:
	print("examples/assembly/neo6502.asm.inc does not match the API:")
	for e in errors:
		print("  " + e)
	sys.exit(1)
print("neo6502.asm.inc matches the API ({0} groups, {1} functions)".format(len(api), sum(len(f) for _, f in api.values())))
