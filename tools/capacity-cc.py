"""Find how much of a source Acorn's C compiler accepts in one file.

    python3 tools/capacity-cc.py src/chess.c
"""
import importlib, pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).parent))
bisect = importlib.import_module("bisect-cc")

head, functions = bisect.split(pathlib.Path(sys.argv[1]).read_text())
low, high = 9, len(functions)          # low compiles, high does not
while high - low > 1:
    middle = (low + high) // 2
    text = head + "".join(t for _, t in functions[:middle])
    ok, message = bisect.compiles(text)
    print(middle, "functions", len(text), "bytes", text.count("\n"), "lines", "ok" if ok else message, flush=True)
    low, high = (middle, high) if ok else (low, middle)
print("fails on adding", functions[low][0])
