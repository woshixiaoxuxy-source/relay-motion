# Relay Motion

**A customizable particle logo reveal and a matching app launch clip.**
两束光从左向右画出一张会眨眼的笑脸，最后扫出你的图标和名称。一次渲染生成品牌短片、启动动画和首尾静帧。

![Relay Motion — two light trails draw a smiling face and reveal a logo](preview.gif)

[下载完整示例 · 8 秒](examples/film.mp4) · [下载启动示例 · 1.6 秒](examples/launch.mp4)

## Quick start · 快速开始

需要 Python 3.10+、支持 C++17 的编译器和带 libx264 的 FFmpeg。已在 macOS 测试。默认示例使用程序生成的图案和 Pillow 内置字体，无需下载额外素材。

```bash
git clone https://github.com/woshixiaoxuxy-source/relay-motion.git
cd relay-motion
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python render.py
```

## Customize · 换成自己的品牌

```bash
python render.py --name "Orbit" --logo ./icon.png \
  --primary "#8866ff" --accent "#38ffcd" --out ./output/orbit
```

| Option | 用法 |
| --- | --- |
| `--logo` | 本地图标，建议透明 PNG。等比缩放，空白区域补透明。 |
| `--name` | 单行名称，最多 64 个字符，长名称自动缩小。用 `--name ""` 隐藏文字。 |
| `--font` | 本地 TTF 或 OTF 文件。中文名称请指定包含所需汉字的字体。 |
| `--primary` / `--accent` | 两束光的颜色，建议使用明亮的十六进制色值。 |
| `--out` | 默认写入 `output/`，重复运行会覆盖同名输出。 |

## Output · 输出

| File | Content |
| --- | --- |
| `film.mp4` | 8 s · 480 frames |
| `launch.mp4` | 1.6 s · 96 frames · 5.50–7.10 s of the film |
| `first.jpg` | Poster while the video loads |
| `still.jpg` | Final frame for reduced motion or playback failure |

Both videos are silent H.264, 1920 × 1080 at 60 fps. The GIF above is a 15 fps preview.

启动时用首帧占位，视频静音播放一次，等播放结束和应用就绪后再淡出。用户开启减少动态效果时直接显示尾帧。WebKit 内嵌播放需确保服务器返回 `video/mp4` 并支持 HTTP 字节范围请求。

## Development

Run `python -m unittest` to check logo sizing, title fitting and palette selection.
`render.py` prepares the artwork and streams RGB frames to FFmpeg. Set `CXX` to select a compiler.
`relay.cpp` defines the paths, particles and timing. Trails sample earlier positions of their leading light. Each render checks for backwards motion before drawing the first frame.
