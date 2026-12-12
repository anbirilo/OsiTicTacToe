# syntax=docker/dockerfile:1

# --- build stage -----------------------------------------------------------
FROM ubuntu:24.04 AS build

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        ninja-build \
        qt6-base-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

RUN cmake -S . -B build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTING=OFF \
    && cmake --build build \
    && cmake --install build --prefix /opt/ttt

# --- runtime stage ---------------------------------------------------------
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        libqt6core6t64 \
        libqt6network6t64 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /opt/ttt /opt/ttt

ENV LD_LIBRARY_PATH=/opt/ttt/lib
ENV TTT_SERVER_BIND=0.0.0.0
ENV TTT_SERVER_PORT=4242

EXPOSE 4242

ENTRYPOINT ["/opt/ttt/bin/tttserver"]
