"""Build a local browser terrain viewer from your own extracted PHSaD files."""
import argparse
import base64
import json
from pathlib import Path


REGIONS = {
    "Hawaii": (720, 480), "iwo": (60, 240), "marianna": (240, 960),
    "midway": (60, 60), "okinawa": (240, 180), "solomon": (960, 600),
    "philipp": (660, 1080),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("terra_dir", type=Path)
    parser.add_argument("--output", type=Path, default=Path("terrain-viewer.html"))
    args = parser.parse_args()
    regions = {}
    for region, (width, height) in REGIONS.items():
        source = args.terra_dir / (region + ".raw")
        if not source.is_file():
            continue
        raw = source.read_bytes()
        if len(raw) != width * height * 2:
            parser.error(f"Unexpected size for {source.name}")
        regions[region] = {"raw": base64.b64encode(raw).decode("ascii")}
    if not regions:
        parser.error("No supported regional .raw files found")
    template = Path(__file__).with_name("terrain_viewer.template.html").read_text(encoding="utf-8")
    with args.output.open("x", encoding="utf-8") as built:
        built.write(template.replace("__LOCAL_TERRAIN_DATA__", json.dumps(regions)))
    print(args.output.resolve())


if __name__ == "__main__":
    main()
