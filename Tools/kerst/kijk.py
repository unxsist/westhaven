"""Photographs of figures of the hero kit. usage: blender -b --factory-startup --python Tools/kerst/kijk.py -- <folder> <name>..."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "hero"))
import proof
a = sys.argv[sys.argv.index("--") + 1:]
for n in a[1:]: proof.look(os.path.abspath(a[0]), n)
