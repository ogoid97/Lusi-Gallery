"""Pack only direct children of photos/ and photos/hidden/ in that order."""
import argparse
import os
from pathlib import Path
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parent
LIMIT = 15 * 1024 * 1024
W, H = 170, 320

def encode(path):
    with Image.open(path) as src:
        im = ImageOps.exif_transpose(src).convert("RGBA")
    w = round(im.width * H / im.height)
    if w < 1 or w > 65535 or w*H*2 > LIMIT:
        raise ValueError(f"Unsupported scaled width for {path.name}")
    if im.height != H:
        im = im.resize((w,H), Image.Resampling.LANCZOS)
    # Pad portraits narrower than the panel without cutting off faces.
    rgb = Image.new("RGB", (max(w,W),H))
    rgb.paste(im, ((rgb.width-w)//2,0), im)
    data = bytearray()
    for r,g,b in (rgb.get_flattened_data() if hasattr(rgb,"get_flattened_data") else rgb.getdata()):
        data.extend(((r&248)|(g>>5), ((g&28)<<3)|(b>>3)))
    return rgb.width, data

def main():
    os.umask(0o077)
    parser = argparse.ArgumentParser()
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--demo", action="store_true", help="Unprotected test images only")
    mode.add_argument("--private", action="store_true", help="Require protected build settings")
    args = parser.parse_args()
    header = ROOT/"main/album.h"
    binary = ROOT/"main/gallery.bin"
    header.unlink(missing_ok=True)
    binary.unlink(missing_ok=True)
    data, rows, counts = bytearray(), [], []
    for folder in (ROOT/"photos", ROOT/"photos/hidden"):
        if not folder.is_dir() or folder.is_symlink():
            raise SystemExit(f"Create a local folder at {folder}")
        paths = sorted((p for p in folder.iterdir() if p.is_file() and not p.is_symlink()
                        and not p.name.startswith(".") and p.suffix.lower() in
                        {".jpg",".jpeg",".png",".bmp",".webp"}), key=lambda p:p.name)
        if not paths:
            raise SystemExit(f"No supported images in {folder}")
        counts.append(len(paths))
        for path in paths:
            width, buf = encode(path)
            rows.append(f"    {{{len(data)}, {width}, {H}}},")
            data.extend(buf)
    print(f"Primary {counts[0]} | Hidden {counts[1]} | RGB565 {len(data):,} / {LIMIT:,} bytes")
    if len(data)>LIMIT:
        raise SystemExit("Over 15 MiB. Remove images or reduce panorama widths and repack.")
    binary.write_bytes(data)
    header.write_text(f"#define PRIVATE_ALBUM {int(args.private)}\n#define PRIMARY_COUNT {counts[0]}\n"
                      "static const Photo album[] = {\n"+"\n".join(rows)+"\n};\n")
    if args.demo:
        print("Demo only. All images are recoverable from flash.")
if __name__ == "__main__":
    main()
