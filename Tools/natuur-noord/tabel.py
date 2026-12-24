"""Writes Source/Eiland/IslandBiomeNoord.inl from short rows, in the order of the struct (IslandBiomes.h), and counts the models."""
import re
PO="model many small big clump wide kin low high flat steep shore inland damp road trunk rock tall crown tilt sink apart far shadow bed spin".split(); LO="model share turn small big clump wide kin low high steep shore inland shade damp road".split()
P=[]; L=[]
def plant(b,note,*rows): P.append((b,note,rows))
def low(b,note,*rows): L.append((b,note,rows))
T=lambda m,many,s,g,**k:dict(model=m,many=many,small=s,big=g,**({"spin":0} if m.startswith(("tree_krom","tree_grens","tree_spook","tree_meidoorn_b")) else {}),**k)
LIG=dict(tilt=1,sink=.05)
STONE=dict(trunk=.6,rock=True,tilt=.6,sink=.32)
plant("Giants","The giant forest. Giants far enough apart to look up between them; the thickest in groves of their own on the low ground; young ones where one of them fell and let the light in; vine maple along the water.",
 T("tree_reus_c",30,.85,1.06,clump=.85,wide=120,kin=130,high=190,steep=.5,road=13,trunk=2.9,rock=True,tall=88,crown=9.5,sink=.4,apart=14),
 T("tree_reus_a",46,.72,1.12,clump=.25,wide=110,high=260,steep=.6,road=11,trunk=2.5,rock=True,tall=78,crown=9,sink=.35,apart=11.5),
 T("tree_reus_b",44,.62,1.10,clump=.22,wide=90,high=300,steep=.65,road=10,trunk=2.2,rock=True,tall=68,crown=8.5,sink=.35,apart=10.5),
 T("tree_reus_jong_a",60,.45,1.20,clump=.8,wide=46,kin=131,high=330,steep=.9,road=6,trunk=.55,tall=31,crown=3.6,sink=.15,apart=4.4),
 T("tree_reus_jong_b",70,.30,1.15,clump=.8,wide=46,kin=131,high=360,steep=1.3,road=5,trunk=.3,tall=19,crown=2.8,sink=.1,apart=3),
 T("tree_wijn_a",44,.7,1.25,clump=.45,wide=34,high=170,steep=.9,damp=.55,road=5,trunk=.16,tall=6.5,crown=3.4,apart=3.8),
 T("tree_wijn_b",40,.7,1.25,clump=.45,wide=34,high=170,steep=.9,damp=.55,road=5,trunk=.16,tall=5.5,crown=3.4,apart=3.8),
 T("bush_salal_a",92,.65,1.3,clump=.8,wide=28,kin=132,high=300,steep=1.1,road=3,tall=1.3,far=200),
 T("bush_huckle_a",26,.7,1.25,clump=.7,wide=24,high=320,steep=1.1,road=3,tall=2.1,far=220),
 T("tree_mosdoorn_a",34,.75,1.12,clump=.8,wide=60,kin=135,high=170,steep=.9,damp=.15,road=8,trunk=.55,tall=14.9,crown=6.5,sink=.2,apart=9),T("tree_mosdoorn_b",44,.7,1.2,clump=.8,wide=60,kin=135,high=190,steep=1,damp=.15,road=7,trunk=.36,tall=10.9,crown=5,sink=.15,apart=7),
 T("tree_hemlock_a",26,.6,1.15,clump=.5,wide=80,kin=-130,high=330,steep=1.2,road=6,trunk=.4,tall=30,crown=3.6,sink=.12,apart=5),T("tree_hemlock_b",40,.5,1.2,clump=.55,wide=50,kin=-130,high=350,steep=1.25,road=5,trunk=.18,tall=13.6,crown=2.4,apart=3),T("tree_hemlock_c",50,.4,1.3,clump=.75,wide=30,kin=-131,high=370,steep=1.3,road=4,trunk=.06,tall=4.3,crown=1.3,apart=1.8),
 T("stone_moss_b5",6,.6,2.8,steep=1.4,**dict(STONE,trunk=.7)),T("stone_moss_a2",5,.5,1.8,clump=.6,wide=26,steep=1.4,**STONE))
low("Giants","Sword ferns in whole fields, moss and wood sorrel where they leave room, skunk cabbage with its yellow lamp along the water, and what shines at night.",
 dict(model="fern_zwaard_a",share=.24,small=.75,big=1.35,clump=.45,wide=19,kin=133,steep=1.2,low=2.9),dict(model="fern_zwaard_b",share=.20,small=.75,big=1.35,clump=.45,wide=19,kin=133,steep=1.2,low=2.9),dict(model="fern_zwaard_c",share=.12,small=.7,big=1.25,steep=1.3,damp=.3,low=2.9),
 dict(model="grass_mos_a",share=.17,small=.8,big=1.3,clump=.5,wide=14,steep=1.2,shade=.4,low=2.9),dict(model="grass_mos_b",share=.13,small=.8,big=1.3,steep=1.2,shade=.4,low=2.9),
 dict(model="flowers_zuring_a",share=.26,turn=1,small=.8,big=1.3,clump=.75,wide=16,kin=-133,steep=.8,shade=.5,low=2.9),dict(model="flowers_zuring_b",share=.18,turn=1,small=.8,big=1.3,clump=.75,wide=16,kin=-133,steep=.8,shade=.5,low=2.9),dict(model="needles_flat",share=.16,turn=1,steep=.8,shade=.8,low=2.9),
 dict(model="flowers_kolf_a",share=.22,turn=2,small=.8,big=1.25,clump=.6,wide=12,steep=.45,damp=1),dict(model="mushroom_gloei_a",share=.05,turn=2,small=.8,big=1.5,clump=.8,wide=18,kin=134,steep=.9,shade=.7,low=2.9),dict(model="mushroom_gloei_b",share=.04,turn=2,small=.8,big=1.5,clump=.8,wide=18,kin=134,steep=.9,shade=.7,low=2.9),
 dict(model="flowers_drieblad_a",share=0.16,turn=2,clump=.9,wide=20,kin=136,steep=.8,shade=.4,low=2.9),dict(model="flowers_drieblad_b",share=0.12,turn=2,clump=.8,wide=20,kin=136,steep=.8,shade=.4,low=2.9),dict(model="grass_paardestaart_a",share=0.4,turn=1,small=.8,big=1.3,clump=.85,wide=16,kin=137,steep=.5,damp=.8),dict(model="grass_paardestaart_b",share=0.22,turn=1,small=.8,big=1.3,clump=.8,wide=16,kin=137,steep=.5,damp=.6),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_dune_a",share=.42,small=.8,big=1.3,clump=.6,wide=13,low=.9,high=3.1),dict(model="grass_mos_a",share=.55,small=.9,big=1.5,clump=.7,wide=22,kin=137,steep=1.2,low=2.9),dict(model="needles_flat",share=.45,small=.9,big=1.3,clump=.5,wide=17,kin=-137,low=2.9),dict(model="grass_mos_b",share=1,small=.9,big=1.45,steep=1.2,low=2.9))
plant("Flowers","The blossom valley: cherries in orchards that nobody planted, weeping ones by the water, magnolias alone in the grass.",
 T("tree_sakura_a",78,.75,1.2,clump=.75,wide=85,kin=101,high=220,steep=.7,road=6,trunk=.32,tall=6.1,crown=4.6,sink=.1,apart=7),
 T("tree_sakura_c",74,.7,1.25,clump=.7,wide=60,kin=101,high=260,steep=.8,road=5,trunk=.17,tall=3.9,crown=2.4,apart=4.2),
 T("tree_sakura_b",44,.8,1.2,high=90,steep=.6,damp=.8,road=6,trunk=.34,tall=6.5,crown=4.2,sink=.1,apart=7.5),
 T("tree_magnolia_a",20,.75,1.2,clump=.6,wide=50,kin=-101,high=200,steep=.6,road=5,trunk=.15,tall=4.8,crown=2.3,apart=5),
 T("tree_birch_a",5,.6,1.1,clump=.9,wide=55,high=260,steep=.8,road=5,trunk=.22,tall=16.9,crown=3,apart=3.2),
 T("tree_sakura_d",42,.7,1.25,clump=.75,wide=40,kin=101,high=260,steep=.8,road=4.5,trunk=.06,tall=3.2,crown=1.4,apart=2.8),T("tree_sakura_val",2.2,.8,1.05,high=200,steep=.35,road=11,apart=9,**LIG),
 T("tree_kers_roze_a",34,.7,1.2,clump=.96,wide=95,kin=-103,high=240,steep=.7,road=6,trunk=.25,tall=8.6,crown=3,sink=.1,apart=5.5),T("tree_kers_roze_b",30,.7,1.25,clump=.96,wide=95,kin=-103,high=260,steep=.8,road=5,trunk=.14,tall=4.3,crown=1.8,apart=3.4),
 T("tree_magnolia_b",9,.75,1.15,clump=.7,wide=60,kin=-101,high=200,steep=.6,road=6,trunk=.2,tall=7.9,crown=3.2,sink=.1,apart=6),
 T("bush_azalea_a",24,.65,1.2,clump=.8,wide=32,kin=104,high=240,steep=.8,road=3,tall=1.2,apart=1.7,far=260),T("bush_azalea_b",24,.65,1.25,clump=.8,wide=32,kin=-104,high=240,steep=.8,road=3,tall=1.0,apart=1.4,far=240),T("bush_azalea_c",18,.7,1.3,clump=.8,wide=32,kin=104,high=240,steep=.9,road=3,tall=.8,apart=1.2,far=220),T("bush_kerrie_a",9,.7,1.15,clump=.92,wide=44,kin=105,high=240,steep=.8,road=4,tall=1.95,apart=2,far=300),T("bush_kerrie_b",9,.7,1.2,clump=.92,wide=44,kin=105,high=240,steep=.8,road=3,tall=1.2,apart=1.4,far=240),
 T("stone_moss_b5",5,.35,1.6,clump=.7,wide=30,steep=1.2,**dict(STONE,trunk=.7)))
low("Flowers","Short grass under the trees with what fell from them, lavender and mixed flowers in the open.",
 dict(model="grass_short_a",share=.58,shade=.3),dict(model="grass_lush_a",share=.30,clump=.4,wide=26),dict(model="grass_dune_a",share=.55,small=.85,big=1.35,clump=.55,wide=13,low=.9,high=9,inland=45,shade=-.6),
 dict(model="leaves_petals_a",share=.75,turn=1,small=.8,big=1.4,steep=.8,shade=1),dict(model="flowers_lavendel_a",share=.24,turn=1,clump=.95,wide=30,kin=102,steep=.6,shade=-1),
 dict(model="flowers_mix",share=.22,turn=2,clump=.8,wide=24,kin=-102,shade=-.8),dict(model="flowers_daisy",share=.12,turn=2,clump=.7,wide=18),
 dict(model="flowers_iris_a",share=0.45,turn=2,small=.8,big=1.2,clump=.85,wide=14,kin=103,steep=.4,damp=1),dict(model="flowers_iris_b",share=0.4,turn=2,small=.8,big=1.2,clump=.85,wide=14,kin=-103,steep=.4,damp=1),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_lush_b",share=.45,small=.6,big=1.0,clump=.7,wide=22,kin=104),dict(model="grass_short_b",share=1,small=.9,big=1.2))
plant("Heath","Purple heath with paths of sand: junipers like people standing still, broom in yellow heaps, a pine here and there that the wind bent.",
 T("tree_krom_a",3,.8,1.15,steep=.6,road=5,trunk=.3,tall=5.9,crown=3.4,sink=.1,apart=9),T("tree_krom_b",4,.8,1.25,clump=.5,wide=60,steep=.7,road=5,trunk=.22,tall=3.5,crown=2.4,sink=.1,apart=6),
 T("bush_jenever_a",46,.55,1.25,clump=.85,wide=42,kin=91,steep=.7,road=3,trunk=.3,tall=3.3,apart=1.6),T("bush_jenever_b",26,.7,1.2,clump=.85,wide=42,kin=91,steep=.7,road=3,tall=2.2,apart=2),
 T("bush_brem_a",52,.6,1.25,clump=.9,wide=30,kin=-91,steep=.8,road=2.5,tall=1.9,far=300),T("tree_birch_a",3,.45,.8,clump=.9,wide=40,steep=.6,road=5,trunk=.18,tall=16.9,crown=2.4,apart=3.2),
 T("tree_krom_c",.8,.85,1.15,steep=.35,road=9,apart=8,sink=.05),T("tree_krom_d",2,.8,1.15,clump=.5,wide=60,steep=.6,road=7,trunk=.4,tall=6.3,crown=4,sink=.1,apart=9),T("tree_krom_e",9,.7,1.6,clump=.75,wide=40,steep=.8,road=4,trunk=.08,tall=1.7,crown=1,apart=2.4),T("tree_berk_groep",4,.7,1.1,clump=.9,wide=40,steep=.6,damp=.3,road=5,trunk=.12,tall=7.2,crown=1.8,apart=3.4),
 T("stone_moss_b5",1.5,.4,1.7,steep=1.2,**dict(STONE,trunk=.7)),
 T("stone_zwerf_a",1.2,0.4,1,steep=0.42,**dict(STONE,trunk=1.2)),T("stone_zwerf_c",2.5,0.6,1.3,clump=0.6,wide=40,steep=0.42,**dict(STONE,trunk=0.6)))
low("Heath","Heather against heather; golden moor grass where it is wet; the sheep keep paths open between the groves.",
 dict(model="flowers_hei_a",share=.74,small=.95,big=1.45,clump=.45,wide=17,kin=92,low=1.4),dict(model="flowers_hei_b",share=.26,small=.9,big=1.35,clump=.4,wide=17,kin=92,low=1.4),dict(model="flowers_hei_a",share=.38,turn=1,small=.9,big=1.35,clump=.55,wide=11,kin=92,low=1.4),dict(model="grass_dune_a",share=.35,clump=.4,wide=12,low=1.2,high=9,inland=70),
 dict(model="grass_pijp_a",share=.35,turn=1,small=.8,big=1.2,clump=.8,wide=22,damp=.3),dict(model="grass_pijp_b",share=.2,turn=1,small=.8,big=1.3),dict(model="mushroom_brown",share=.02,turn=2),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="flowers_hei_b",share=.45,small=.7,big=1.2,clump=.6,wide=24,kin=-92,low=1.4),dict(model="grass_pijp_b",share=.35,small=.7,big=1.1,clump=.7,wide=28,kin=93),dict(model="grass_short_b",share=1,small=.8,big=1.15))
plant("Pine","The pine wood: spruces close together, golden larches in groves of their own, birches at the edge, dead silver ones, and what the storm laid down.",
 T("tree_spruce_a",73.6,.45,1.25,clump=.45,wide=90,kin=31,high=420,steep=1,road=5,trunk=.3,tall=22.4,crown=3,apart=3.4),T("tree_spruce_b",64.4,.45,1.2,clump=.45,wide=90,kin=31,high=420,steep=1,road=5,trunk=.3,tall=22.9,crown=3,apart=3.4),
 T("tree_spruce_d",51.5,.35,1.1,clump=.4,wide=50,high=460,steep=1.1,road=4,trunk=.2,tall=11,crown=2.4,apart=2.4),T("tree_lariks_a",68.1,.6,1.2,clump=.95,wide=75,kin=-31,high=400,steep=1,road=5,trunk=.3,tall=22,crown=3,apart=3.8),
 T("tree_lariks_b",51.5,.5,1.15,clump=.95,wide=75,kin=-31,high=430,steep=1.1,road=4,trunk=.2,tall=13,crown=2.4,apart=3),T("tree_pine_a",23.9,.6,1.2,clump=.9,wide=60,high=360,steep=1,damp=-.4,road=5,trunk=.3,tall=19.2,crown=3.2,apart=4),
 T("tree_grens_a",23.9,.8,1.4,low=300,high=520,steep=1.2,road=3,trunk=.12,tall=3.3,crown=1.2,apart=2.4),T("tree_dor_a",2.8,.6,1.15,high=430,steep=1,road=5,trunk=.3,tall=14.4,sink=.1,apart=2.5),
 T("trunk_wortel",1.6,.75,1.1,steep=.4,road=12,tilt=1,sink=.05,apart=5),
 T("tree_spruce_e",64.4,.35,1.3,clump=.75,wide=26,kin=33,high=500,steep=1.1,road=4,trunk=.05,tall=3,crown=.9,apart=1.3),T("tree_spruce_f",13.8,.8,1.15,clump=.5,wide=110,kin=31,high=330,steep=.9,road=6,trunk=.5,tall=31,crown=4,sink=.1,apart=6),T("tree_spruce_c",40.5,.5,1.2,clump=.45,wide=90,kin=31,high=420,steep=1,road=5,trunk=.27,tall=18.5,crown=2.8,apart=3.2),
 T("tree_lariks_c",10.1,.75,1.1,clump=.9,wide=75,kin=-31,high=360,steep=.9,road=6,trunk=.6,tall=23.6,crown=4,sink=.15,apart=6),T("tree_lariks_d",40.5,.4,1.4,clump=.95,wide=40,kin=-31,high=460,steep=1.1,road=4,trunk=.05,tall=3.6,crown=1,apart=1.5),T("tree_pine_b",18.4,.6,1.2,clump=.9,wide=60,high=360,steep=1,damp=-.4,road=5,trunk=.3,tall=16.4,crown=3.2,apart=4),T("tree_pine_c",16.6,.4,1.3,clump=.9,wide=50,high=380,steep=1.1,damp=-.4,road=4,trunk=.06,tall=4.3,crown=1.3,apart=1.8),
 T("tree_birch_c",8.3,.55,1.1,clump=.95,wide=50,kin=34,high=300,steep=.9,road=5,trunk=.17,tall=12.5,crown=2.4,apart=3),T("tree_berk_groep",7.4,.7,1.15,clump=.95,wide=50,kin=34,high=320,steep=.9,road=5,trunk=.12,tall=7.2,crown=1.8,apart=3),T("tree_dor_b",1.8,.75,1.15,high=400,steep=.8,road=7,trunk=.38,tall=10.8,sink=.15,apart=3.5),
 T("trunk_val_den",2.4,.7,1.15,high=420,steep=.4,road=12,apart=6,**LIG),T("trunk_val_berk",2,.7,1.2,high=300,steep=.4,road=8,apart=4,**LIG),
 T("stone_moss_b5",8,.5,2.6,steep=1.4,**dict(STONE,trunk=.7)),T("stone_moss_a2",7,.4,1.8,clump=.6,wide=26,steep=1.4,**STONE),
 T("stone_plaat_a",1.6,0.5,1.6,clump=0.8,wide=60,low=120,steep=1.5,**dict(STONE,trunk=1.1)))
low("Pine","Needles, blueberries on their way to red, moss, ferns along the water, and the red mushroom from the book.",
 dict(model="bush_bosbes_a",share=.24,small=.8,big=1.3,clump=.7,wide=20,kin=32,steep=1.1),dict(model="bush_bosbes_b",share=.16,small=.8,big=1.3,clump=.7,wide=20,kin=32,low=140,steep=1.1),dict(model="grass_mos_a",share=.16,small=.8,big=1.3,clump=.6,wide=14,steep=1.2,shade=.5,low=2.9),dict(model="grass_mos_b",share=.16,small=.8,big=1.3,steep=1.2,shade=.5,low=2.9),dict(model="fern_a",share=.12,small=.8,big=1.3,clump=.5,wide=16,damp=.5,low=2.9),dict(model="grass_dune_a",share=.40,small=.85,big=1.35,clump=.55,wide=13,low=.9,high=9,inland=40,shade=-.6),
 dict(model="needles_flat",share=.45,turn=1,shade=1,low=2.9),dict(model="grass_dry_a",share=.10,turn=1,shade=-1),dict(model="mushroom_red",share=.05,turn=2,big=1.6,clump=.8,wide=14,shade=.8,low=2.9),
 dict(model="flowers_vinger_a",share=0.2,turn=2,small=.8,big=1.25,clump=.93,wide=26,kin=35,steep=1,shade=-.7),dict(model="flowers_vinger_b",share=0.1,turn=2,small=.8,big=1.25,clump=.93,wide=26,kin=35,steep=1,shade=-.5),dict(model="grass_paardestaart_a",share=0.3,turn=1,small=.7,big=1.1,clump=.85,wide=16,steep=.5,damp=.9),dict(model="flowers_wilgenroos_a",share=.30,turn=2,small=.8,big=1.15,clump=.9,wide=30,kin=-35,steep=1,shade=-.8),dict(model="flowers_wilgenroos_b",share=.18,turn=2,small=.8,big=1.2,clump=.9,wide=30,kin=-35,steep=1,shade=-.7),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_pijp_b",share=.30,small=.6,big=1.0,clump=.7,wide=28,kin=37,shade=-1),dict(model="grass_short_b",share=.45,small=.9,big=1.25,shade=-1),dict(model="needles_flat",share=.60,small=.9,big=1.3,clump=.6,wide=19,kin=36,low=2.9),dict(model="grass_mos_b",share=1,small=.9,big=1.4,steep=1.2,low=2.9))
plant("Snow","The white land: spruces that carry their snow low on the slopes, thinner and smaller as it gets higher, then only the bent ones, then stone.",
 T("tree_sneeuw_a",46,.35,1.3,clump=.82,wide=58,kin=41,high=230,steep=.9,road=5,trunk=.26,tall=15.5,crown=2,apart=3),T("tree_sneeuw_b",60,.4,1.2,clump=.75,wide=85,kin=41,high=270,steep=1,road=4,trunk=.14,tall=7.2,crown=1.5,apart=2.4),
 T("tree_grens_a",20,.7,1.3,clump=.7,wide=50,low=60,high=330,steep=1.1,road=3,trunk=.12,tall=3.3,apart=2.4),T("tree_grens_b",18,.7,1.3,clump=.7,wide=50,low=90,high=360,steep=1.2,road=3,trunk=.1,tall=2.1,apart=2),
 T("tree_dor_a",1.5,.5,.9,high=260,steep=.9,road=5,trunk=.3,tall=14.4,sink=.1,apart=2.5),
 T("tree_sneeuw_c",22,.55,1.3,clump=.88,wide=120,kin=44,high=190,steep=.8,road=6,trunk=.35,tall=23,crown=2.6,sink=.1,apart=4.4),T("tree_sneeuw_d",84,.3,1.5,clump=.88,wide=34,kin=-44,high=300,steep=1.1,road=3.5,trunk=.06,tall=2.7,crown=.9,apart=1.4),
 T("tree_spook_a",30,.7,1.25,clump=.8,wide=90,kin=-42,low=120,high=400,steep=.9,road=4,trunk=.95,tall=6,crown=1.4,sink=.1,apart=2.6),T("tree_spook_b",36,.6,1.3,clump=.8,wide=90,kin=-42,low=120,high=430,steep=1,road=4,trunk=.9,tall=3.9,crown=1.2,sink=.1,apart=2.4),T("tree_spook_c",18,.75,1.2,clump=.8,wide=90,kin=-42,low=130,high=380,steep=.8,road=5,trunk=1.1,tall=7.3,crown=1.6,sink=.12,apart=3),
 T("trunk_val_sneeuw",1.8,.75,1.2,high=260,steep=.4,road=8,apart=5,**LIG),
 T("stone_zwerf_b",3,.5,3,steep=0.42,**dict(STONE,trunk=.7)),T("stone_sneeuw_a",4,.6,1.9,steep=1.1,**dict(STONE,trunk=1.0,tilt=.3)),T("stone_sneeuw_b",7,.6,1.6,clump=.6,wide=50,steep=1.1,**dict(STONE,trunk=.6,tilt=.3)),T("stone_sneeuw_c",10,.7,1.7,clump=.6,wide=40,steep=1.1,**dict(STONE,trunk=0,tilt=.4)),
 T("sneeuw_duin_a",3,.7,1.3,clump=.5,wide=80,steep=.35,road=6,rock=True,tilt=1,sink=.04,spin=0,far=320),T("sneeuw_duin_b",9,.7,1.4,clump=.6,wide=60,steep=.45,road=4,rock=True,tilt=1,sink=.04,spin=0,far=260),T("sneeuw_duin_c",16,.7,1.5,clump=.6,wide=40,steep=.55,road=3,rock=True,tilt=1,sink=.03,spin=0,far=200),
 T("bush_sneeuw_a",16,.7,1.25,clump=.85,wide=34,kin=45,high=240,steep=.8,road=3,tall=1.0,apart=1.6,far=260),T("bush_sneeuw_b",18,.7,1.3,clump=.85,wide=34,kin=45,high=280,steep=.9,road=3,tall=.7,apart=1.2,far=220),
 T("stone_plaat_a",4,0.6,2.2,clump=0.8,wide=45,steep=1.6,**dict(STONE,trunk=1.1)),T("stone_plaat_b",5,0.6,1.9,clump=0.8,wide=45,steep=1.6,**dict(STONE,trunk=0.6)),T("stone_zwerf_a",1.5,0.5,1.6,steep=0.42,**dict(STONE,trunk=1.2)))
low("Snow","Cushions where something lies under the snow, frozen stalks with rime on them, a tuft that still sticks out.",dict(model="sneeuw_bult_a",share=.26,small=.7,big=1.6,clump=.75,wide=27,kin=46,steep=.9),dict(model="sneeuw_bult_b",share=.20,small=.7,big=1.5,clump=.6,wide=17,kin=46,steep=1),
 dict(model="grass_rijp_a",share=.15,turn=1,small=.8,big=1.35,clump=.9,wide=31,kin=47,high=340,steep=.7),dict(model="grass_rijp_b",share=.10,turn=1,small=.8,big=1.35,clump=.85,wide=31,kin=47,high=340,steep=.7),dict(model="grass_dry_a",share=.05,small=.6,big=.9,clump=.8,wide=16,steep=.6),dict(model="grass_pijp_b",share=.03,small=.6,big=.8,clump=.8,wide=16,steep=.6),
 dict(model="flowers_krokus_a",share=0.16,turn=1,small=.8,big=1.2,clump=.95,wide=22,kin=43,high=150,steep=.6),dict(model="flowers_krokus_b",share=0.1,turn=1,small=.8,big=1.2,clump=.95,wide=22,kin=-43,high=150,steep=.6))
plant("Tundra","No tree higher than he is: red dwarf birch in hollows, bent spruce where a stone gives shelter, stones the ice left behind.",
 T("bush_dwerg_a",70,.6,1.35,clump=.85,wide=30,kin=151,steep=.9,road=2.5,tall=.9,far=260),T("tree_grens_b",7,.7,1.2,clump=.8,wide=36,high=190,steep=.9,road=3,trunk=.1,tall=2.1,apart=2.4),
 T("bush_wolwilg_a",46,.7,1.4,clump=.85,wide=28,kin=-151,steep=.9,road=2.5,damp=.35,tall=.8,far=260),T("bush_wolwilg_b",34,.7,1.4,clump=.8,wide=28,kin=-151,steep=.9,road=2.5,tall=.7,far=240),T("tree_lariks_d",3,.35,.9,clump=.95,wide=50,high=160,steep=.8,road=4,trunk=.05,tall=3.6,crown=1,apart=2),T("tree_krom_e",3,.6,1.1,clump=.9,wide=60,high=150,steep=.8,road=4,trunk=.07,tall=1.7,crown=1,apart=3),
 T("stone_plaat_b",7,.35,2.4,clump=.5,wide=60,steep=1.4,**dict(STONE,trunk=.7)),T("stone_kei_a",5,.5,1.5,clump=.7,wide=24,steep=1.2,**dict(STONE,trunk=.9)),T("stone_kei_b",9,.5,1.6,clump=.7,wide=24,steep=1.4,**dict(STONE,trunk=.45)),
 T("stone_zwerf_a",3,0.5,1.7,clump=0.5,wide=70,steep=0.42,**dict(STONE,trunk=1.2)),T("stone_zwerf_b",1.4,0.7,1.5,steep=0.4,**dict(STONE,trunk=0.9)),T("stone_zwerf_c",5,0.6,1.5,clump=0.6,wide=40,steep=0.42,**dict(STONE,trunk=0.6)),T("stone_vorst_a",7,.7,1.5,clump=.9,wide=34,kin=-152,steep=.3,road=4,sink=.02,far=170),T("stone_vorst_b",7,.7,1.5,clump=.9,wide=34,kin=-152,steep=.3,road=4,sink=.02,far=170))
low("Tundra","The carpet of red and ochre; cotton grass where it is wet.",
 dict(model="grass_rood_a",share=.36,small=.9,big=1.35),dict(model="grass_rood_b",share=.28,small=.9,big=1.35),dict(model="grass_toendra_a",share=.22,small=.8,big=1.3,clump=.4,wide=15),
 dict(model="flowers_wol_a",share=.30,turn=1,small=.8,big=1.2,clump=.8,wide=22,kin=152,steep=.5,damp=.6),dict(model="flowers_wol_b",share=.14,turn=1,small=.8,big=1.2,clump=.6,wide=22,kin=152,steep=.6),
 dict(model="flowers_poolpapaver_a",share=0.2,turn=2,small=.8,big=1.25,clump=.85,wide=20,kin=153,steep=.9,damp=-.3),dict(model="flowers_poolpapaver_b",share=0.12,turn=2,small=.8,big=1.25,clump=.8,wide=20,kin=153,steep=.9),dict(model="flowers_steenbreek_a",share=0.1,turn=2,small=.7,big=1.2,clump=.85,wide=24,kin=-153,steep=1.2),dict(model="flowers_steenbreek_b",share=0.08,turn=2,small=.7,big=1.3,clump=.7,wide=24,steep=1.2),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_rood_b",share=.38,small=.8,big=1.3,clump=.5,wide=24,kin=-153),dict(model="grass_toendra_a",share=1,small=.9,big=1.4))
plant("Wood","The old wood: oaks and beeches in groves of their own, birches at the edge, maples that turn; here and there an oak that was already there when everything else was a seed.",
 T("tree_eik_oud_a",1.3,.85,1.15,high=160,steep=.45,road=13,trunk=1.35,rock=True,tall=14.7,crown=9.5,sink=.3,apart=17),
 T("tree_oak_a",38.4,.5,1.25,clump=.45,wide=120,kin=21,high=260,steep=.8,road=6,trunk=.32,tall=15.2,crown=5,apart=4.4),T("tree_oak_b",35.2,.5,1.2,clump=.45,wide=120,kin=21,high=260,steep=.8,road=6,trunk=.32,tall=16,crown=5,apart=4.4),
 T("tree_beech_a",51.2,.5,1.25,clump=.85,wide=120,kin=-21,high=280,steep=.9,road=6,trunk=.3,tall=18.6,crown=4.6,apart=4.2),T("tree_beech_b",38.4,.55,1.2,clump=.85,wide=120,kin=-21,high=280,steep=.9,road=6,trunk=.3,tall=16.5,crown=4.6,apart=4.2),
 T("tree_birch_a",36.8,.55,1.2,clump=.95,wide=55,kin=22,high=300,steep=.9,road=5,trunk=.22,tall=16.9,crown=3,apart=3.2),T("tree_maple_a",27.2,.65,1.25,clump=.95,wide=80,kin=23,high=260,steep=.8,road=6,trunk=.28,tall=13.6,crown=4.4,apart=4.4),
 T("bush_a",60,.6,1.3,clump=.55,wide=34,steep=.9,road=3,tall=2.2,far=260),T("trunk_wortel",.8,.6,.9,steep=.35,road=12,tilt=1,sink=.05,apart=5),
 T("tree_oak_c",25.6,.55,1.2,clump=.45,wide=120,kin=21,high=260,steep=.8,road=6,trunk=.36,tall=17.1,crown=5,apart=4.6),T("tree_oak_d",24,.5,1.25,clump=.45,wide=120,kin=21,high=260,steep=.8,road=6,trunk=.32,tall=13.4,crown=5,apart=4.4),T("tree_birch_b",20.8,.55,1.2,clump=.95,wide=55,kin=22,high=300,steep=.9,road=5,trunk=.22,tall=17.3,crown=3.1,apart=3.2),T("tree_birch_c",22.4,.55,1.2,clump=.95,wide=55,kin=22,high=300,steep=.9,road=5,trunk=.18,tall=12.5,crown=2.5,apart=2.8),
 T("tree_berk_groep",16,.7,1.2,clump=.95,wide=55,kin=22,high=300,steep=.9,road=5,trunk=.12,tall=7.2,crown=1.8,apart=3),T("tree_maple_b",19.2,.65,1.25,clump=.95,wide=80,kin=23,high=260,steep=.8,road=6,trunk=.26,tall=12.2,crown=4,apart=4.2),T("tree_lime_a",5.6,.7,1.15,clump=.6,wide=90,high=200,steep=.7,road=7,trunk=.42,tall=20.1,crown=4.8,sink=.1,apart=6),
 T("tree_beuk_jong",41.6,.5,1.25,clump=.7,wide=40,kin=-21,high=280,steep=1,road=4.5,trunk=.08,tall=6.2,crown=1.6,apart=2),T("tree_eik_jong",32,.5,1.3,clump=.7,wide=40,kin=21,high=280,steep=1,road=4.5,trunk=.08,tall=4.5,crown=1.5,apart=2),T("trunk_val_eik",1.5,.75,1.05,high=200,steep=.35,road=12,apart=8,**LIG),T("trunk_val_berk",2.4,.7,1.2,high=260,steep=.4,road=8,apart=4,**LIG),
 T("stone_moss_a2",6,.4,1.9,clump=.5,wide=30,steep=1.3,**STONE),T("stone_moss_b5",2,.5,2,steep=1.3,**dict(STONE,trunk=.7)))
low("Wood","A blue haze of bluebells under the beeches, ferns in the hollows, fallen leaves, a mushroom.",
 dict(model="flowers_hyacint_a",share=.46,small=.85,big=1.25,clump=.9,wide=42,kin=-21,steep=.8,shade=.6),dict(model="fern_a",share=.24,small=.8,big=1.35,clump=.6,wide=21,shade=.6,low=2.9),dict(model="grass_lush_a",share=.20,small=.7,big=1,shade=-.5),dict(model="grass_dune_a",share=.50,small=.85,big=1.35,clump=.55,wide=13,low=.9,high=9,inland=45,shade=-.6),
 dict(model="leaves_flat",share=.42,turn=1,shade=1),dict(model="grass_mos_b",share=.08,turn=1,small=.7,big=1.1,shade=.7,low=2.9),dict(model="mushroom_brown",share=.04,turn=2,big=1.4,clump=.7,wide=14,shade=.8,low=2.9),dict(model="mushroom_red",share=.02,turn=2,big=1.4,clump=.8,wide=14,shade=.8,low=2.9),
 dict(model="flowers_vinger_b",share=0.07,turn=2,small=.8,big=1.2,clump=.93,wide=26,steep=.9,shade=-.5),dict(model="grass_paardestaart_b",share=0.24,turn=1,small=.7,big=1.1,clump=.85,wide=16,steep=.5,damp=.9),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_lush_c",share=.40,small=.55,big=.95,clump=.85,wide=24,kin=23,shade=-.4),dict(model="grass_lush_b",share=.45,small=.7,big=1.1,clump=.6,wide=26,kin=24,shade=-1),dict(model="grass_short_b",share=.55,small=.9,big=1.25,shade=-1),dict(model="leaves_flat",share=1,small=.9,big=1.35))
plant("Meadow","Open grass: an oak alone, hawthorn in flower along nothing in particular, pollard willows where it is wet.",
 T("tree_eik_oud_a",.25,.8,1.05,high=120,steep=.35,road=14,trunk=1.35,rock=True,tall=14.7,crown=9.5,sink=.3,apart=17),T("tree_oak_a",4,.6,1.25,clump=.85,wide=70,kin=11,high=200,steep=.6,road=6,trunk=.3,tall=15.2,crown=5,apart=5),T("tree_beech_a",3,.6,1.15,clump=.9,wide=70,kin=11,high=200,steep=.6,road=6,trunk=.3,tall=18.6,crown=4.6,apart=5),
 T("tree_meidoorn_a",7,.6,1.2,clump=.7,wide=46,high=200,steep=.7,road=5,trunk=.19,tall=5.8,crown=3,apart=4),T("tree_knotwilg_a",24,.8,1.15,high=70,steep=.35,damp=1,road=4,trunk=.4,tall=5.6,crown=2.2,sink=.1,apart=5.5),
 T("tree_lime_a",1.1,.75,1.15,high=160,steep=.5,road=9,trunk=.42,tall=20.1,crown=5,sink=.1,apart=9),T("tree_meidoorn_b",6,.7,1.2,clump=.8,wide=46,high=200,steep=.7,road=5,trunk=.17,tall=4.6,crown=2.6,apart=4),T("tree_knotwilg_b",9,.8,1.15,high=70,steep=.35,damp=1,road=4,trunk=.5,tall=5.4,crown=2.6,sink=.1,apart=5.5),T("tree_eik_jong",4,.6,1.3,clump=.85,wide=60,kin=11,high=200,steep=.7,road=5,trunk=.08,tall=4.5,crown=1.5,apart=2.6),
 T("tree_poplar_a",3,.75,1.1,clump=.97,wide=26,high=90,steep=.4,damp=.5,road=7,trunk=.3,tall=21.3,crown=1.9,sink=.1,apart=3.4),T("tree_apple_a",3,.7,1.2,clump=.97,wide=40,high=150,steep=.5,road=6,trunk=.17,tall=5.4,crown=2.4,apart=4.5),T("trunk_val_eik",.12,.7,.95,high=150,steep=.3,road=14,apart=9,**LIG),
 T("bush_roos_a",22,.7,1.2,clump=.85,wide=30,kin=15,high=220,steep=.8,road=4,tall=1.8,apart=2.0,far=300),T("bush_roos_b",22,.7,1.25,clump=.8,wide=30,kin=15,high=220,steep=.8,road=3,tall=1.25,apart=1.5,far=260),T("bush_a",9,.5,1.1,clump=.8,wide=30,kin=15,steep=.7,road=3,tall=2.2,apart=2.2,far=300),T("stone_moss_a2",5,.35,1.4,clump=.5,wide=36,steep=1.2,**STONE),
 T("stone_zwerf_c",3,0.6,1.4,clump=0.6,wide=50,steep=0.42,**dict(STONE,trunk=0.6)),T("trunk_val_berk",.8,.6,1.0,high=200,steep=.35,road=9,apart=5,**LIG))
low("Meadow","Hay as high as his knees, flowers of one kind together, short grass where animals were.",
 dict(model="grass_lush_a",share=.24,clump=.3,wide=30),dict(model="grass_hooi_a",share=.20,small=.8,big=1.15,clump=.6,wide=34,kin=12,shade=-.4),dict(model="grass_hooi_b",share=.14,small=.8,big=1.15,clump=.7,wide=34,kin=12,shade=-.4),dict(model="grass_tall_a",share=.20,clump=.4,wide=34,kin=12),dict(model="grass_short_a",share=.30,clump=.4,wide=34,kin=-12),dict(model="grass_dune_a",share=.62,small=.85,big=1.35,clump=.55,wide=13,low=.9,high=9,inland=55,shade=-.6),
 dict(model="flowers_butter",share=.30,turn=1,clump=.92,wide=30,kin=13,shade=-.7),dict(model="flowers_daisy",share=.26,turn=1,clump=.92,wide=30,kin=-13,shade=-.5),dict(model="flowers_poppy",share=.2,turn=1,clump=.97,wide=40,shade=-.8),
 dict(model="flowers_mix",share=.18,turn=2,clump=.7,wide=20),dict(model="flowers_puff",share=.16,turn=2,clump=.85,wide=22,kin=18,shade=-.5),dict(model="flowers_corn",share=.14,turn=2,clump=.95,wide=32,kin=-15,shade=-.8),dict(model="flowers_fluit_a",share=.26,turn=2,small=.8,big=1.15,clump=.8,wide=30,kin=15,steep=.8),dict(model="flowers_fluit_b",share=.16,turn=2,small=.8,big=1.2,clump=.6,wide=30,kin=15,steep=.8),dict(model="flowers_wilgenroos_a",share=.10,turn=2,small=.8,big=1.1,clump=.95,wide=28,kin=16,shade=-.5),
 dict(model="flowers_iris_a",share=0.4,turn=2,small=.8,big=1.2,clump=.85,wide=14,kin=14,steep=.4,damp=1),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_lush_b",share=.60,small=.75,big=1.15,clump=.6,wide=26,kin=17),dict(model="grass_short_b",share=1,small=.9,big=1.25))
plant("Steppe","Grass to the horizon: a few old pines and thorn trees, stones that lie as if somebody forgot them.",
 T("tree_iep_a",.9,.75,1.15,clump=.6,wide=90,steep=.45,road=9,trunk=.46,tall=9.9,crown=6,sink=.12,apart=10),T("tree_iep_b",1.8,.7,1.2,clump=.7,wide=90,steep=.5,road=7,trunk=.28,tall=6.5,crown=3.8,sink=.1,apart=6),T("tree_bare_a",.35,.8,1.2,steep=.5,road=7,trunk=.17,tall=5.5,crown=2,apart=5),T("tree_poplar_b",5,.6,1.05,clump=.97,wide=26,high=140,steep=.4,road=6,trunk=.3,tall=21.6,crown=2,sink=.1,apart=3.6),
 T("bush_alsem_a",42,.65,1.2,clump=.6,wide=38,kin=163,steep=.9,road=3,tall=1.2,apart=1.5,far=240),T("bush_alsem_b",36,.7,1.3,clump=.6,wide=38,kin=163,steep=.9,road=2.5,tall=.75,apart=1.1,far=200),T("grass_pol_a",46,.65,1.15,clump=.7,wide=30,kin=-163,steep=.8,road=3,tall=1.6,apart=1.3,far=240),
 T("tree_krom_b",.8,1,1.5,clump=.6,wide=70,steep=.6,road=6,trunk=.22,tall=3.5,crown=2.4,sink=.1,apart=9),T("bush_brem_a",3,.5,1.0,clump=.9,wide=40,steep=.7,road=3,tall=1.9,far=300),T("stone_kei_a",2.2,.5,1.9,clump=.6,wide=70,steep=1.2,**dict(STONE,trunk=.9)),T("stone_kei_b",3,.5,1.9,clump=.6,wide=70,steep=1.3,**dict(STONE,trunk=.45)),
 T("stone_plaat_a",1.6,0.5,1.7,clump=0.85,wide=60,steep=1.4,**dict(STONE,trunk=1.1)),T("stone_zwerf_a",0.8,0.5,1.6,steep=0.42,**dict(STONE,trunk=1.2)),T("stone_plaat_b",2.2,0.5,1.5,clump=0.85,wide=60,steep=1.4,**dict(STONE,trunk=0.6)))
low("Steppe","Feather grass that the wind lays down in waves.",
 dict(model="grass_veer_a",share=.36,small=.85,big=1.35,clump=.65,wide=44,kin=161),dict(model="grass_veer_b",share=.14,small=.7,big=1.2,clump=.4,wide=44,kin=161),dict(model="grass_tall_a",share=.04,small=.8,big=1.0,clump=.7,wide=30,kin=-161),dict(model="grass_steppe_a",share=.34,small=.85,big=1.35,clump=.3,wide=30,kin=-161),
 dict(model="grass_steppe_b",share=.55,turn=1,small=.8,big=1.25),dict(model="grass_toendra_a",share=.18,turn=1),dict(model="grass_pol_b",share=.18,turn=2,small=.75,big=1.25,clump=.5,wide=30,kin=-163),dict(model="grass_dune_a",share=.12,turn=2,small=.8,big=1.2,clump=.5,wide=26),dict(model="flowers_poppy",share=.10,turn=2,clump=.95,wide=36),dict(model="flowers_mix",share=.08,turn=2,clump=.9,wide=26),
 dict(model="flowers_tulp_a",share=0.34,turn=2,small=.8,big=1.25,clump=.92,wide=34,kin=162,steep=.8),dict(model="flowers_tulp_b",share=0.24,turn=2,small=.8,big=1.25,clump=.92,wide=34,kin=-162,steep=.8),
 # What the rows above leave open is never bare: the last one takes every square that is left.
 dict(model="grass_hooi_b",share=.14,small=.6,big=1.0,clump=.8,wide=36,kin=164),dict(model="grass_steppe_b",share=1,small=.9,big=1.4))
plant("Sea","Under water: the wood of kelp, and mussel banks on the mud flats.",
 T("kelp_a",70,.6,1.15,clump=.75,wide=42,kin=181,low=-17,high=-7.5,steep=1.2,road=6,far=150,shadow=False,bed="Bed::Kelp"),T("kelp_b",85,.55,1.15,clump=.7,wide=34,kin=181,low=-11,high=-3.6,steep=1.2,road=6,far=130,shadow=False,bed="Bed::Kelp"))
S='''    // Ground pictures: 0 lawn, 1 meadow, 2 dry meadow, 3 moss, 4 bare earth, 5 needles, 6 leaves, 7 gravel, 8 sand, 9 fine sand, 10 and 11 rock, 12 snow; mine: 16 blue ice, 17 floor of the heath, 18 mud flat, 19 scree, 20 red moss of the tundra, 21 deep moss.
    {.biome=Biome::Giants,.floor=5,.patch=21,.patches=.55,.shade=5,.wet=3,.earth=21,.rock=10,.rock2=11,.grass={.66f,.88f,.60f},.dirt={.92f,.84f,.76f},.wild=.45,.snow=420.},
    {.biome=Biome::Flowers,.floor=0,.patch=1,.patches=.35,.shade=0,.wet=3,.earth=4,.rock=10,.rock2=7,.grass={1.05f,1.02f,1.0f},.wild=.25,.snow=430.},
    {.biome=Biome::Heath,.floor=17,.patch=9,.patches=.14,.shade=5,.wet=3,.earth=9,.rock=10,.rock2=7,.sand=9,.grass={1.02f,.74f,1.20f},.wild=.4,.snow=460.},
    {.biome=Biome::Pine,.floor=5,.patch=3,.patches=.45,.shade=5,.wet=3,.earth=5,.rock=10,.rock2=19,.grass={.78f,.90f,.76f},.wild=.4,.snow=360.},
    {.biome=Biome::Snow,.floor=12,.patch=16,.patches=.50,.shade=12,.wet=7,.earth=7,.rock=10,.rock2=16,.sand=7,.grass={.80f,.86f,.80f},.dirt={.78f,.84f,.92f},.wild=.2,.snow=-10.},
    {.biome=Biome::Tundra,.floor=20,.patch=19,.patches=.30,.shade=20,.wet=3,.earth=7,.rock=10,.rock2=19,.sand=7,.grass={.96f,.86f,.72f},.wild=.35,.snow=640.},
    {.biome=Biome::Wood,.floor=6,.patch=5,.patches=.45,.shade=5,.wet=3,.earth=4,.rock=10,.rock2=11,.grass={.88f,1.0f,.80f},.dirt={.90f,.82f,.74f},.wild=.45,.snow=440.},
    {.biome=Biome::Meadow,.floor=1,.patch=0,.patches=.40,.shade=1,.wet=3,.earth=4,.rock=10,.rock2=11,.wild=.65,.snow=430.},
    {.biome=Biome::Steppe,.floor=2,.patch=4,.patches=.25,.shade=2,.wet=1,.earth=4,.rock=10,.rock2=7,.grass={1.60f,.97f,2.0f},.dirt={1.05f,.98f,.86f},.wild=.9,.snow=500.},
'''
def cell(k,v):
    if isinstance(v,bool): return "."+k+"="+("true" if v else "false")
    if k=="model": return '.model="%s"'%v
    if k=="bed": return ".bed="+v
    if k in("kin","turn"): return ".%s=%d"%(k,v)
    t="%g"%v; t=t if "." in t else t+"."; t=re.sub(r"^(-?)0\.(?=\d)",r"\1.",t); return ".%s=%s%s"%(k,t,"f" if k=="far" else "")
def table(name,sort,rows,order):
    o="constexpr %s %s[]={\n"%(sort,name)
    for b,note,rr in rows:
        o+="    // "+note+"\n"
        for r in rr: assert set(r)<=set(order),r; o+="    {.biome=Biome::%s,%s},\n"%(b,",".join(cell(k,r[k]) for k in order if k in r))
    return o+"};\n"
head="// What grows in the cold half (natuur-noord), biome by biome. As soon as a biome stands here, vorm's first rows for it are silent.\n// Included by IslandBiomes.cpp, inside namespace island::flora. The fields and their order: IslandBiomes.h. Written by Tools/natuur-noord/tabel.py: change the rows there.\n"
open("Source/Eiland/IslandBiomeNoord.inl","w").write(head+table("NoordPlants","Plant",P,PO)+table("NoordLows","Low",L,LO)+"constexpr Soil NoordSoils[]={\n"+S+"};\n")
a={r["model"] for _,_,rr in P for r in rr}; b={r["model"] for _,_,rr in L for r in rr}; print(len(a),"models in Plants (about 25 a biome at most):",*sorted(a)); print(len(b),"in Lows (about 14 a biome):",*sorted(b))
for b,_,rr in P: print("  %-8s %2d kinds: %s"%(b,len({r["model"] for r in rr})," ".join(r["model"].split("_",1)[1] for r in rr if r["model"].startswith("tr"))))
for b,_,rr in L: print("  low %-8s %2d"%(b,len({r["model"] for r in rr})),end="")
print()
