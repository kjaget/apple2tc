# The build machine of the Linux release (packaging/release.cmake). The program
# needs the C library of this release of Ubuntu or a newer one, so the base
# image sets which systems can run it. The packages beyond the compiler are
# those SDL3 looks for; one left out drops that support from the program.
FROM ubuntu:22.04

RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake ninja-build pkg-config \
    libasound2-dev libaudio-dev libdbus-1-dev libdecor-0-dev libdrm-dev libegl1-mesa-dev \
    libfribidi-dev libgbm-dev libgl1-mesa-dev libgles2-mesa-dev libibus-1.0-dev libjack-dev \
    libpipewire-0.3-dev libpulse-dev libsndio-dev libthai-dev libudev-dev libwayland-dev \
    libx11-dev libxcursor-dev libxext-dev libxfixes-dev libxi-dev libxkbcommon-dev \
    libxrandr-dev libxss-dev libxtst-dev \
 && rm -rf /var/lib/apt/lists/*
