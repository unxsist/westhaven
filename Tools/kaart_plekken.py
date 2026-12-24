"""Small pictures of the hamlets, the squares, the wonders of nature and the bridges, for their coins on the map. Used by BuildKaart.py, which gives this
module its own brushes (Sheet, egg, shade ...). Every function draws one picture; its name in the code of the game is the name in `pictures`."""
import numpy as np
def use(names): globals().update(names)
def flat(s,points,colour,part=1.): s.put(poly(s.size,points)*part,rgb(colour) if isinstance(colour,str) else colour)
def ball(s,x,y,rx,ry,colour,turn=0.): s.put(cover(egg(s,x,y,rx,ry,turn)),shade(s,rgb(colour),x,y,max(rx,ry)))
def box(s,x0,y0,x1,y1,colour,round_=4.):
    d=np.hypot(np.maximum(np.abs(s.X-(x0+x1)/2)-(x1-x0)/2+round_,0),np.maximum(np.abs(s.Y-(y0+y1)/2)-(y1-y0)/2+round_,0))-round_; s.put(cover(d),shade(s,rgb(colour),(x0+x1)/2,(y0+y1)/2,max(x1-x0,y1-y0)*.8)); return d
def line(s,points,wide,colour): e,_,_=tube(s.X,s.Y,bezier(points),[wide,wide]); s.put(cover(e),rgb(colour)); return e
def ground(s,colour='#6dc062',y=None,rx=None): w,h=s.size; ball(s,w/2,(y or h-18),rx or w/2-12,12,colour)
def window(s,x,y,w=11,h=13): box(s,x-w/2-2,y-h/2-2,x+w/2+2,y+h/2+2,'#ffffff',2.); box(s,x-w/2,y-h/2,x+w/2,y+h/2,'#ffd75a',1.5)
def door(s,x,y,w=16,h=26,colour='#8a5426'): s.put(np.maximum(cover(egg(s,x,y-h+w/2,w/2,w/2)),cover(np.maximum(np.abs(s.X-x)-w/2,np.abs(s.Y-(y-h/2+w/4))-h/2+w/4))),rgb(colour))
def flagpole(s,x,y,h,colour='#ff5031'): line(s,[(x,y),(x,y-h)],2.2,'#ffffff'); flat(s,[(x+1,y-h),(x+27,y-h+8),(x+1,y-h+17)],colour)

def igloo():
    s=Sheet(160,130); d=np.maximum(egg(s,72,98,54,66),s.Y-104); s.put(cover(d),shade(s,rgb('#eaf6ff'),72,72,56))
    for y in(54,72,89): s.put(cover(np.abs(s.Y-y-3*((s.X-72)/54)**2)-.9)*cover(d+2)*.8,rgb('#9cc8ea'))
    for y0,y1,o in((34,54,0),(54,72,11),(72,89,0),(89,104,11)):
        for x in range(20+o,130,24): s.put(cover(np.abs(s.X-x)-.9)*(s.Y>y0+2)*(s.Y<y1)*cover(d+2)*.8,rgb('#9cc8ea'))
    e=np.maximum(egg(s,116,106,29,38),s.Y-106); s.put(cover(e),shade(s,rgb('#ffffff'),112,88,34)); s.put(cover(np.maximum(egg(s,119,108,18,27),s.Y-106)),rgb('#24508f'))
    ball(s,80,109,68,9,'#dff1ff'); return s.picture()
def yurt():
    s=Sheet(150,136); box(s,24,66,126,112,'#f6ead2',8.); flat(s,[(16,70),(60,30),(90,30),(134,70)],'#e8573f'); ball(s,75,30,17,8,'#ffcf3a')
    for x in range(28,126,16): flat(s,[(x,70),(x+8,82),(x+16,70)],'#2f8bff' if x%32==28 else '#ffcf3a')
    door(s,75,112,24,34,'#2f8bff'); ball(s,82,96,2.4,2.4,'#ffcf3a'); ground(s,'#e6c25c',114); line(s,[(75,24),(78,12),(72,2)],3.,'#ffffff'); return s.picture()
def stilt():
    s=Sheet(184,150); water(s,8,172,112,'#33c3d6')
    for x in(44,74,104): line(s,[(x,84),(x,124)],3.6,'#9a6233')
    box(s,34,54,114,86,'#d99a55',4.); flat(s,[(22,58),(50,20),(98,20),(126,58)],'#e9c66a')
    for i in range(5): line(s,[(34+i*20,56),(50+i*12,24)],1.,'#c79a3e')
    door(s,60,86,17,26,'#7a4a22'); window(s,94,69); palm(s,134,120,72,8,26); return s.picture()
def clay():
    s=Sheet(150,146); ground(s,'#e8b36a',126); box(s,22,66,78,124,'#d9804a',5.); box(s,66,38,126,124,'#e79a5d',5.)
    for x in range(68,124,15): box(s,x,28,x+9,42,'#e79a5d',2.)
    for y in(52,): 
        for x in(76,90,104,118): line(s,[(x,y),(x,y+5)],2.2,'#7a3f22')
    door(s,96,124,22,36,'#2f7f8f'); window(s,46,88,12,14); window(s,96,72,11,12); line(s,[(26,64),(76,64)],2.6,'#f3b27a'); return s.picture()
def pagoda():
    s=Sheet(150,164); ground(s,'#6dc062',146); box(s,46,96,104,142,'#fff3df',2.); box(s,54,58,96,88,'#fff3df',2.)
    for y,w,h in((100,64,26),(62,50,24)): s.put(cover(np.maximum(np.abs(s.X-75)-w+(y-s.Y)*1.5,np.maximum(y-h-s.Y,s.Y-y-5*(np.abs(s.X-75)/w)**2*-2-3))),shade(s,rgb('#e2433a'),75,y-14,w))
    line(s,[(75,40),(75,22)],3.4,'#ffcf3a'); ball(s,75,20,5,5,'#ffcf3a'); door(s,75,142,20,30,'#a8302a'); window(s,75,76,14,12)
    for x in(56,94): ball(s,x,112,5.5,7,'#ffb52e'); 
    return s.picture()
def candy():
    s=Sheet(150,150); ground(s,'#8fe0b0',132); box(s,34,72,116,130,'#ffd9ec',6.); flat(s,[(20,78),(75,24),(130,78)],'#ff7fb8')
    for i,(x,y) in enumerate(((44,72),(60,60),(75,46),(90,60),(106,72),(75,70))): ball(s,x,y,6,6,('#ffffff','#ffe15a','#6fd3ff')[i%3])
    for x in range(26,128,14): ball(s,x,79,8.5,6,'#ffffff')
    door(s,75,130,22,34,'#b5622e'); window(s,50,102); window(s,100,102)
    line(s,[(132,130),(132,92),(132,86)],3.,'#ffffff'); ball(s,132,82,14,14,'#ff5a7a'); s.put(cover(np.abs(np.hypot(s.X-132,s.Y-82)-7)-1.8),rgb('#ffffff')); return s.picture()
def treehouse():
    s=Sheet(160,164); trunk(s,[(80,154),(78,116),(82,70)],[17,12,10],'#a4682f'); ball(s,44,56,36,32,'#3f9d56'); ball(s,116,56,36,32,'#3f9d56'); ball(s,80,38,44,32,'#56b868')
    box(s,52,66,108,104,'#e7b168',3.); flat(s,[(44,70),(80,42),(116,70)],'#e8573f'); door(s,70,104,15,24,'#7a4a22'); window(s,94,86); box(s,42,102,118,110,'#8a5426',3.)
    for x in(94,108): line(s,[(x,110),(x+4,152)],2.,'#8a5426')
    for y in range(116,152,9): line(s,[(94+(y-110)*.1,y),(108+(y-110)*.1,y)],1.8,'#8a5426')
    return s.picture()
def houseboat():
    s=Sheet(170,130); flat(s,[(16,82),(154,82),(138,112),(32,112)],'#2f6fe0'); box(s,42,48,118,84,'#ffe9c4',3.); box(s,34,40,126,52,'#e8573f',5.)
    window(s,60,68,13,13); window(s,84,68,13,13); door(s,106,84,14,24,'#2f7f5a'); box(s,16,78,154,86,'#ffffff',3.); line(s,[(140,78),(140,40)],2.,'#ffffff'); flat(s,[(141,40),(160,47),(141,54)],'#ffcf3a')
    water(s,6,164,104,'#33b7e0'); return s.picture()
def turf():
    s=Sheet(160,136); ground(s,'#5cb85a',116,72); box(s,38,66,122,114,'#c23f35',3.)
    for x in range(48,120,12): line(s,[(x,72),(x,112)],.9,'#96281f')
    flat(s,[(24,74),(56,26),(104,26),(136,74)],'#69bf57')
    for x,y in((52,54),(74,40),(96,56),(112,66),(66,64)): ball(s,x,y,3.,3.,'#ffe15a')
    door(s,70,114,17,28,'#ffffff'); window(s,100,94,15,14); box(s,92,12,104,34,'#8d8f98',2.); return s.picture()
def market():
    s=Sheet(160,140); ground(s,'#e0b48a',120)
    for x in(30,130): line(s,[(x,48),(x,118)],3.,'#9a6233')
    box(s,26,82,134,116,'#c98a4b',3.)
    for i in range(6): x=20+i*20; flat(s,[(x+3,26),(x+20 if i<5 else x+17,26),(x+20,60),(x,60)],'#ff5031' if i%2==0 else '#ffffff'); ball(s,x+10,60,10,8,'#ff5031' if i%2==0 else '#ffffff')
    for i,c in enumerate(('#ff9b2e','#ff9b2e','#5cc34e','#5cc34e','#ff4f5e','#ff4f5e','#ffd83a','#ffd83a')): ball(s,36+i*12.6,80,8,8,c)
    return s.picture()
def church():
    s=Sheet(150,166); ground(s,'#6dc062',148); box(s,62,92,130,146,'#f3e2c4',2.); flat(s,[(54,96),(74,64),(126,64),(138,96)],'#c4553a'); box(s,28,60,66,146,'#fff0d6',2.); flat(s,[(22,64),(47,10),(72,64)],'#3f7fb0')
    ball(s,47,80,12,12,'#ffffff'); line(s,[(47,80),(47,72)],1.6,'#102246'); line(s,[(47,80),(53,82)],1.6,'#102246'); door(s,47,146,18,30,'#8a5426')
    for x in(84,108): door(s,x,130,12,26,'#6fc3ff')
    ball(s,47,10,4,4,'#ffcf3a'); return s.picture()
def fish():
    s=Sheet(170,120); flat(s,[(118,60),(158,30),(152,60),(158,92)],'#ff9b2e'); ball(s,76,60,58,36,'#ffb13a'); s.put(cover(egg(s,76,60,58,36))*cover(np.abs(s.X-74-5*np.sin(s.Y/16.))-7),rgb('#ffffff')); s.put(cover(egg(s,76,60,58,36))*cover(np.abs(s.X-108-4*np.sin(s.Y/16.))-5),rgb('#ffffff'))
    flat(s,[(60,28),(92,8),(104,30)],'#ff7a2e'); ball(s,82,72,14,8,'#ff7a2e',.5); s.put(cover(egg(s,42,52,12,12)),white); eye(s,40,52,8.); cheek(s,46,72,7.); s.put(cover(np.abs(np.hypot(s.X-30,s.Y-64)-9)-1.6)*np.clip((s.Y-66)/2,0,1)*cover(egg(s,76,60,56,34)),navy); return s.picture()
def fountain():
    s=Sheet(150,150); ball(s,75,122,64,18,'#c9ced9'); ball(s,75,117,54,12,'#39b7e6'); box(s,67,70,83,116,'#dfe3ea',4.); ball(s,75,72,32,9,'#c9ced9'); ball(s,75,69,26,6,'#7fdcff')
    for q in(-1,1):
        for r in(18,32,46): line(s,[(75,56),(75+q*r*.6,8+r*.4),(75+q*r,66 if r<30 else 112)],3.2,'#8fe2ff')
    line(s,[(75,70),(75,24)],4.6,'#d9f6ff'); ball(s,75,20,8,8,'#ffffff'); return s.picture()
def sunny():
    s=Sheet(150,150)
    for i in range(10): a=i*.6283; flat(s,[(75+np.cos(a-.2)*44,75+np.sin(a-.2)*44),(75+np.cos(a)*68,75+np.sin(a)*68),(75+np.cos(a+.2)*44,75+np.sin(a+.2)*44)],'#ffb52e')
    ball(s,75,75,44,44,'#ffdf3a'); eye(s,61,68,8.); eye(s,90,68,8.); cheek(s,50,84,8.); cheek(s,101,84,8.); s.put(cover(np.abs(np.hypot(s.X-75.5,s.Y-76)-16)-2.)*np.clip((s.Y-80)/2,0,1),navy); return s.picture()
def park():
    s=Sheet(160,146); ground(s,'#6dc062',124); trunk(s,[(52,122),(52,96),(54,72)],[9,7,6],'#a4682f'); ball(s,34,62,24,22,'#3f9d56'); ball(s,74,62,24,22,'#3f9d56'); ball(s,54,42,32,28,'#5cc05c')
    for x,y in((40,44),(62,56),(68,34)): ball(s,x,y,4,4,'#ff5a5a')
    for y in(86,96): box(s,92,y,146,y+7,'#e8a04b',3.)
    box(s,90,106,148,113,'#e8a04b',3.)
    for x in(98,140): line(s,[(x,88),(x,126)],2.6,'#4a5468')
    return s.picture()
def icecave():
    s=Sheet(160,136); flat(s,[(10,116),(22,60),(44,44),(66,18),(96,30),(118,24),(140,64),(152,116)],'#cfeeff'); flat(s,[(66,18),(96,30),(84,56),(54,52)],'#ffffff'); flat(s,[(118,24),(140,64),(152,116),(128,116),(112,62)],'#86c9f2')
    s.put(cover(np.maximum(egg(s,80,116,40,58),s.Y-116)),rgb('#1f5fb8')); s.put(cover(np.maximum(egg(s,80,118,24,38),s.Y-116)),rgb('#4fd0ff'))
    for x,h in((52,20),(64,30),(80,22),(96,31),(108,18)): flat(s,[(x-6,62+abs(x-80)*.35),(x+6,62+abs(x-80)*.35),(x,62+abs(x-80)*.35+h)],'#ffffff')
    ball(s,80,117,72,8,'#eaf6ff'); return s.picture()
def mammoth():
    s=Sheet(180,150); f='#a5663a'
    for x in(58,82,112,136): box(s,x-10,96,x+10,140,'#8a5230',5.)
    ball(s,104,80,56,42,f); ball(s,52,62,34,36,f); ball(s,56,32,20,16,'#8a5230'); ball(s,76,66,15,22,'#8a5230',-.2)
    trunk(s,[(32,74),(14,104),(30,132),(40,124)],[13,9,6],f)
    for q in(0,16): line(s,[(38+q,90),(34+q,118),(8+q,112),(6+q,94)],4.6,'#fff6df')
    for x in range(66,156,13): flat(s,[(x-8,112),(x+8,112),(x,130)],f)
    s.put(cover(egg(s,42,56,9,9)),white); eye(s,41,57,6.); cheek(s,52,76,6.); return s.picture()
def bones():
    s=Sheet(180,130); ground(s,'#e9eef5',112,82); line(s,[(30,56),(90,14),(160,70)],6.,'#fff6df')
    for i in range(6): x=52+i*18; y=42+abs(i-1.6)**1.6*3.2-4; line(s,[(x,y),(x-15,y+34),(x-4,112)],4.,'#fff6df'); 
    ball(s,28,74,26,20,'#fff6df'); s.put(cover(egg(s,24,68,8,8)),rgb('#6b6f86')); line(s,[(4,88),(24,98),(48,88)],3.6,'#e6d9ba'); return s.picture()
def dolmen():
    s=Sheet(160,120); ground(s,'#b98bd0',102,74)
    for x,w in((38,14),(80,12),(122,14)): box(s,x-w,52,x+w,102,'#9aa0ab',8.)
    ball(s,80,42,68,18,'#b6bbc6',-.04); ball(s,52,34,16,5,'#7fc06a'); ball(s,112,37,12,4,'#7fc06a'); return s.picture()
def toadstool():
    s=Sheet(160,140); ground(s,'#5cb85a',122)
    for x,y,k in((52,118,.72),(122,120,.6),(84,116,1.)):
        trunk(s,[(x,y),(x-2*k,y-24*k),(x,y-46*k)],[13*k,10*k,9*k],'#fff3df'); s.put(cover(np.maximum(egg(s,x,y-44*k,40*k,42*k),s.Y-(y-40*k))),shade(s,rgb('#ff4f4a'),x,y-62*k,40*k))
        for a,b,r in((-20,-56,6),(2,-70,7),(20,-54,5.5),(-4,-50,4.5)): ball(s,x+a*k,y+b*k,r*k,r*k,'#ffffff')
    for q in(-7,7): eye(s,84+q,92,4.)
    return s.picture()
def blossom():
    s=Sheet(160,150); ground(s,'#8fd07a',130); trunk(s,[(80,130),(72,100),(84,66)],[12,8,6],'#7a4a35')
    for x,y,r in((44,66,28),(116,66,28),(80,44,36),(62,86,20),(102,88,20)): ball(s,x,y,r,r*.84,'#ffa3cc')
    for x,y in((40,60),(66,34),(92,50),(118,58),(80,74),(54,84),(104,84)):
        for i in range(5): a=i*1.2566; s.put(cover(egg(s,x+np.cos(a)*5,y+np.sin(a)*5,4,4)),white)
        ball(s,x,y,2.8,2.8,'#ffcf3a')
    for x,y in((30,112),(126,108),(136,122)): ball(s,x,y,5,3,'#ffa3cc',.6)
    return s.picture()
def temple():
    s=Sheet(160,150)
    for i in range(5): box(s,14+i*13,112-i*20,146-i*13,134-i*20,('#a9a48c','#b8b39a')[i%2],2.)
    box(s,62,18,98,34,'#c6c1a6',2.); door(s,80,34,13,12,'#3a3a34'); flat(s,[(68,134),(92,134),(88,34),(72,34)],'#d8d3b8')
    for y in range(44,134,9): line(s,[(70,y),(90,y)],.9,'#8f8a72')
    for x,y,r in((24,104,13),(134,96,14),(46,60,9),(116,52,8)): ball(s,x,y,r,r*.6,'#46a65c')
    return s.picture()
def geyser():
    s=Sheet(140,164); ball(s,70,142,56,14,'#e0a878'); ball(s,70,136,28,7,'#4fd8e8'); trunk(s,[(70,136),(70,90),(70,44)],[10,12,18],'#bdf0ff')
    for x,y,r in((48,36,17),(92,36,17),(70,24,22),(40,56,10),(102,58,10)): ball(s,x,y,r,r*.9,'#ffffff')
    for x,y in((34,84),(108,88),(30,112),(112,114)): ball(s,x,y,4.5,6.5,'#7fdcff')
    return s.picture()
def rainbow():
    s=Sheet(170,110)
    for r,c in((1.,'#ff6a3d'),(.86,'#ffb52e'),(.72,'#ffe65a'),(.58,'#69d36b'),(.44,'#33b7e0'),(.28,'#1f5fc8')): ball(s,85,72,74*r,32*r,c)
    for x,y in((66,34),(88,22),(108,36)): line(s,[(x,y+18),(x-8,y+8),(x+4,y-2),(x-2,y-14)],3.4,'#ffffff')
    return s.picture()
def dune():
    s=Sheet(170,120); ball(s,128,30,15,15,'#ffe15a'); flat(s,[(8,104),(50,52),(84,30),(112,62),(162,104)],'#f2b45a'); flat(s,[(84,30),(112,62),(162,104),(96,104),(74,64)],'#d98a3a')
    for k in range(3): line(s,[(26+k*8,96-k*12),(48+k*4,88-k*12),(66,94-k*14)],1.4,'#ffdc9a')
    line(s,[(38,34),(38,14)],2.2,'#102246'); ball(s,34,35,5.5,4.5,'#102246'); line(s,[(38,14),(48,20)],2.6,'#102246'); return s.picture()
def bluehole():
    s=Sheet(160,120); ball(s,80,64,72,46,'#7ff0e4'); ball(s,80,64,56,34,'#39c3e0')
    for r,c in((.8,'#2a8fd0'),(.62,'#1c5fae'),(.44,'#143a80')): ball(s,80,66,56*r,34*r,c)
    for x,y in((26,40),(132,44),(40,92),(122,90)): ball(s,x,y,8,5,'#ff7fa8')
    return s.picture()
def lion():
    s=Sheet(150,150)
    for i in range(12): a=i*.5236; ball(s,75+np.cos(a)*42,72+np.sin(a)*42,19,19,'#c9702a')
    ball(s,75,74,42,40,'#ffc04a')
    for x in(44,106): ball(s,x,42,11,11,'#ffc04a'); ball(s,x,42,6,6,'#ff9fb0')
    ball(s,75,90,20,15,'#fff0cf'); flat(s,[(66,80),(84,80),(75,90)],'#8a4a2a'); eye(s,58,68,8.); eye(s,92,68,8.); line(s,[(75,90),(75,97),(66,100)],1.6,'#102246'); line(s,[(75,90),(75,97),(84,100)],1.6,'#102246'); return s.picture()
def baobab():
    s=Sheet(160,150); ground(s,'#e6c25c',132); trunk(s,[(80,134),(78,100),(80,66)],[30,26,17],'#b98a66')
    for x,y in((34,44),(58,28),(100,26),(128,44)): line(s,[(80,74),((80+x)/2,60),(x,y)],5.,'#b98a66'); ball(s,x,y-4,24,13,'#6cb84f')
    door(s,80,132,20,34,'#4a2c1a'); return s.picture()
def organ():
    s=Sheet(150,146); water(s,8,142,120,'#33b7e0')
    for i,h in enumerate((52,78,100,88,64,40)): x=22+i*18; box(s,x,122-h,x+17,126,('#5d6478','#727a90')[i%2],1.); flat(s,[(x,122-h),(x+5,115-h),(x+13,115-h),(x+17,122-h)],'#9aa3b8')
    for x,y in((40,20),(112,34)): line(s,[(x,y),(x,y-14)],2.,'#ffcf3a'); ball(s,x-4,y,5,4,'#ffcf3a')
    return s.picture()
def sunhall():
    s=Sheet(160,140); d=np.maximum(egg(s,80,92,70,80),s.Y-118); s.put(cover(d),shade(s,rgb('#7a8296'),80,70,70)); h=np.maximum(egg(s,80,100,50,58),s.Y-118); s.put(cover(h),rgb('#1f3f78')); flat(s,[(70,12),(92,12),(112,118),(46,118)],'#ffe98a',.75)
    s.put(cover(egg(s,81,18,13,7)),rgb('#fff6c8')); water(s,14,146,106,'#33c3e0'); return s.picture()
def rockgate():
    s=Sheet(170,136); e=np.maximum(egg(s,85,82,64,64),s.Y-112); hole=egg(s,88,104,32,44); d=np.maximum(e,-hole); s.put(cover(d),shade(s,rgb('#b9a88f'),80,56,62))
    for x,y,r in((52,32,20),(92,20,26),(126,40,16)): ball(s,x,y,r,r*.42,'#5cb85a')
    water(s,8,162,102,'#33b7e0'); return s.picture()
def bridge():
    s=Sheet(180,130); water(s,8,172,100,'#33b7e0')
    for x in(52,128): box(s,x-6,22,x+6,108,'#ff6a3d',2.); box(s,x-9,18,x+9,26,'#ffb52e',2.)
    line(s,[(8,66),(30,60),(52,26)],2.6,'#ffffff'); line(s,[(52,26),(90,96),(128,26)],2.6,'#ffffff'); line(s,[(128,26),(150,60),(172,66)],2.6,'#ffffff')
    for x in range(20,166,12): 
        y=26+36*(1-((x-90)/38)**2) if abs(x-90)<38 else 26+38*min(1,(abs(x-90)-38)/40)**.8
        line(s,[(x,y),(x,74)],1.1,'#ffffff')
    box(s,6,72,174,82,'#4a5468',2.); box(s,6,70,174,74,'#ffdc31',1.); return s.picture()
def tunnel():
    s=Sheet(160,130); s.put(cover(np.maximum(egg(s,80,108,72,88),s.Y-110)),shade(s,rgb('#6dc062'),80,70,70)); s.put(cover(np.maximum(egg(s,80,108,44,54),s.Y-110)),rgb('#b9bfca')); s.put(cover(np.maximum(egg(s,80,110,34,44),s.Y-110)),rgb('#1c2438'))
    flat(s,[(70,110),(90,110),(83,80),(77,80)],'#ffdc31'); 
    for x in(54,106): ball(s,x,72,4,4,'#ffe98a')
    ball(s,80,112,70,6,'#5a6274'); return s.picture()
def summit():
    s=Sheet(160,146); flat(s,[(8,128),(72,34),(88,34),(152,128)],'#8a93a8'); flat(s,[(80,30),(88,34),(152,128),(96,128),(74,84)],'#6c7590'); flat(s,[(72,34),(88,34),(108,64),(96,58),(88,70),(78,58),(66,70),(52,64)],'#ffffff'); flagpole(s,80,36,32); return s.picture()
def drawbridge():
    s=Sheet(180,130); water(s,8,172,98,'#33b7e0'); box(s,8,70,52,82,'#4a5468',2.); box(s,128,70,172,82,'#4a5468',2.)
    for x in(46,134): box(s,x-9,30,x+9,108,'#c4553a',2.); flat(s,[(x-13,34),(x,16),(x+13,34)],'#3f7fb0')
    line(s,[(54,74),(78,38)],4.6,'#e8a04b'); line(s,[(126,74),(102,38)],4.6,'#e8a04b'); line(s,[(46,36),(78,38)],1.4,'#ffffff'); line(s,[(134,36),(102,38)],1.4,'#ffffff')
    flat(s,[(76,86),(104,86),(98,98),(82,98)],'#ffffff'); line(s,[(90,86),(90,60)],1.8,'#9a6233'); flat(s,[(91,60),(108,80),(91,80)],'#ff5031'); return s.picture()

def giraffe():
    s=Sheet(150,172); gold,spot='#ffc93c','#b4682c'
    line(s,[(6,30),(80,22),(146,44)],1.7,'#ff5031'); line(s,[(6,40),(80,33),(146,56)],1.7,'#2f8bff')      # the two cables he flies along
    for x in(46,60,86,99): line(s,[(x,118),(x+1,140),(x,160)],6.,'#e9ad2f'); ball(s,x,162,8,4.5,'#6b4226')
    line(s,[(36,104),(24,116),(24,130)],2.6,'#e9ad2f'); ball(s,24,134,5,7,'#6b4226')
    ball(s,72,108,42,24,gold); trunk(s,[(98,104),(112,74),(104,38)],[17,13,11],gold)
    for x,y,a,b in((52,102,9,7),(72,98,8,7),(64,116,8,6),(86,112,9,7),(104,92,7,8),(109,73,6,7),(106,55,5,6),(42,114,5,5)): ball(s,x,y,a,b,spot)
    for x in(97,109): line(s,[(x,28),(x,18),(x-1,10)],2.4,'#e9ad2f'); ball(s,x-1,9,4.6,4.6,'#6b4226')
    ball(s,88,28,10,5.5,gold,-.4); ball(s,106,34,19,15,gold); ball(s,124,42,14,10,'#ffe2a0'); ball(s,130,39,2.,2.4,'#6b4226')
    line(s,[(118,47),(125,51),(132,47)],1.4,'#6b4226'); eye(s,108,30,7.); cheek(s,107,43,5.); return s.picture()
def fishers():
    s=Sheet(178,148); water(s,6,172,112,'#33a9dc')
    for x in range(22,134,16): line(s,[(x,96),(x,122)],3.,'#8a5a34')
    box(s,12,90,140,99,'#b57a45',2.)
    for x,c,h in((18,'#ff5a4a',44),(56,'#ffce3a',52),(94,'#3fa9f0',42)):
        flat(s,[(x,90),(x,90-h+14),(x+17,90-h-6),(x+34,90-h+14),(x+34,90)],c); line(s,[(x-3,90-h+17),(x+17,90-h-7),(x+37,90-h+17)],2.6,'#ffffff'); door(s,x+11,90,11,20,'#5b3a26'); window(s,x+25,76,8,10)
    box(s,146,48,162,110,'#ffffff',2.); box(s,146,62,162,74,'#ff5031',1.); box(s,146,88,162,100,'#ff5031',1.); box(s,143,42,165,50,'#3a4560',2.); ball(s,154,36,8,8,'#ffe98a'); flat(s,[(142,32),(154,18),(166,32)],'#ff5031')
    return s.picture()
def domes():
    s=Sheet(166,156); water(s,8,158,120,'#2fb4e6'); flat(s,[(10,120),(24,84),(60,52),(104,40),(142,64),(156,120)],'#d8b88a')
    for x,y,w,h in((22,84,40,34),(98,82,44,36),(58,52,42,34)):
        box(s,x,y,x+w,y+h,'#ffffff',4.); s.put(cover(np.maximum(egg(s,x+w/2,y+2,w*.36,w*.38),s.Y-y-2)),shade(s,rgb('#2f7fe0'),x+w/2-3,y-6,w*.4)); line(s,[(x+w/2,y-w*.36),(x+w/2,y-w*.36-8)],1.5,'#ffcf3a'); door(s,x+w*.32,y+h,11,20,'#2f7fe0'); window(s,x+w*.72,y+h*.45,8,9)
    box(s,60,92,92,120,'#fff8ec',3.); door(s,76,120,13,20,'#2f7fe0'); ball(s,14,118,9,7,'#ff6fb1'); ball(s,150,116,10,8,'#ff6fb1'); return s.picture()

names={'Igloo':igloo,'Yurt':yurt,'Stilt':stilt,'Clay':clay,'Pagoda':pagoda,'Candy':candy,'TreeHouse':treehouse,'HouseBoat':houseboat,'Turf':turf,'Market':market,'Church':church,'Fish':fish,'Fountain':fountain,'Sunny':sunny,'Park':park,
    'IceCave':icecave,'Mammoth':mammoth,'Bones':bones,'Dolmen':dolmen,'Toadstool':toadstool,'Blossom':blossom,'Temple':temple,'Geyser':geyser,'Rainbow':rainbow,'Dune':dune,'BlueHole':bluehole,'Lion':lion,'Baobab':baobab,'Organ':organ,
    'SunHall':sunhall,'RockGate':rockgate,'Bridge':bridge,'Tunnel':tunnel,'DrawBridge':drawbridge,'Summit':summit,'Giraffe':giraffe,'Fishers':fishers,'Domes':domes}
