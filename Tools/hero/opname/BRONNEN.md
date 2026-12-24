# The people in his body

How he walks, jogs, runs, sprints, sets off, stops, stands and leaps comes from recordings of real people. Checked at the source on 24 December 2026. Both licences allow use in the game and passing on in a public repository, as long as the names below stay with it. The recordings are changed: put on a child's body, cut into strides, averaged over left and right, and mixed.

| What | Source | By | Licence |
| --- | --- | --- | --- |
| `Female1_A01_Stand`, `Female1_B03_Walk1`, `Female1_C02_RunToStand`, `Female1_C03_Run`, `Female1_C17_RunTurnAround`, `Female1_C19_RunToHopToWalk`, `ericrun`; for his arms `Male1_C02_RunToStand`, `Male1_C03_Run`, `Male1_C05_WalkToRun` | [ACCAD Open Motion Project](https://accad.osu.edu/research/motion-lab/mocap-system-and-data) | Advanced Computing Center for the Arts and Design, The Ohio State University | [CC BY 3.0 Unported](https://creativecommons.org/licenses/by/3.0/) |
| `Elated_FW`, `Elated_FR`, `Neutral_ID` | [The 100STYLE Dataset](https://ianxmason.github.io/100style/), files at [Zenodo 8127870](https://zenodo.org/record/8127870) | Ian Mason | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

Which piece of which recording goes into which stride is in `lus.py` (`LOOPS`) and `maak.py` (`STRIDES`, `CLIPS`). His arms have their own sources (`armen.py`): the woman whose legs he has runs with her elbows wide and her hands at her chin.

To make `Source/Eiland/IslandOpname.inl` again: put the two downloads in `bron/accad` (Female1, Male1 and Sprint, as .bvh) and `bron/stijl` (100STYLE), then `HERO=$PWD/Tools/hero PYTHONPATH=Tools/hero:Tools/hero/opname python Tools/hero/opname/maak.py`. The recordings themselves are not in the repository (300 MB); what the game needs is in the `.inl`.

Looked at and not used: CMU (its files may be passed on but "you may not resell this data directly, even in converted form", which does not fit an open repository), LAFAN1 (CC BY-NC-ND), Bandai Namco (CC BY-NC).
