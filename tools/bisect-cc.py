"""Find which functions of a K&R source crash Acorn's C compiler.

Compiles the file's declarations with each function, or group of functions,
on the machine that tools/build-panos.sh left at the Panos prompt.

    python3 tools/bisect-cc.py src/chess.c [functions-per-group]
"""
import pathlib, re, subprocess, sys

root_dirpath = pathlib.Path(__file__).resolve().parent.parent
work_dirpath = root_dirpath / "build" / "bisect"
work_dirpath.mkdir(parents=True, exist_ok=True)

def console(*argv):
    return subprocess.run([root_dirpath / "tools/console.sh", *argv], capture_output=True, text=True).stdout

def split(text):
    """The declarations, then (name, text) for each function."""
    starts = [m.start() for m in re.finditer(r"^[A-Za-z_]\w*\([\w, ]*\)\n", text, re.M)]
    ends = starts[1:] + [len(text)]
    return text[:starts[0]], [(re.match(r"\w+", text[s:]).group(), text[s:e]) for s, e in zip(starts, ends)]

def compiles(text):
    (work_dirpath / "bis.c").write_text(text)
    console("put", str(work_dirpath / "bis.c"))
    out = console("run", "cc dfs::0.bis", "--prompt", "->", "--timeout", "3000")
    bad = [l for l in out.splitlines()[2:] if l.strip() and not l.startswith("->")]
    return not bad, "\n".join(bad)

if __name__ == "__main__":
    head, functions = split(pathlib.Path(sys.argv[1]).read_text())
    size = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    print(len(functions), "functions;", "declarations alone:", compiles(head), flush=True)
    for i in range(0, len(functions), size):
        group = functions[i:i + size]
        ok, message = compiles(head + "".join(t for _, t in group))
        print("ok  " if ok else "FAIL", " ".join(n for n, _ in group), message, flush=True)
