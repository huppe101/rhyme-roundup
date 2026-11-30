# The compiler for the Linux build (see make_linux.sh). An old Ubuntu on purpose: a program linked
# against its glibc (2.31) also runs on every newer distribution.
FROM ubuntu:20.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        gcc libc6-dev libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
    && rm -rf /var/lib/apt/lists/*
