"""See sneeuwgrens.cpp: takes its bytes from the pipe and writes the picture."""
import sys
from PIL import Image
b = sys.stdin.buffer.read()
assert len(b) == 640 * 490, len(b)
Image.frombytes("L", (640, 490), b).save("Art/Stad/Tex/T_StadSneeuwgrens.png")
print("grens", min(b), max(b))
