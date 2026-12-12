"""Build a silent logo film and its matching app launch clip."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from PIL import Image, ImageColor, ImageDraw, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parent


def rgb(value):
    try:
        return ImageColor.getrgb(value)[:3]
    except ValueError as exc:
        raise argparse.ArgumentTypeError(str(exc)) from exc


def palette(primary, accent):
    def vector(color, gain):
        return 'V{' + ','.join(f'{gain * (v / 255)**2:.6f}f' for v in color) + '}'

    return f"""constexpr V pearl{{.87f,1,1}};
constexpr V blue={vector(primary, 1.63)}, green={vector(accent, 1.18)};
constexpr V cyan={vector(primary, 1.3)} + V{{.05f,.33f,.25f}};
constexpr V mint={vector(accent, .72)} + V{{0,.22f,.26f}};
"""


def logo(args):
    if args.logo:
        with Image.open(args.logo) as original:
            mark = ImageOps.exif_transpose(original).convert("RGBA")
        if not mark.getbbox():
            raise ValueError("The logo is fully transparent")
        return ImageOps.pad(mark, (348, 348), method=Image.Resampling.LANCZOS)

    # Three staggered luminous slashes, drawn at 4x for smooth diagonal edges.
    icon = Image.new("RGBA", (1392, 1392))
    draw = ImageDraw.Draw(icon)
    for i, color in enumerate([args.primary, (240, 251, 255), args.accent]):
        x, y = 364 + 310*i, 696 + (0, -94, 0)[i]
        draw.rounded_rectangle((x-111, y-380, x+111, y+380), 111, fill=color)
    return icon.rotate(-24, Image.Resampling.BICUBIC).resize((348, 348), Image.Resampling.LANCZOS)


def title(args):
    frame = Image.new("L", (500, 150))
    if not args.name.strip():
        return frame
    if len(args.name) > 64 or '\n' in args.name:
        raise ValueError("Use a single line of up to 64 characters")
    font = (ImageFont.truetype(str(args.font), 360) if args.font
            else ImageFont.load_default(size=360))
    l, t, r, b = font.getbbox(args.name)
    mask = Image.new("L", (r-l, b-t))
    ImageDraw.Draw(mask).text((-l, -t), args.name, font=font, fill=255)
    mask.thumbnail((460, 94), Image.Resampling.LANCZOS)
    frame.paste(mask, ((500-mask.width)//2, (150-mask.height)//2))
    return frame


def build(args, work):
    (work / "badge.raw").write_bytes(logo(args).tobytes())
    (work / "type.raw").write_bytes(title(args).tobytes())
    (work / "palette.h").write_text(palette(args.primary, args.accent))
    compiler = os.getenv("CXX", "c++")
    subprocess.run([compiler, "-std=c++17", "-O3", "-pthread", "-I", work,
                    ROOT / "relay.cpp", "-o", work / "render"], check=True)
    video = ["-an", "-c:v", "libx264", "-preset", "fast", "-crf", "15",
             "-colorspace", "bt709", "-color_primaries", "bt709",
             "-color_trc", "bt709", "-movflags", "+faststart"]
    filters = ("[0:v]scale=out_color_matrix=bt709,format=yuv420p,split=2[a][b];"
               "[b]trim=start_frame=330:end_frame=426,setpts=PTS-STARTPTS[launch]")
    files = ["film.mp4", "launch.mp4"]
    with subprocess.Popen([work / "render"], cwd=work, stdout=subprocess.PIPE) as renderer:
        try:
            subprocess.run(["ffmpeg", "-v", "error", "-f", "rawvideo", "-pixel_format", "rgb24",
                            "-video_size", "1920x1080", "-framerate", "60", "-i", "pipe:0",
                            "-filter_complex", filters, "-map", "[a]", *video, work / files[0],
                            "-map", "[launch]", *video, work / files[1]],
                           stdin=renderer.stdout, check=True)
        finally:
            renderer.stdout.close()
    if renderer.returncode:
        raise RuntimeError("Frame rendering failed")
    for n, name in [(0, "first.jpg"), (95, "still.jpg")]:
        subprocess.run(["ffmpeg", "-v", "error", "-i", work / files[1], "-vf",
                        f"select=eq(n\\,{n})", "-frames:v", "1", "-q:v", "1", work / name],
                       check=True)
        files.append(name)
    args.out.mkdir(parents=True, exist_ok=True)
    for name in files:
        shutil.copyfile(work / name, args.out / name)
    print("Rendered:", args.out.resolve())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--name", default="Relay", help="Wordmark, or an empty string to hide")
    parser.add_argument("--logo", type=Path, help="Transparent PNG or other Pillow-readable file")
    parser.add_argument("--font", type=Path, help="TTF or OTF with support for your text")
    parser.add_argument("--primary", type=rgb, default="#2090ff")
    parser.add_argument("--accent", type=rgb, default="#9bff38")
    parser.add_argument("--out", type=Path, default=Path("output"))
    with tempfile.TemporaryDirectory(prefix="relay-") as directory:
        build(parser.parse_args(), Path(directory))
