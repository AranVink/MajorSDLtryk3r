/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */
#ifndef REMASTER_H
#define REMASTER_H

#include <SDL3/SDL.h>

/* NULL if there is no suitable GPU; the reason is in SDL_GetError() */
SDL_GPUDevice *RemasterOpen(void);
/* Forget the texture of a renderer that is about to be destroyed. */
void RemasterForget(void);
void RemasterClose(void);
/* Draw a level as a picture of width x height pixels. `classic` is what SceneRender() made,
   classicW x classicH pixels. Returns NULL if this is not a level, or if something fails. */
SDL_Texture *RemasterDraw(SDL_Renderer *renderer, int width, int height, int wing, int isSmooth,
                          const Uint32 *classic, int classicW, int classicH);

extern float remasterSplit;             /* where the split screen is, 0 to 1 */

#endif
