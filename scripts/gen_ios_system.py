"""Writes lib/sys/ios/libSystem.txt: what iOS's libSystem exports, from the stub in Xcode's SDK.
gen_ios_system.py [the SDK's folder]"""
import re, subprocess, sys, os

sdk = sys.argv[1] if len(sys.argv) > 1 else subprocess.check_output(
	["xcrun", "--sdk", "iphoneos", "--show-sdk-path"], text=True).strip()
text = open(sdk + "/usr/lib/libSystem.B.tbd").read()
names = {}
for part in re.finditer(r"- targets:\s*\[(.*?)\](.*?)(?=\n  - targets:|\n[a-z-]+:|\n---|\n\.\.\.|\Z)", text, re.S):
	if not {"arm64-ios", "arm64e-ios"} & {x.strip() for x in part[1].split(",")}:
		continue
	for kind, inside in re.findall(r"(weak-symbols|thread-local-symbols|symbols):\s*\[(.*?)\]", part[2], re.S):
		for name in re.findall(r"[^\s,'\"]+", inside):
			# `$ld$...` speaks to the linker about versions older than ours.
			if not name.startswith("$ld$"):
				names[name] = {"weak-symbols": " w", "thread-local-symbols": " t"}.get(kind, "")
version = re.search(r"current-version:\s*([\d.]+)", text)[1]
version = ".".join((version.split(".") + ["0", "0"])[:3])
lines = ["mete-syslib 1", "install-name /usr/lib/libSystem.B.dylib", "current-version " + version,
	"compat-version 1.0.0", "[arm64]"] + sorted(n + f for n, f in names.items())
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../lib/sys/ios/libSystem.txt")
os.makedirs(os.path.dirname(out), exist_ok=True)
open(out, "w").write("\n".join(lines) + "\n")
