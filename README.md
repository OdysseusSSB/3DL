# bgfx C starter

## Requirements
All: Git, CMake 3.24+, and a C/C++20 compiler (bgfx is written in C++). The first build needs internet.

- Windows: Visual Studio 2022 or newer with "Desktop development with C++"
- macOS: Xcode command line tools
- Debian/Ubuntu: `sudo apt install build-essential git cmake libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev libxi-dev libxcursor-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev libxkbcommon-dev wayland-protocols libegl1-mesa-dev libdecor-0-dev`
- Arch/CachyOS: `sudo pacman -S --needed base-devel git cmake mesa libglvnd libx11 libxext libxrandr libxi libxcursor libxfixes libxss libxtst wayland wayland-protocols libxkbcommon libdecor`

## Build (same on every OS)
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel 4

## Run
`build/bin/app` (`build\bin\app.exe` on Windows)
