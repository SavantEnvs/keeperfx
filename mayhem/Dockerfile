# syntax=docker/dockerfile:1.7
# KeeperFX commit image: save-codec fuzz harnesses + upstream's save tests (mayhem/build.sh, mayhem/test.sh).
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# The saved-struct headers include SDL3 headers (compile time only; upstream's tests/save/build.sh fetches
# the MinGW devel tarball of the SDL3 version in build/cmake/modules/Dependencies.cmake). Pinned by sha256
# into /opt/toolchains/deps so build.sh never touches the network (SPEC §6.2 item 19).
USER root
ARG SDL3_VER=3.4.18
ARG SDL3_SHA256=049b9dd711e3fb3f8d84feb998dfec54a75e17cf539c4a80ff4d058d839771cf
RUN d=/opt/toolchains/deps/sdl3-headers-${SDL3_VER} && mkdir -p "$d/src" \
 && curl -fsSL --retry 5 -o /tmp/sdl3.tgz \
      "https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VER}/SDL3-devel-${SDL3_VER}-mingw.tar.gz" \
 && echo "${SDL3_SHA256}  /tmp/sdl3.tgz" | sha256sum -c - \
 && tar -xzf /tmp/sdl3.tgz --strip-components=1 -C "$d/src" \
 && cp -r "$d/src/i686-w64-mingw32/include" "$d/include" \
 && rm -f /tmp/sdl3.tgz && chmod -R a+rX,go-w "$d"

# The game itself (the rules-cfg target links the whole Linux keeperfx build minus its entry point).
# Its CMake build wants these system libraries (build/cmake/modules/Dependencies.cmake, Linux branch) ...
RUN apt-get update && apt-get install -y --no-install-recommends \
      libavformat-dev libavcodec-dev libswresample-dev libavutil-dev libopenal-dev libluajit-5.1-dev \
      libspng-dev libminizip-dev libgl-dev libglx-dev libpng-dev libjpeg-dev libzstd-dev libssl-dev \
      libminiupnpc-dev libnatpmp-dev \
 && rm -rf /var/lib/apt/lists/*
# ... SDL3 + SDL3_image (CMake would FetchContent them; prebuilt here, uninstrumented, found via pkg-config) ...
ARG SDL3_SRC_SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
ARG SDL3_IMG_VER=3.4.6
ARG SDL3_IMG_SHA256=d2e4637ae700f72e5196b8fbd749850ed2e5e1e09c5a5be8d06ff55aaccf3b01
RUN d=/opt/toolchains/deps/sdl3-${SDL3_VER} && mkdir -p "$d/src" && cd "$d/src" \
 && curl -fsSL --retry 5 -o sdl3.tgz "https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VER}/SDL3-${SDL3_VER}.tar.gz" \
 && echo "${SDL3_SRC_SHA256}  sdl3.tgz" | sha256sum -c - \
 && curl -fsSL --retry 5 -o sdl3_image.tgz "https://github.com/libsdl-org/SDL_image/releases/download/release-${SDL3_IMG_VER}/SDL3_image-${SDL3_IMG_VER}.tar.gz" \
 && echo "${SDL3_IMG_SHA256}  sdl3_image.tgz" | sha256sum -c - \
 && tar xzf sdl3.tgz && tar xzf sdl3_image.tgz && rm -f sdl3.tgz sdl3_image.tgz \
 && CC=clang CXX=clang++ cmake -S "SDL3-${SDL3_VER}" -B /tmp/sdl3-b -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_C_FLAGS="-g -gdwarf-3" -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX="$d" \
 && ninja -C /tmp/sdl3-b install \
 && CC=clang CXX=clang++ cmake -S "SDL3_image-${SDL3_IMG_VER}" -B /tmp/sdl3i-b -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_C_FLAGS="-g -gdwarf-3" -DSDLIMAGE_SAMPLES=OFF -DSDLIMAGE_VENDORED=OFF -DCMAKE_PREFIX_PATH="$d" -DCMAKE_INSTALL_PREFIX="$d" \
 && ninja -C /tmp/sdl3i-b install && rm -rf /tmp/sdl3-b /tmp/sdl3i-b && chmod -R a+rX,go-w "$d"
# ... and four prebuilt lin64 static libs from dkfans/kfx-deps (kfx_fetch skips the download when
# <build>/deps/<name>.tar.gz exists; mayhem/build.sh copies these there).
RUN d=/opt/toolchains/deps/kfx-deps-lin64 && mkdir -p "$d" && cd "$d" && b=https://github.com/dkfans/kfx-deps/releases/download \
 && curl -fsSL --retry 5 -o astronomy.tar.gz "$b/20250418/astronomy-lin64.tar.gz" \
 && curl -fsSL --retry 5 -o centijson.tar.gz "$b/20250418/centijson-lin64.tar.gz" \
 && curl -fsSL --retry 5 -o enet6.tar.gz     "$b/20260213/enet6-lin64.tar.gz" \
 && curl -fsSL --retry 5 -o libcurl.tar.gz   "$b/20260310/libcurl-lin64.tar.gz" \
 && printf '%s\n' \
      "7d2bedd5e97035b26257c6f593eaf24a853bcd72a1db0da4aa56706bdfbc0e22  astronomy.tar.gz" \
      "ba42b5146140978da909bff4fc89fb09c064d315c4db76e56dfd51284ddd329f  centijson.tar.gz" \
      "04615d63f8e540604c195f2ea40076ef51903031695104a95a1c613847e772f9  enet6.tar.gz" \
      "5aaac722ec4a7cf24c4c1b02279739661e9cd32e858644db5ddae6c11b8b20e9  libcurl.tar.gz" | sha256sum -c - \
 && chmod -R a+rX,go-w "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
