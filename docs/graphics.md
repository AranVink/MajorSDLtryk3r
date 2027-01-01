# Modern graphics

*Graphics* under Game Options changes how levels look. The game itself stays the same: the same
rules, the same speed, the same demos. Menus and the story always look as they did.

| Style                           | What you get                                                                     |
|---------------------------------|----------------------------------------------------------------------------------|
| `1993`                          | The original picture. This is the default.                                       |
| `Remastered`                    | Bloom, lights, bump mapping, shadows, motion blur, sparks, smoke and shock waves |
| `RTX ON` (Ray Traced Xplosions) | The same, with ray-traced light, lens flares, god rays and depth of field        |
| `2007`                          | Everything is brown, and the bloom is much too strong                            |
| `Cinematic`                     | 24 frames per second, black bars, film grain, and every effect at 200%           |

RTX stands for Ray Traced Xplosions. It has nothing to do with NVIDIA's RTX, and does not need an RTX card.

`--graphics NAME` starts with a style: `1993`, `remastered`, `rtx` (Ray Traced Xplosions), `2007` or
`cinematic`.

* **Upscaler**: *DLSS* (Deep Learning Stryker Sampling, not the NVIDIA one) is a small neural network that
  redraws the pixel art at 4 times the size. *FSR 1* is AMD's upscaler: it draws fewer pixels and
  scales them up. *None* keeps the square pixels.
* **Flashing**: *Reduced* turns down the flashes of bombs and lightning, and the shaking. It works in
  every style but `1993`. **Use it if flashing lights are a problem for you**; it makes them weaker,
  but does not remove every flash.
* **Split Screen** shows 1993 on the left. Drag the line with the mouse.

The modern styles need a graphics card with Vulkan, on Windows too. Without one, the game says so
and keeps the 1993 picture. Deep Learning Stryker Sampling runs on any such card.

## How it works

The game draws on its EGA as always. `src/sdl/scene.c` writes down what it draws, and
`src/sdl/remaster.c` draws that again on the GPU; the comment at its start lists the steps.

* **Bump maps** are made while you play: brighter pixels are higher, and sprites are round at the
  edges.
* **Motion blur** uses each object's real movement, so nothing smears over what is behind it. Enemy
  bullets are never blurred, except in `Cinematic`.
* **Ray tracing** is real, but in two dimensions: every pixel of the original resolution looks in six
  directions for light, and remembers what it saw before.

## Changing it

The shaders are in `src/sdl/shaders/`. Run `tools/build-shaders.sh` after changing one; it needs
`glslc` and `spirv-opt`. The result, `src/sdl/shaders.h`, is in the repository, so building the game
does not need them.

`tools/train-upscaler.c` trains the network and explains how. It only learns from random shapes,
never from the game's pictures.
