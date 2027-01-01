# Self-contained browser profiling environment for GTAms (A'DAM Vibecity).
# Debian trixie: Mesa 25.x + Chromium ~140 understand the AMD Strix Halo iGPU;
# Node 22 comes from the official tarball (trixie's node is too old for WebSocket).
#   podman build -t gtams-prof tmp/prof-env
#   podman run --rm --device /dev/dri --group-add=keep-groups \
#     -v /path/to/gtams-wasm:/src -w /src gtams-prof bash tmp/prof-env/run_prof.sh [prof.mjs args...]
FROM docker.io/library/debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
      chromium python3 ca-certificates curl xz-utils \
      libgl1 libegl1 libgl1-mesa-dri libgbm1 \
      mesa-vulkan-drivers libvulkan1 vulkan-tools \
      libasound2t64 fonts-liberation \
    && rm -rf /var/lib/apt/lists/*
RUN curl -fsSL -o /tmp/node.tar.xz https://nodejs.org/dist/v22.24.0/node-v22.24.0-linux-x64.tar.xz \
    && tar -xJf /tmp/node.tar.xz --strip-components=1 -C /usr/local \
    && rm /tmp/node.tar.xz \
    && node --version
ENV CHROME=/usr/bin/chromium
WORKDIR /src
