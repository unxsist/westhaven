"""Single models instead of a whole module: blender ... build.py -- stuk koepel:Olijf huizen:Top1"""
import sys
from gereed import Parts


def alle(parts):
    made = {}
    for word in sys.argv:
        if word.count(":") != 1 or "/" in word or "\\" in word: continue
        module, name = word.split(":")
        if module not in made: made[module] = Parts(); __import__(module).alle(made[module])
        parts[name] = made[module][name]
