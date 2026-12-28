"""Writes lib/sys/android/: what the libraries of Android that the standard library uses export to
every program since Android 10, from the maps in Android's source.
gen_android_system.py [a folder with libc.map.txt...]"""
import base64, os, re, sys, urllib.request

API = 29
URL = "https://android.googlesource.com/platform/%s/%s.map.txt?format=TEXT"
# Each library, and where its map is.
LIBRARIES = {
	"libc": "bionic/+/refs/heads/main/libc", "libm": "bionic/+/refs/heads/main/libm", "libdl": "bionic/+/refs/heads/main/libdl",
	"libandroid": "frameworks/base/+/refs/heads/main/native/android", "liblog": "system/logging/+/refs/heads/main/liblog",
	"libaaudio": "frameworks/av/+/refs/heads/main/media/libaaudio/src",
}
ARCHES = {"arm", "arm64", "x86", "x86_64", "riscv64"}
# Names for the system's own parts, or not there for a new program.
HIDDEN = {"apex", "llndk", "systemapi", "platform-only", "future"}

def is_there(tags):
	"""Whether a name with these tags is in the 64-bit Arm library of that version."""
	arches = ARCHES & set(tags)
	if arches and "arm64" not in arches or HIDDEN & set(tags):
		return False
	since = dict(t.split("=", 1) for t in tags if "=" in t)
	since = since.get("introduced-arm64", since.get("introduced", "0"))
	return since.isdigit() and int(since) <= API

def names_of(text):
	names, inside, is_global = {}, False, True
	for line in text.splitlines():
		code, _, note = line.partition("#")
		code, tags = code.strip(), note.split()
		if code.endswith("{"):
			version = code.split()[0]
			inside = is_there(tags) and not re.search("PRIVATE|DEPRECATED|PLATFORM", version)
			is_global = True
		elif code in ("global:", "local:"):
			is_global = code == "global:"
		elif inside and is_global and re.fullmatch(r"\w+;", code) and is_there(tags):
			names[code[:-1]] = " w" if "weak" in tags else ""
	return names

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../lib/sys/android")
os.makedirs(out, exist_ok=True)
for lib, folder in LIBRARIES.items():
	if len(sys.argv) > 1:
		text = open(os.path.join(sys.argv[1], lib + ".map.txt")).read()
	else:
		text = base64.b64decode(urllib.request.urlopen(URL % (folder, lib)).read()).decode()
	lines = ["mete-syslib 1", "install-name %s.so" % lib, "current-version 1.0.0", "compat-version 1.0.0", "[arm64]"]
	lines += sorted(n + f for n, f in names_of(text).items())
	open(os.path.join(out, lib + ".txt"), "w").write("\n".join(lines) + "\n")
