#!/usr/bin/env python3
# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		run_tests.py
#		Purpose :	Run BASIC test programs in the emulator, headless.
#
# ***************************************************************************************
# ***************************************************************************************
#
#	Each test is a BASIC source file (tests/basic/*.bsc) using ASSERT. The runner
#	appends lines that write PASS to a file and then make a system reset (API 1,7),
#	which exits the emulator when it is started with the 'exitonreset' option.
#
#	A failing ASSERT (or any other error) stops the program, so PASS is never
#	written and the emulator does not exit : the test fails when it times out. The
#	runner then reruns it with markers to report the last line that completed.
#
#	Tests must run off their end (no END) and close any file channels they open
#	(channel 7 is used by the runner). Jump over subroutines with GOTO.
#
#	Usage:	python3 core/tests/run_tests.py [--timeout SECONDS] [test.bsc ...]
#
# ***************************************************************************************

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.realpath(os.path.join(os.path.dirname(__file__), "..", ".."))
BIN = os.path.join(ROOT, "bin")
EMULATOR = os.path.join(BIN, "neo.exe" if os.name == "nt" else "neo")

#
#		Appended to every test. Writes the PASS marker, then calls API 1,7 (reset) from
#		a small machine code routine : wait for the API to be free, set function and
#		group, wait for completion. Names are unusual to avoid clashing with the tests.
#
RESETCODE = [0xAD,0x00,0xFF,0xD0,0xFB, 0xA9,0x07,0x8D,0x01,0xFF, 0xA9,0x01,0x8D,0x00,0xFF,
			 0xAD,0x00,0xFF,0xD0,0xFB, 0x60]
EPILOGUE = [
	'open output 7,"result.txt":print #7,"PASS":close 7',  		# channels are 0-7; tests must close theirs
	'zzcode=alloc(32)',
	':'.join('poke zzcode+{0},{1}'.format(i, b) for i, b in enumerate(RESETCODE)),
	'sys zzcode',
	'end',
]

def run_program(lines, timeout, keep=None):
	"""Run BASIC source lines with the epilogue. Returns (passed, timedOut, returncode,
	   files the program left in storage - or the contents of file 'keep', emulator log tail)."""
	work = tempfile.mkdtemp(prefix="neotest_")
	try:
		storage = os.path.join(work, "storage")
		os.mkdir(storage)
		source = os.path.join(work, "test.bsc")
		with open(source, "w") as f:
			f.write("\n".join(lines + EPILOGUE) + "\n")
		tokenised = os.path.join(work, "test.dat")
		r = subprocess.run([sys.executable, os.path.join(BIN, "makebasic.zip"), source, "-o" + tokenised],
						   capture_output=True, text=True)
		if r.returncode != 0:
			return False, False, None, [], "tokenising failed: " + (r.stdout + r.stderr).strip()

		env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
		command = [EMULATOR, os.path.join(BIN, "kernel.bin") + "@FC00", os.path.join(BIN, "basic.bin") + "@800",
				   tokenised + "@page", "path:" + storage, "exitonreset", "exec"]
		log = os.path.join(work, "emulator.log")
		with open(log, "w") as logf:
			p = subprocess.Popen(command, cwd=work, env=env, stdout=logf, stderr=subprocess.STDOUT)
			try:
				p.wait(timeout=timeout)
				timedOut = False
			except subprocess.TimeoutExpired:
				p.kill()  													# emulator can ignore SIGTERM when busy
				p.wait()
				timedOut = True

		result = os.path.join(storage, "result.txt")
		passed = os.path.exists(result) and b"PASS" in open(result, "rb").read()
		with open(log, "rb") as f:
			tail = f.read()[-400:].decode("latin-1").strip()
		if keep is not None:
			kept = os.path.join(storage, keep)
			files = open(kept, "rb").read() if os.path.exists(kept) else None
		else:
			files = os.listdir(storage)
		return passed, timedOut, p.returncode, files, tail
	finally:
		shutil.rmtree(work, ignore_errors=True)

def last_line_reached(lines, timeout):
	"""Rerun with a marker after every line, each overwriting last.txt with its line number,
	   so it holds the last line executed (not the highest line number). 0 if none ran."""
	marked = []
	for n, line in enumerate(lines, 1):
		marked.append(line)
		marked.append('open output 7,"last.txt":print #7,"<{0}>":close 7'.format(n))
	contents = run_program(marked, timeout, keep="last.txt")[3]
	m = re.search(rb"<(\d+)>", contents or b"")
	return int(m.group(1)) if m else 0

def run_test(test_file, timeout):
	"""Run one test, return (passed, message)."""
	with open(test_file) as f:
		lines = f.read().rstrip("\n").split("\n")
	passed, timedOut, returncode, files, tail = run_program(lines, timeout)
	if passed and not timedOut:
		return True, ""
	if passed:
		return False, "wrote PASS but did not exit (is 'exitonreset' supported?)"
	if tail.startswith("tokenising failed"):
		return False, tail
	reason = "timed out - an ASSERT failed or the program stopped" if timedOut else \
			 "emulator exited ({0}) before the end".format(returncode)
	n = last_line_reached(lines, timeout)  									# Find where it stopped.
	if n > 0:
		reason += "\n      last line completed was {0}: {1}".format(n, lines[n-1].strip())
	return False, reason

def main():
	parser = argparse.ArgumentParser(description="Run Neo6502 BASIC tests in the emulator.")
	parser.add_argument("--timeout", type=float, default=15, help="seconds before a test fails (default 15)")
	parser.add_argument("tests", nargs="*", help="test files (default: tests/basic/*.bsc)")
	args = parser.parse_args()

	for needed in (EMULATOR, os.path.join(BIN, "kernel.bin"), os.path.join(BIN, "basic.bin"),
				   os.path.join(BIN, "makebasic.zip")):
		if not os.path.exists(needed):
			sys.exit("Missing {0} - build first (make)".format(needed))

	tests = args.tests or sorted(os.path.join(ROOT, "core", "tests", "basic", f)
								 for f in os.listdir(os.path.join(ROOT, "core", "tests", "basic")) if f.endswith(".bsc"))
	failures = 0
	for t in tests:
		ok, message = run_test(t, args.timeout)
		print("{0}  {1}".format("PASS" if ok else "FAIL", os.path.relpath(t, ROOT)))
		if not ok:
			failures += 1
			print("      " + message)
	print("\n{0} test(s), {1} failed".format(len(tests), failures))
	sys.exit(1 if failures else 0)

if __name__ == "__main__":
	main()
