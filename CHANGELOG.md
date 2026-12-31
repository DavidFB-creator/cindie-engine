# Changelog

## Next

- An MCP server, `tools/mcp.py`, with which an AI agent makes, plays, looks at, listens to and tests games. See `docs/agents.md`.
- `input_move()`, for moving with anything, also a gamepad: before, the examples only heard the keyboard. `input.ok_down`, for jumps that are shorter if they are let go.
- When something does not exist, building says what does; and it does not make an agent wait.
- Skills for AI agents: `make-game`, `pixel-art`, `level-design`, `game-feel`, `sound` and `playtest`, and a plugin for Claude Code that brings them with the server.
- Worlds: maps made of tiles that are written as a text, bodies that do not go through them, a camera, animations and particles.
- A new example, `caves`: a game of platforms.
- A look of its own, in pixel art: logo, typefaces, colours, buttons and examples. `art/` draws all of it.
- A new example, `ghost`: a small but whole game.
- `draw_pixel_rect()`, `ui_pixel_button()`, `chance_yes()`, and an icon for the window and the program.
- `run/door.h`: what a game lets others read and change while it is open.

## 0.1.0

The first version.

- Shapes, text, images, layers, ten effects for images and eight for the screen.
- Effects in WAV, songs in Ogg Vorbis, and MIDI scores played with SFZ instruments.
- Buttons for mouse, keyboard, gamepad and touch; settings, languages and files closed in one.
- Windows, with Direct3D 12 and Vulkan, and Linux, with Vulkan.
- Three examples, a guide, and a tool to start a new game.
