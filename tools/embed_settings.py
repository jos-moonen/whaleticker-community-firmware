"""Generate the flash-resident settings page for PlatformIO or a host test."""
import gzip
import io
from pathlib import Path


def embed_settings(source, output):
    # Normalize checkout line endings, and omit filenames and timestamps from gzip.
    page = source.read_text(encoding="utf-8").encode("utf-8")
    compressed = io.BytesIO()
    with gzip.GzipFile(fileobj=compressed, mode="wb", filename="", mtime=0) as stream:
        stream.write(page)
    data = compressed.getvalue()
    rows = (", ".join(f"0x{value:02x}" for value in data[i:i+16]) for i in range(0, len(data), 16))
    header = ("#pragma once\nstatic const unsigned char settingsPageGzip[] PROGMEM = {\n"
              + "".join(f"    {row},\n" for row in rows) + "};\n").encode("ascii")
    if not output.is_file() or output.read_bytes() != header:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(header)


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    embed_settings(args.source, args.output)
else:
    Import("env")  # supplied by PlatformIO's SCons environment
    page = Path(env.subst("$PROJECT_DIR")) / "source/html/settings.html"
    include = Path(env.subst("$BUILD_DIR")) / "generated"
    embed_settings(page, include / "settings_page_gzip.h")
    env.Append(CPPPATH=[str(include)])
