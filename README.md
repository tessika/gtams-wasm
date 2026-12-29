# GTAms — Amsterdam Lifestyle Sim in WASM

<img width="800" alt="image" src="https://github.com/user-attachments/assets/637706be-d18c-420d-9914-07dcff929ae0" />


Modern Amsterdam, starting on the Nieuwmarkt. Walk the square, ride Dutch bikes, take a cream taxi through the Binnenstad, and run roadie jobs to coffeeshops. English UI and story; Dutch lettering on street plates, shop fascia, and vehicle liveries.

**Play it in the browser**, on a computer or a phone.

The original game is from Bijan Bowen’s Claude Opus 5.6 test: [OminousIndustries/gridlock-02](https://github.com/OminousIndustries/gridlock-02). This fork runs it in the browser and rebuilds the city as Amsterdam. The engine still lives mainly in [`src/gtams.cpp`](src/gtams.cpp), which generates the streets, vehicles, people, sound effects and music at startup.

## Zero libraries, zero assets

- **No third-party libraries.** No game engine, physics library, model loader or web framework: just the C++ standard library and what the platform provides (WebGL2 and Web Audio in the browser, Apple’s own frameworks on macOS). Emscripten compiles it for the web.
- **No asset files.** There are no models, textures, sounds, music or fonts to download. The code builds all of the geometry, materials, animation, sound effects and music when the game starts, and draws its lettering with fonts already on your device.
- The only image files here are the two app icons.

The game is one C++ engine file plus Amsterdam includes under `src/gtams/`. The browser version adds a small header, [`src/wasm_compat.h`](src/wasm_compat.h), and a plain HTML page for the touch controls.

## What this fork adds

- **Browser version:** WebAssembly and WebGL2, with touch controls. It installs as an app and works offline.
- **Amsterdam slice 1:** Binnenstad plus Nieuwmarkt / Lastage, with canals, brick quays, Dutch street plates, and Amsterdam shop fascia.
- **Dutch bikes** as rideable traffic: omafiets, herenfiets, city bikes, and a few fatbikes.
- **Euro HUD**, 24-hour clock, and metric speed.
- **Roadie jobs** from the Nieuwmarkt to coffeeshops.

## Play it

Run your own build. A compiled copy is in `web/`, so you only need Python 3:

```sh
python3 web/serve.py
```

Then open <http://127.0.0.1:8080/>. Any static web host works too: upload the `web/` folder.

## Build it

For the browser, install [Emscripten](https://emscripten.org/) and run

```sh
./build.sh wasm
```

Development builds stay on WASM. Do not treat a native macOS binary as the GTAms target.

Extending the city? Follow the rulebook in [`MAP_EXTEND.md`](MAP_EXTEND.md); the developer handbook is [`DEV.md`](DEV.md).

## Controls

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Hold right button to look around. Left click does not capture the cursor. |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual, wheelie or nitro |
| E | Talk, buy something or answer the phone |
| 1 to 8 | Choose a weapon |
| T | Slow motion |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

In the browser, progress is saved on your own device.

## Disclaimer
This game is a work of parody. Not associated or endorsed by the city of Amsterdam, GTA or any of the brands in the game.

<img width="300" alt="image" src="https://github.com/user-attachments/assets/8c1b7712-6cbc-4dba-a345-42787b6f1609" />

