"""Number screenshots for blind review. Check the build, external assets and ordered frames."""

import argparse
import hashlib
import json
import shutil
from pathlib import Path

HEADERS = {".png": b"\x89PNG\r\n\x1a\n", ".bmp": b"BM", ".webp": b"RIFF", ".jpg": b"\xff\xd8\xff", ".jpeg": b"\xff\xd8\xff"}


def digest(path: Path) -> str:
    if not path.is_file() or not path.stat().st_size:
        raise ValueError(f"expected a nonempty file: {path.name}")
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def frame_name(source: Path, index: int, count: int) -> str:
    suffix = source.suffix.lower()
    if suffix not in HEADERS:
        raise ValueError(f"unsupported screenshot format: {source.name}")
    return str(index).zfill(max(3, len(str(count)))) + suffix


def pack(out: Path, build: Path, sources: list[Path], assets: list[Path]) -> None:
    build_hash = digest(build)
    asset_hashes = [digest(asset) for asset in assets]
    for source in sources:
        suffix = source.suffix.lower()
        if not source.is_file() or suffix not in HEADERS:
            raise ValueError(f"expected a PNG, BMP, WebP or JPEG screenshot: {source.name}")
        with source.open("rb") as stream:
            header = stream.read(12)
        if len(header) < 12 or not header.startswith(HEADERS[suffix]) or (suffix == ".webp" and header[8:] != b"WEBP"):
            raise ValueError(f"wrong image header: {source.name}")

    out.mkdir(parents=True)
    folder = out / "frames"
    folder.mkdir()
    entries = []
    for index, source in enumerate(sources, 1):
        frame = folder / frame_name(source, index, len(sources))
        shutil.copyfile(source, frame)
        entries.append({"file": frame.name, "source": source.name, "sha256": digest(frame)})
    manifest = {"build_sha256": build_hash, "asset_sha256": asset_hashes, "frames": entries}
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Packed {len(entries)} frames. Share only the contents of frames/")


def check_frame(frame: Path, entry: object, index: int, count: int) -> None:
    source = entry.get("source") if isinstance(entry, dict) else None
    if not isinstance(entry, dict) or not isinstance(source, str) or source != Path(source).name:
        raise ValueError(f"invalid source for frame {index}")
    if frame.name != frame_name(Path(source), index, count) or frame.name != entry.get("file"):
        raise ValueError(f"wrong filename or order at frame {index}")
    if frame.is_symlink() or digest(frame) != entry.get("sha256"):
        raise ValueError(f"frame {index} differs from manifest")


def check(out: Path, build: Path, assets: list[Path]) -> None:
    manifest = json.loads((out / "manifest.json").read_text(encoding="utf-8"))
    if not isinstance(manifest, dict) or not isinstance(manifest.get("frames"), list) or not manifest["frames"]:
        raise ValueError("invalid or empty frame manifest")
    if digest(build) != manifest.get("build_sha256"):
        raise ValueError("build differs from manifest")
    if [digest(asset) for asset in assets] != manifest.get("asset_sha256", []):
        raise ValueError("external assets differ from manifest")
    entries = manifest["frames"]
    frames = sorted((out / "frames").iterdir())
    if len(frames) != len(entries):
        raise ValueError("frame count differs from manifest")
    for index, (frame, entry) in enumerate(zip(frames, entries, strict=True), 1):
        check_frame(frame, entry, index, len(frames))
    print(f"Build and {len(frames)} ordered frame hashes match.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    packing = commands.add_parser("pack", help="copy screenshots in the given order into a new directory")
    for command in packing, commands.add_parser("check", help="compare the build and numbered frames with the manifest"):
        command.add_argument("out", type=Path)
        command.add_argument("--build", type=Path, required=True)
        command.add_argument("--asset", type=Path, action="append", default=[], help="external asset file, repeat in load order")
    packing.add_argument("frames", type=Path, nargs="+")
    args = parser.parse_args()
    try:
        if args.command == "pack":
            pack(args.out, args.build, args.frames, args.asset)
        else:
            check(args.out, args.build, args.asset)
    except (OSError, ValueError) as error:
        parser.error(str(error))
