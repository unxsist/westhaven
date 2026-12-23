"""Write Source/Eiland/IslandFolk.inl from Art/Life.json: which rows of its animation texture each
figure plays for standing, walking, hurrying and its own pastime (talking, grazing, waving...); a beast also for lying (a duck: swimming, dabbling).

usage: Folk.py [folder with the figures' .json files]
With a folder it first collects the clips of the chosen figures into Art/Life.json.
"""
from pathlib import Path
import json,sys

root=Path(__file__).resolve().parents[1]
store=root/'Art/Life.json'
# The sets, in the order of the enum in IslandGame.h.
Sets={
    'Town':['person_2015_man_a','person_2015_man_b','person_2015_man_c','person_2015_man_d','person_2015_woman_a','person_2015_woman_b','person_2015_woman_c','person_2015_woman_d',
            'person_2045_man_a','person_2045_man_b','person_2045_man_c','person_2045_woman_a','person_2045_woman_b','person_2045_woman_c','person_2045_woman_d','person_2045_woman_p'],
    'Kids':['person_2015_boy_a','person_2015_girl_a','person_2045_boy_a','person_2045_girl_a','person_child_a','person_child_b'],
    'West':['person_1870_man_a','person_1870_man_b','person_1870_man_c','person_1870_man_d','person_1870_woman_a','person_1870_woman_b','person_1870_woman_c','person_1870_woman_d','person_1870_boy_a','person_1870_girl_a'],
    'Travel':['person_2015_traveller_f_a','person_2015_traveller_m_a','person_2045_traveller_f_a','person_2045_traveller_m_a'],
    'Seated':['person_2015_seated_f_a','person_2015_seated_m_a','person_2045_seated_f_a','person_2045_seated_m_a'],
    'Crew':['person_2045_labourer_a','person_1992_labourer_a','person_2045_porter_a'],
    'Guard':['person_2045_guard_a'],'Station':['person_2045_stationmaster_a'],'Farmer':['person_2045_farmhand_a','person_farmhand_a'],
    'Angler':['person_2045_angler_a'],
    'Cow':['farm_cow_bont','farm_cow_rood','farm_cow_vlek'],'LyingCow':['farm_cow_bont','farm_cow_rood','farm_cow_vlek'],
    'Sheep':['farm_sheep_wit','farm_sheep_zwartkop','farm_sheep_bruin'],'LyingSheep':['farm_sheep_wit','farm_sheep_zwartkop','farm_sheep_bruin'],
    'Horse':['farm_horse_vos','farm_horse_bruin','farm_horse_schimmel'],'Dog':['animal_dog_a'],'Duck':['farm_duck_man','farm_duck_vrouw'],'Hen':['farm_hen_bruin','farm_hen_wit','farm_hen_haan'],
    'Washing':['prop_life_washing_a'],
}
if len(sys.argv)>1:
    out={}
    for names in Sets.values():
        for name in (n for n in names if not n.startswith('farm_')):
            j=json.load(open(Path(sys.argv[1])/(name+'.json')))
            out[name]={'about':j.get('about',''),'fps':j['vat']['fps'],
                       'clips':[{k:c.get(k) for k in ('name','row','frames','loop','speed_mps')} for c in j['vat']['clips']]}
    store.write_text(json.dumps(out,indent=1)+'\n')
life=json.loads(store.read_text())
for f in sorted((root/'Art/Farm').glob('farm_*.json')):            # the beasts carry their clips in a file of their own (Tools/farm)
    j=json.loads(f.read_text()); life[j['id']]={'fps':j['fps'],'clips':j['clips']}

def clip(entry,*names):
    for name in names:
        for c in entry['clips']:
            if c['name'].startswith(name): return c
    return entry['clips'][0]
def cell(c): return '{%d,%d,%.3ff}'%(c['row'],c['frames'],c.get('speed_mps') or 0.)
lines=['// Made by Tools/Folk.py from Art/Life.json. Do not edit by hand.',
       '// Figure, standing, walking, in a hurry, its own pastime (and lying; a duck: swimming, dabbling): {first row, frames, metres a second}.',
       'static const FCast Casting[]={']
where=[]; n=0
for key,names in Sets.items():
    if (same:=[w for w in where if Sets[w[0]]==names]): where.append((key,same[0][1],len(names))); continue      # who lies down is the same beast
    where.append((key,n,len(names)))
    for name in names:
        e=life[name]
        assert e['fps']==30,name
        idle=clip(e,'idle','graze','swim','lie','sit','work'); walk=clip(e,'walk','waddle','push','swim','idle','graze'); fast=clip(e,'run','trot','walk','waddle','push')
        act=clip(e,'talk','wave','work','graze','nibble','dabble','peck','sit','lie','wind')
        more=''.join(','+cell(clip(e,k)) for k in (('swim','dabble') if 'duck' in name else ('lie',))) if name.startswith('farm_') and any(c['name'] in ('lie','swim') for c in e['clips']) else ''
        lines.append('    {TEXT("%s%s"),%s,%s,%s,%s%s},'%('farm/' if name.startswith('farm_') else 'life/' if name[0]!='w' else '',name,cell(idle),cell(walk),cell(fast),cell(act),more))
        n+=1
lines.append('};')
lines.append('struct FCastSet { int First,Count; };')
lines.append('static const FCastSet CastSets[]={%s};'%','.join('{%d,%d}'%(a,b) for _,a,b in where))
(root/'Source/Eiland/IslandFolk.inl').write_text('\n'.join(lines)+'\n')
print(n,'figures in',len(where),'sets:',', '.join(k for k,_,_ in where))
