#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
THIRD_PARTY="${ROOT_DIR}/third_party"
mkdir -p "${THIRD_PARTY}"

SDL_VER="2.32.4"
GLM_VER="0.9.9.8"

if [ ! -f "${THIRD_PARTY}/SDL/CMakeLists.txt" ]; then
    echo "Fetching SDL2 ${SDL_VER}..."
    rm -rf "${THIRD_PARTY}/SDL" "${THIRD_PARTY}/SDL-release-${SDL_VER}"
    curl -fsSL "https://github.com/libsdl-org/SDL/archive/refs/tags/release-${SDL_VER}.tar.gz" \
        -o "${THIRD_PARTY}/sdl2.tar.gz"
    tar -xzf "${THIRD_PARTY}/sdl2.tar.gz" -C "${THIRD_PARTY}"
    mv "${THIRD_PARTY}/SDL-release-${SDL_VER}" "${THIRD_PARTY}/SDL"
    rm -f "${THIRD_PARTY}/sdl2.tar.gz"
fi

if [ ! -f "${THIRD_PARTY}/glm/glm/glm.hpp" ]; then
    echo "Fetching GLM ${GLM_VER}..."
    rm -rf "${THIRD_PARTY}/glm" "${THIRD_PARTY}/glm-${GLM_VER}"
    curl -fsSL "https://github.com/g-truc/glm/archive/refs/tags/${GLM_VER}.tar.gz" \
        -o "${THIRD_PARTY}/glm.tar.gz"
    tar -xzf "${THIRD_PARTY}/glm.tar.gz" -C "${THIRD_PARTY}"
    mv "${THIRD_PARTY}/glm-${GLM_VER}" "${THIRD_PARTY}/glm"
    rm -f "${THIRD_PARTY}/glm.tar.gz"
fi

echo "Android dependencies ready in ${THIRD_PARTY}"
