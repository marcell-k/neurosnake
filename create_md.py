from pathlib import Path

PATH = Path(__file__).parent
out = ""

for file in PATH.iterdir():
    if str(file).endswith(("c", "h")):
        with file.open() as f:
            content = f.read()
        header = f"--- file: {file.relative_to(PATH)} ---\n"
        out += header + content + "\n"
with Path("out.md").open("w") as f:
    f.write(out)
