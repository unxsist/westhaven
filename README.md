<p align="center"><img src="docs/img/logo.webp" width="520" alt="Westhaven"></p>

<p align="center"><b>The ultimate sandbox for kids: a whole archipelago to drive, fly, sail and swim.</b><br>
<a href="https://unxsist.github.io/westhaven/film/trailer.mp4">Watch the trailer</a> · <a href="https://unxsist.github.io/westhaven/">See the landing page</a> · <a href="#what-works-today">What works today</a> · <a href="#build-it">Build it</a> · <a href="CREDITS.md">Credits</a></p>

![The archipelago of Westhaven from the air: green islands, a snowy mountain and a red desert](docs/img/islands-s.webp)

Westhaven is a game for Windows, made with Unreal Engine 5.8 and C++. It is the ultimate sandbox for kids. Everything is a picture, a voice or one button. Nothing is locked, no task can fail, nobody gets hurt, and there are no accounts, no shops and no advertisements.

It is **in the making**. The game speaks Dutch and English. This page and the code comments are in English.

| | |
|---|---|
| ![A troll whose mouth is a road tunnel](docs/img/troll-s.webp) | ![A child in a red hoodie looks up at a friendly T-rex](docs/img/rex-s.webp) |
| ![Colourful houses with giraffes on the roofs](docs/img/giraffe-street-s.webp) | ![A pirate ship on a beach at sunset](docs/img/pirates-s.webp) |
| ![A child swims over a coral reef](docs/img/reef-s.webp) | ![Fireworks over a bay at night](docs/img/fireworks-s.webp) |

## What is in it

- **Islands with their own climate.** Snow and igloos in the north, a red desert with a gold town, a jungle, a savanna, a volcano, a white village on a cliff, two cities, and roads, bridges and a railway between them.
- **Things to ride.** Cars, buses, tractors, trains, boats, planes, helicopters, a hot-air balloon, a swan boat, a Viking ship, a rocket. You can look from outside or from the seat.
- **Animals and friends.** A dog that goes everywhere with you, dinosaurs you can feed and ride, whales, herds on the savanna, people who wave.
- **Things to do.** A story with a voice, a toy box to build with, a fair, a theme park, a stadium, a castle, a cruise ship you can walk through, a coral reef, a space station.
- **Weather and time.** Sun, rain, storm, mist, snow, day and night. One button changes them. In December it is Christmas.
- **Playing together.** Two on one PC with a split screen, or up to eight on PCs in the same house. See [Playing together](#playing-together).

The ideas behind it are in [DESIGN.md](DESIGN.md).

## What works today

This repository is new (December 2026) and is filled step by step. Please read this first.

| Part | State |
|---|---|
| Source code, tools and tests | Here. Updated regularly from the working copy. |
| Our own art (models, textures, sounds) | Under [Releases](https://github.com/unxsist/westhaven/releases), 7.4 GB. One script fetches it. Voices, music, many effects and the pictures in the garage are not in it: see [Art/README.md](Art/README.md). |
| The importer for your own cars | Here. The last step, into the game, was only tried with a stand-in. See [Bring your own cars](#bring-your-own-cars). |
| The game without any imported cars | Written, not seen yet. Many rides in our own game wear a body from a vehicle mod. Those are not in this repository, so their tables here are emptied or hold plain guesses. Where a body is missing, one of our own rides takes its place, or the ride stays out of the garage. Checked by test programs, not yet in a real build. |
| A ready-to-play download | There is none, and none is promised. |
| Building from a fresh clone | Compiling works: tried on 24 December 2026 with a new copy of this repository and the one command below, 4 minutes on the PC the game is made on. The rest (importing the art, making the whole game from nothing) has not been tried yet, and nothing was tried on another PC. |

## Build it

### What you need

- Windows 11, 64 bit
- [Unreal Engine 5.8](https://www.unrealengine.com/download) from the Epic Games Launcher, with the *Templates and Feature Packs* option on
- Visual Studio 2022 with *Desktop development with C++*, *Game development with C++* and a Windows 11 SDK
- Python 3.10 or later, with `pip install numpy pillow`
- [Blender 5.2](https://www.blender.org/download/), only if you want to change models
- Memory: 32 GB is what it was made with. Compiling uses most of it.
- Disk: count on about 100 GB for the engine, the project and what it builds. This is an estimate.
- A DirectX 12 graphics card. It was made on a card with 16 GB. Nothing smaller was tried.

### 1. Get the code

```powershell
git clone https://github.com/unxsist/westhaven.git
cd westhaven
```

Choose a short path such as `C:\westhaven`. Unreal does not like long ones.

### 2. Get the art

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\GetArt.ps1
```

This fetches 7.4 GB from the [releases](https://github.com/unxsist/westhaven/releases) of this repository, checks it, and puts it in `Art` (8.6 GB on disk). Stop whenever you like: the next time it goes on where it was. What is in it, and what is not, is in [Art/README.md](Art/README.md).

### 3. Build

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Build.ps1 -Step Package
```

This compiles the game, copies a few models from the templates of your own Unreal installation, imports the art, and makes a complete game in `Builds\Windows`. The first time takes hours, because every shader has to be made. While compiling you will see many lines that end in `to be first header included`. They look like errors and are harmless. Other steps: `-Step Editor` only compiles, `-Step Game` compiles the game without packing it. If Unreal is not in `C:\Program Files\Epic Games\UE_5.8`, add `-Engine "D:\...\UE_5.8"`.

### 4. Start

`Builds\Windows\Eiland.exe`. (*Eiland* is Dutch for island. It is the name of the project on disk.) `Tools\Desktop.ps1` puts shortcuts on your desktop.

The world is built when the game starts, so the map in the Unreal editor looks empty. That is how it should be. Press Play to see the islands.

## Keys and controller

Keyboard, mouse and controller all work at any moment. The pictures on the screen follow what you touched last. Xbox and PlayStation 5 controllers are supported.

| | Keyboard and mouse | Xbox controller |
|---|---|---|
| Walk, steer | W A S D or arrows | Left stick |
| Gas, brake | W, S, or hold the left and right mouse button | RT, LT |
| Get in, get out, use | E | Y |
| Jump, take off, climb | Space | A |
| Go down, dive | C | B |
| Sprint, turbo | Shift | RB |
| Horn, siren, snowball | H | LB |
| Look from the seat or from outside | Q | Click the right stick |
| Map: point and jump there | M | D-pad up |
| Garage: pick a ride | G | D-pad down |
| Toy box: build things | B | Click the left stick |
| Pencil: draw things that become real | P | |
| Clothes | V | View |
| Weather, time of day | T, N | D-pad right, D-pad left |
| Friends | U | |
| Set the ride back on the road | R | X |
| Pause, with all the keys in pictures | Esc | Menu |

The camera follows by itself. You never need the mouse to see where you are going.

## Playing together

- **Two on one PC.** `Tools\samen\Klaarzetten.ps1` makes `Samen spelen.exe` next to the game. One half of the screen is for the keyboard and mouse, the other half for a controller. Each half keeps its own save.
- **Up to eight on PCs in the same house.** One PC runs a small server: `Tools\samen\server\bouw.ps1` makes it on Windows, `bouw.sh` on Linux. The game finds it by itself, and a button with faces appears. If your network blocks that, put the address of the server in `Eiland\Saved\Samen.txt`.

The server only answers addresses of a home network. It keeps no files and knows no names. **Never open a port for it on your router.** It was not made for the internet. All PCs need the same version of the game.

## Bring your own cars

The game can use vehicles from community mods. **They are not in this repository, and never will be.** You download a mod yourself, from the page of its maker, and import it on your own PC, for yourself.

Double-click `Import cars.bat`. An album opens.

| 1. Click a ride | 2. Drop the file | 3. Done |
|---|---|---|
| ![The album: drawings of cars on a road, one with a button that says Get it](docs/img/importer-1.webp) | ![Three files are being made into rides](docs/img/importer-2.webp) | ![A yellow hot rod that you can turn round](docs/img/importer-3.webp) |
| The page of its maker opens. Press Download there. | Drop what you downloaded in the window, just as it is. One file, ten, or a whole folder. | It sees which ride it is, makes a model and puts it in the game. |

*The two rides in these pictures are community mods, imported on our own PC: [Go-kart](https://www.gta5-mods.com/vehicles/gokart) by kjb33 and [1934 Ford Hot/Rat Rod](https://www.gta5-mods.com/vehicles/ford-hot-rat-rod-34-add-on-lods) by GreenAid. They do not come with this project. The drawings in the album are our own.*

It speaks English and Dutch. It finds Unreal, Visual Studio and Blender by itself and tells you when one is missing. A ride that is not in the album works too: then it asks for a name, a kind and a colour. Nothing in a download is ever started, nothing leaves your PC, and you can take a ride out again with one click. How it works, and what it cannot do, is in [Tools/Importer](Tools/Importer/README.md).

**How far it is:** opening, recognising and converting were tried with real downloads on one Windows PC. The last step, putting them in the game, has only been tried with a stand-in.

`Tools/Mods/vehicles.json` names the vehicles the game knows, their makers and their pages.

## Where things are

| Folder | What |
|---|---|
| `Source/Eiland` | The game. The simulation has no Unreal in it: `IslandSim.cpp` (rules and walking), `IslandDrive.cpp` (cars), `IslandHull.cpp` (boats), `IslandWing.cpp` (everything that flies), `IslandBody.cpp` (loose things), and one file or group for each activity. The other half draws it: `IslandWorld.cpp`, `IslandWeather.cpp`, `IslandHUD.cpp`, `IslandGame.cpp` and so on. |
| `Tests` | Checks that need no engine. `Tests/parts.txt` lists the files of the simulation. `Tests/run.sh` runs them on Linux with a C++20 compiler. Some of them count on the measurements of imported cars, so some will fail here for now. |
| `Tools` | Python and Blender scripts that make nearly everything you see: land, plants, buildings, animals, people, the screens and most sounds. `Tools/Build.ps1` and `Tools/Test.ps1` build and test on Windows. |
| `Tools/samen` | Playing together: the server and the program for two on one PC. |
| `docs` | Pictures for this text. The [landing page](https://unxsist.github.io/westhaven/) lives on the branch `page`. |

Many names in the code are Dutch, because the first player is.

**Branches.** `main` is the joined game. Branches that begin with `wip/` hold work in progress by topic, saved so that it does not get lost. They may not compile. `page` is the landing page.

## What is unfinished

- Everything in the table above.
- Without the voices and most of the music the public game is a good deal quieter than ours, and you miss the voice that helps.
- The game speaks Dutch and English. The voices themselves are not in this repository, see [Art/README.md](Art/README.md).
- It was tested by scripts, by robots that play like a child, and by one family. Not by others, and not on other PCs. In the newest test a robot travelled the whole archipelago from beginning to end: 84 of 84 stops, without a crash. The game is still in the making.
- Physics are kind, not correct. No car tips over and no plane stalls.
- There is no Mac, Linux, console or phone version.

## Licence

The **code** of Westhaven (`Source`, `Tools`, `Tests`) is under the [MIT licence](LICENSE): use it, change it, pass it on, as long as the licence text stays with it.

MIT does **not** cover:

- **Our own art**: models, textures, sounds, and the pictures and clips in `docs`. Our own art: licence follows. Until then the usual copyright applies to it.
- **Work by others.** Fonts, recordings, scanned plants and ground keep the licence of their maker: see [CREDITS.md](CREDITS.md).
- **Vehicles from mods**, and what you make from them on your own PC. They belong to their makers. They are not in this repository.
- **Voices, music and effects that are not here.** Some of the sounds in our own game were made with a service whose terms do not let us pass them on.
- **Names, brands and logos**, of others and in pictures.
- **Unreal Engine**, which has a licence of its own from Epic Games.

## About the cars and names in the pictures

Vehicles in some pictures and clips are community mods made by others. They are not part of this project and not in any download here. You get them yourself from their makers and import them locally. Their makers are named in [CREDITS.md](CREDITS.md). Brand names and designs belong to their owners.

Westhaven is a private hobby project. It has no tie to Rockstar Games, Take-Two Interactive, Epic Games, any car maker or the site the mods come from. It contains no files of any other game.
