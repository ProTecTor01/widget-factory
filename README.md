# Widget Factory — Koyo Garden

A first-person graphics playground for Unreal Engine 5.8.2 by [syersult](https://01.tomorrow-school.ai/intra/astanahub/users/4423?event=96) and [nyestaye](https://01.tomorrow-school.ai/intra/astanahub/users/4468?event=96).

## Run

Use the Windows build if available. To build from source, install UE 5.8, Visual Studio 2022 with Game development with C++, Windows SDK and .NET Framework 4.8 SDK. Clone into a short ASCII path such as C:\UE\WidgetFactory. Open WidgetFactory.uproject, allow the modules to compile and choose **Standalone Game**. In the editor viewport, Escape can stop Play In Editor.

The first standalone launch runs the Unreal hardware benchmark. The GPU score sets a width cap of 1280, 1920, 2560 or 3840 pixels, preserving the desktop aspect ratio. It also sets quality presets and render scale. Later launches use saved settings. Use -NoBenchmark to skip this on a test machine.

## Controls and review

1. Move with WASD or arrow keys and look around with the mouse. Watch the rounded world coordinates in the upper left.
2. Press Escape. Movement stops, the HUD hides and the pointer appears. Resume or press Escape again to return.
3. Open either team profile from the pause menu. Buttons use OnReleased.
4. Open Graphics Settings. Compare the gate shadows, moss texture, grass density, foliage silhouettes and post processing between Low and Epic. Quality changes apply immediately.
5. Toggle fullscreen or choose a resolution and render scale. Apply opens a 15-second confirmation. Keep changes saves the selection. Revert, Escape or timeout restores the previous resolution and scale.
6. Back returns to the pause menu. Quit to desktop exits on release.

## Implementation

- The Koyo map contains the garden, sunlight, sky, fog, post-process volume and player start. The ground material uses the engine StarterContent texture T_ground_Moss_D. Grass is instanced at runtime.
- BP_PlayerCharacter inherits movement and camera input from AFactoryPlayer. Its PauseWorld event calls Set Game Paused.
- WBP_Position, WBP_Pause and WBP_Graphics are UMG Blueprints. Their layouts are created in C++ at runtime in Panels.cpp. The graphics widget declares no FString member variables.
- WBP_Graphics routes quality changes through Execute Console Command. The four AA labels Off / 2x / 4x / 6x represent presets. UE5 uses sg.AntiAliasingQuality, r.AntiAliasingMethod and r.TemporalAA.Quality. These labels do not indicate literal MSAA sample counts.
- FactoryEditor contains the original asset creation code. The generated assets are included. No generation step is necessary.

## Preview

![Koyo Garden](Screenshots/Garden.png)
![Pause menu](Screenshots/Pause.png)
![Graphics settings](Screenshots/Settings.png)
![Resolution confirmation](Screenshots/Keep.png)

## Repeat the smoke test

Launch a Development build with the following arguments from a clean test profile. This automated run sends movement and mouse input, opens the pause panel with Escape, selects High presets, requests 800 × 600, waits for rollback and exits. Screenshots are written to Saved/Screenshots.

    -GardenAudit -NoBenchmark -NoSaveConfig -windowed -ResX=1280 -ResY=720
