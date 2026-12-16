# C++ 3D Game Template (SDL2 + OpenGL 3.3 / ES 3.0 + GLM)

A clean, modular C++20 3D game template featuring:
- **Dual First-Person & Third-Person Camera**: Toggle anytime (`V` key or on-screen `CAM` button). Third-person mode renders an articulated 3D character with walk animation and automatic wall-collision boom clamping.
- **Full Multi-Touch + Desktop Controls**:
  - **Touch**: Floating left-side virtual analog stick, right-side swipe-to-look, and `JUMP`, `SPRINT`, and `CAM` touch buttons.
  - **Desktop**: `WASD` / Arrow keys to move, `Space` to jump, `Shift` to sprint, mouse look (`Tab` or Right-Click to capture/release cursor; left-click interacts with Touch HUD when uncaptured), `V` to toggle 1st/3rd person, `T` to toggle Touch HUD, `R` to reset player & collectibles.
- **Cross-Backend OpenGL**: Automatically creates an OpenGL 3.3 Core context and falls back to OpenGL ES 3.0 if needed (via dynamic `SDL_GL_GetProcAddress` loading and `#version` injection).
- **Starter 3D Engine Modules**:
  - Fixed-timestep game loop (`FrameTimer`)
  - AABB collision physics, gravity, jumping, bounce pads, and raycasting
  - Blinn-Phong directional + hemisphere ambient lighting with atmospheric distance fog
  - Procedural textures & meshes + 2D HUD overlay renderer

## Building (Desktop / Linux / Termux X11)

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

## Building (Android APK via GitHub Actions or Local NDK)

This repository includes an Android Gradle/NDK project under `android/` and a GitHub Actions workflow at `.github/workflows/build-android.yml`.

- **GitHub Actions**: Push to `main`/`master` or trigger **Build Android APK & Linux** manually under the **Actions** tab, then download the `game3d-template-debug-apk` artifact (`app-debug.apk`).
- **Local Android NDK build**:
  ```bash
  bash scripts/fetch_android_deps.sh
  gradle -p android assembleDebug
  ```
  The APK will be generated at `android/app/build/outputs/apk/debug/app-debug.apk`.

## Running

```bash
./build/game3d_template
```

If running on Termux:X11 (`DISPLAY=:1`):

```bash
DISPLAY=:1 ./build/game3d_template
```

## Project Layout

```
src/
├── core/   # Window, GL/GLES loader, unified keyboard/mouse/multi-touch input, timer
├── gfx/    # Shader loader, procedural textures, indexed meshes, 2D HUD renderer
├── scene/  # Dual 1st/3rd-person camera, AABB physics & raycasting, entities & world
└── game/   # Player controller & character mesh, main game loop
assets/
└── shaders/ # GLSL vertex/fragment shaders for 3D lit geometry and 2D HUD
```
