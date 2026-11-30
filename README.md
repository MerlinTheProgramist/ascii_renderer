# Ascii Video Converter
made in c++20

## How to use
```bash
git clone --recurse-submodules <THIS REPO>
cd ascii_video
make video_converter
./video_converter -h
```
or launch the demo:
```bash
make 3d_demo
./3d_demo
```

## Features
- works on any font (provided the fontface file)
- 3 modes of operation
- user defined resolution
- ANSI color mode

## Requirements
- `libav` (ffmpeg library)
- `raylib`
- `raylib-cpp`

## ToDo
- save/load precalculated font kernels
- exporting as asciicast file
