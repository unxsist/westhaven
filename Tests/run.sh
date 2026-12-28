#!/usr/bin/env bash
# The checks that need no engine: driving, crashes, traffic, races, map, story, house and ship.
# They do not need each other, so four run side by side (TEST_JOBS=n). Some measure how fast they are themselves: whatever
# fails is run once more, alone, and only that second answer counts.
set -euo pipefail
cd "$(dirname "$0")/.."
work="$(mktemp -d)"
mkdir -p "$work/parts" "$work/bin" "$work/out"
trap 'rm -rf "${work:?}"' EXIT
export work flags="-std=c++20 -Wall -Wextra -Wshadow -O2 -ISource/Eiland"
suites=(Erbij Post Handig Hulp Vlucht Tunnel Bodies Chassis Traffic World Racing Maps Tale Inside Rail Space Driveway Grounding Camera Guidance Footing Escape Child Rhythm Water Wings Build Work Herd Pet Swing Coaster Fair Mate Dino Kerst Keeper Castle Beside Blocks CityPlan Anchors Land Rivers Gang Zit Grijp Duo Outline Chart Gehoor Vuurwerk Seat Maat Railing Sharks Samen Verhaal Wagens WagensSamen WagensMuur Plaats Voetbal Stadion Avond Gevel Hamlets HamletSpel Lines Flank Zuid Liaan Strand Zuidpad Thuis Hockey Reis Varen Dek Golf Toneel Lekker Speel Drijf Kussen Stoep Volk Burgers Bruggen Werf Ruimte Sloop Vangst Redding Slaap Pan Jachten Drift Spel Noordpool Dicht Dorp Potlood Plekken Kast Zwaai Toren Verrassing VerrassingSamen VerrassingUren Geheim Weet Morgen Roei Schijn Bump Banks Solid Ghost Reach Sta Oog Lagune Mascotte Regenboog KermisTwee Pins Weide Kart Koor Hinkel Kwal Verkeer Beest Koepel Vissen Mooi Baan Poelen Artiest Dieren Lijven Wild Vogels Kudde Val Koffer Aarde Duinslee Flora Zeereis Los Tocht Trom Bak Paddo Meet Wereld Greep Vertrek Klein Hof Kabel LavaStroom Windhal Kade Beeld StadMuren Open Muren Spelers Doos Wiel Blok BlokSpel Verhuis Heli Voet BlokRit Held Kleed)
for z in Tests/zz*.cpp; do [ ! -e "$z" ] || { z="${z##*/}"; suites+=("${z%.cpp}"); }; done      # measuring tools of a work folder, only while they lie there
{ for m in $(cat Tests/parts.txt); do echo "$flags -Werror -c Source/Eiland/Island$m.cpp -o $work/parts/$m.o"; done
  for t in Simulation Crashes "${suites[@]}"; do echo "$flags -c Tests/$t.cpp -o $work/t$t.o"; done | sed -E 's,-c Tests/(Gang|Zit|Grijp|Duo|Volk|Sta|Oog).cpp,-ITests/engine &,'
  # Walk through his house and the ship, and ride every slide and lift in them.
  while read -r name start reach; do for t in Walk Glides; do
    echo "$flags -DREACH=${reach:-1.e9} -DPLACE=${name}Inside -DLAYOUT=\"Island$name.inl\" -DSTART=\"$start\" -c Tests/$t.cpp -o $work/t$t$name.o"; done; done <<<$'House oprit\nShip kade\nSpace start\nCastle poort\nVuur vuurpoort 24.\nPiraat loopplank 32.\nLoods loodsdeur 30.\nBoor boordek 60.\nBroer broerhek 30.\nSpook spookplein 40.'
} > "$work/compile.txt"
one() { local a; read -ra a <<<"$1"; c++ "${a[@]}"; }; export -f one
tr '\n' '\0' < "$work/compile.txt" | xargs -0 -P "${TEST_JOBS:-4}" -I{} bash -c 'one "$1"' _ {}
all=(driving "${suites[@]}" WalkHouse GlidesHouse WalkShip GlidesShip WalkSpace GlidesSpace WalkCastle GlidesCastle WalkVuur GlidesVuur WalkPiraat GlidesPiraat WalkLoods WalkBoor WalkBroer GlidesBroer WalkSpook)
link() { local o="$work/t$1.o"; [ "$1" = driving ] && o="$work/tSimulation.o $work/tCrashes.o"; c++ $o "$work"/parts/*.o -o "$work/bin/$1"; }
try() { link "$1" && { SECONDS=0; "$work/bin/$1" > "$work/out/$1" 2>&1; echo $? > "$work/out/$1.code"; echo $SECONDS > "$work/out/$1.time"; }; }; export -f link try
printf '%s\0' "${all[@]}" | xargs -0 -P "${TEST_JOBS:-4}" -I{} bash -c 'try "$1"' _ {}
bad=0
for t in "${all[@]}"; do
  echo "== $t ($(cat "$work/out/$t.time" 2>/dev/null) s)"
  if [ "$(cat "$work/out/$t.code" 2>/dev/null)" = 0 ]; then cat "$work/out/$t"
  else tail -3 "$work/out/$t"; echo "-- $t failed beside the others; once more, alone"; "$work/bin/$t" || { echo "FAILED $t"; bad=1; }; fi
done
[ $bad = 0 ] && echo "ALL PASS"
exit $bad
