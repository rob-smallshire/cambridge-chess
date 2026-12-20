"""Type lines at the console's machine and take pictures of its screen.

    uv run --project ../beebium/clients/beebium-python-client --with pillow \
        python tools/screen.py OUT.png [LINE SECONDS]...

Unlike tools/console.sh this has no serial copy of the output, which would hold
the machine to 960 bytes a second, so it shows the true speed of the display.
"""
import json, pathlib, sys, time
from beebium.client import Beebium

root_dirpath = pathlib.Path(__file__).resolve().parent.parent
target = json.loads((root_dirpath / "build/console/default.json").read_text())["target"]
out_filepath, *script = sys.argv[1:]
with Beebium.connect(target) as bbc:
    for line, seconds in zip(script[::2], script[1::2]):
        bbc.keyboard.type(line + "\r")
        time.sleep(float(seconds))
    image = bbc.video.capture_frame().to_pil_image().convert("RGB")
    print(image.size)
    if image.height < 400:
        image = image.resize((image.width, image.height * 2), 0)
    image.save(out_filepath)
