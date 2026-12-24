# Your own rides

Double-click `Import cars.bat` in the folder of the game. A window opens with an album of rides.

1. Click an empty place. The page of its maker opens in your browser.
2. Press Download on that page.
3. Drop the file in the window, just as it is. It may be one file, ten, or a whole folder.

The rest goes by itself: it opens the file, sees which ride it is, makes a model, and puts it in the game. A ride that is not in the album works too. Then it asks for a name, a kind and a colour.

## What it needs

It finds these by itself and says so when one is missing: Unreal Engine 5.8, Visual Studio with C++, Blender 4.5 or later, and the art of the game. It can fetch Blender for you. The first time takes hours, because the whole game is made on your PC. Leave the PC on.

## What it does and does not do

- It never downloads a ride. You do that, on the page of the maker.
- Nothing in a download is ever started. Only the few kinds of files a vehicle is made of come out of an archive.
- The page is on your own PC (127.0.0.1). No other PC can open it, and nothing you drop leaves your PC.
- It fetches three small helpers from the sites of their own makers, checks them to the last letter, and keeps them in `Saved/Importer/helpers`: 7-Zip (for .rar and .7z), the source of CodeWalker (reads the vehicle files) and, if you ask for it, Blender. Nothing is installed.
- The game you have stays as it is until a new one is ready. The one before it is kept in `Builds/Before`. Your saves go along.
- You can take a ride out again. It is kept, so you can put it back.
- What you import is yours alone: `Art/Mods`, `Source/Eiland/Mine` and `Tools/Mods/own.json` stay out of git. Do not pass them on. The makers did not agree to that.

## If something goes wrong

Each fault has one sentence that says what to do. *How it works* → *Show what the PC is doing* has the whole story, and so does `Saved/Importer/log.txt`. You can delete the folder `Saved/Importer` at any time. You then lose the rides you took out and may have to fetch the helpers again, but not the rides in the game.

Known limits: an imported ride has no inside yet, so from the seat you look over the bonnet. A ride with an unusual shape may come out with its wheels or its driver in the wrong place. For a ride that is not in the album you can put that right by hand.

## For who wants to read the code

| File | What |
|---|---|
| `importer.py` | the page on this PC and who may use it |
| `shop.py` | the work behind it, step by step, and what is remembered |
| `unpack.py` | opens archives without trusting them |
| `known.py`, `rides.json` | recognises a ride by what is in it, not by its name |
| `pc.py` | finds the big programs and fetches the helpers |
| `picture.py` | Blender: the picture and the model that you can turn |
| `web/` | the page itself, in English and Dutch |
| `tests/` | `python Tools/Importer/tests/test_importer.py`, half a minute. `python Tools/Importer/tests/pretend.py` shows the whole page without Unreal or Blender |
