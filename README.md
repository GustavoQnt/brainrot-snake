# Sigma Snake: Brainrot Edition

Classic Snake, but fully brainrotted.

Neon colors, chaos sounds, meme popups, glitchy game over, fake social stats, and way too much energy.

## What is this
`Sigma Snake` is a C + SDL2 game where:
- you eat `W`
- avoid `L`
- grab random powerups
- try not to mentally collapse from the vibe

## Features
- Wall wrap (go out one side, come back on the other)
- Lives system
- Brainrot phrases and random audio moments
- Low-volume background meme tracks
- Chaotic game-over screen (flash + shake + glitch)

## Controls
- `WASD` or Arrow Keys: move
- `Enter`: start/restart
- `Esc`: quit

## Build (MSYS2 / MINGW64)
```bash
cd mingw32-make build
./sigma-snake.exe
```

## Requirements
- `gcc`
- `mingw32-make`
- `SDL2`
- `SDL2_ttf`
- `SDL2_mixer`

## Audio
Drop your files in `assets/audio/`.

The game will try to load real clips for SFX/BGM.  
If something is missing, it falls back to synthetic beeps.

## License
This project is proprietary (`All rights reserved`).
Check `LICENSE`.
