#!/usr/bin/env python3
"""Talks nonsense to a server on this machine, for nacht.sh: empty packets, noise, and real hellos with a few bits turned over.
onzin.py <port> <seconds>"""
import random,socket,subprocess,sys,time
port,seconds=int(sys.argv[1]),float(sys.argv[2]); there=("127.0.0.1",port); dice=random.Random(7)
def real():
    """What a child really sends: caught from samen-kind on a port of our own."""
    ear=socket.socket(socket.AF_INET,socket.SOCK_DGRAM); ear.bind(("127.0.0.1",0)); ear.settimeout(3.); got=[]
    kid=subprocess.Popen(["build/samen-kind","--port",str(ear.getsockname()[1]),"--count","1","--seconds","2"],stdout=subprocess.DEVNULL)
    try:
        while len(got)<20: got.append(ear.recv(4096))
    except OSError: pass
    kid.wait(); return got
seen=real() or [b"x"*40]; doors=[socket.socket(socket.AF_INET,socket.SOCK_DGRAM) for _ in range(12)]; sent=0; began=time.time()
for d in doors: d.setblocking(False)
while time.time()-began<seconds:
    for _ in range(6):
        sort=dice.random()
        if sort<.05: what=b""
        elif sort<.4: what=dice.randbytes(dice.randint(1,1400))
        else:
            what=bytearray(dice.choice(seen))
            for _ in range(dice.randint(0,6)): what[dice.randrange(len(what))]^=1<<dice.randrange(8)
            if dice.random()<.3: what=what[:dice.randrange(len(what)+1)]
            if dice.random()<.2: what+=dice.randbytes(dice.randint(1,300))
        try: doors[dice.randrange(len(doors))].sendto(bytes(what),there); sent+=1
        except OSError: pass
    for d in doors:
        try:
            while d.recv(4096) is not None: pass
        except OSError: pass
    time.sleep(.05)
print(f"{sent} packets of nonsense, made out of {len(seen)} real ones")
