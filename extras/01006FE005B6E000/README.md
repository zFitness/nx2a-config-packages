# Player-supplied files for the Sky Force Reloaded cheats config

The build config (`configs/01006FE005B6E000`) carries the cheats tab in the pause menu, but the engine reads its entries and the 2x menu font from the **data pack**, not the config. Drop these into the pack on the device, then rebuild the runtime and restart the game:

| file | place it at | what it is |
|---|---|---|
| `cheats-f35d3df7cc780649.txt` | `files/ports/SkyForceReloaded-data/cheats/` | 6 cheats for build `f35d3df7cc780649` (P1/P2 infinite health, infinite stars, lasers, mega bombs, shields; Atmosphere format, from the switch-cheats-db community library) |
| `skyforce-ui-font-2x.bin` | `files/ports/SkyForceReloaded-data/font/ui.bin` (rename to `ui.bin`) | 2x bitmap menu font baked from Source Han Sans SC Medium (SIL OFL 1.1, see `skyforce-font-OFL.txt`); optional, purely visual |

Entries are toggled in game: pause menu -> Cheats tab -> Enable cheats -> one switch per row. The master switch is off at every launch.
