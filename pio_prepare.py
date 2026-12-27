Import("env")

from pathlib import Path

project_dir = Path(env.subst("$PROJECT_DIR"))
source_dir = project_dir / "mmdvm-display"
pio_source_dir = project_dir / "platformio-src"
pio_source_dir.mkdir(parents=True, exist_ok=True)

env.Append(CPPFLAGS=[
    "-DUSER_SETUP_LOADED=1",
    "-include",
    str(source_dir / "User_Setup.h"),
])

sketch = b"struct TrafficTaskRequest;\n" + (source_dir / "mmdvm-display.ino").read_bytes()
staged_sketch = pio_source_dir / "mmdvm-display.ino"
if not staged_sketch.exists() or staged_sketch.read_bytes() != sketch:
    staged_sketch.write_bytes(sketch)

for header in source_dir.glob("*.h"):
    staged_header = pio_source_dir / header.name
    content = header.read_bytes()
    if not staged_header.exists() or staged_header.read_bytes() != content:
        staged_header.write_bytes(content)
