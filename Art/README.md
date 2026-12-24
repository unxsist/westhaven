# Art

The art of Westhaven does not fit in the repository. It stands under [Releases](https://github.com/unxsist/westhaven/releases), and one script fetches it into this folder:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\GetArt.ps1
```

It checks every part to the last letter, goes on where it stopped, and only fetches a part again when it changed. A file you changed yourself is not lost: it moves to `Saved/Importer/gone/art`.

| Part | What | To fetch | On disk |
|---|---|---|---|
| `library` | houses, trees, street things, boats, planes and small trains from another game of ours, ready for Unreal | 1,167 MB | 1,297 MB |
| `land` | trees, plants, rocks, the cave | 1,061 MB | 1,214 MB |
| `bricks` | their bricks, roofs and wood | 893 MB | 915 MB |
| `works` | harbour, railway, cruise ship, space, fair, Christmas and more | 719 MB | 860 MB |
| `town` | shops, squares, villages | 715 MB | 844 MB |
| `ground` | pictures of ground, rock, bark and walls | 697 MB | 704 MB |
| `animals` | dogs, farm, dinosaurs, wild animals | 535 MB | 825 MB |
| `people` | people | 468 MB | 615 MB |
| `places` | stadium, castle, bridges | 384 MB | 449 MB |
| `things` | rides of our own, letters, logo, sky and small things | 357 MB | 470 MB |
| `house` | the house of the child, the garden, the toys | 224 MB | 244 MB |
| `sound` | sounds | 154 MB | 196 MB |

Everything in it was made by us or may be passed on: see [CREDITS.md](CREDITS.md). **Our own art: licence follows.** Until then the usual copyright applies to it. The MIT licence of the code does not cover it.

## What is not in it

- **Vehicles from mods, or anything made from them.** Bring them yourself with `Import cars.bat`. Without them the game uses rides of our own.
- **Voices, music and many effects.** They were made with ElevenLabs, whose terms do not let us pass them on as files. The game runs without them, only quieter.
- **Pictures of the rides in the garage and of places on the map.** Ours show imported cars. They have to be made anew in the game without mods.
- **Content of Unreal Engine.** `Tools/Build.ps1` copies the few things it needs from your own installation.

Much of the art comes out of scripts in `Tools` (Blender, NumPy, Pillow). Whoever has the patience can make those parts again.
