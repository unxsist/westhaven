"""Original road, marine and air traffic, in metres. Run headless in Blender."""
import sys
from pathlib import Path
from math import sin,cos,pi,sqrt
sys.path.insert(0,str(Path(__file__).parent))
from BuildVehicles import start,style,cube,tube,loft,export,ellipse,foil
import bpy

def ball(pos,size,mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=10,location=pos)
    obj=bpy.context.object
    obj.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    return style(obj,mat,0,True)

def panel(x,w,lo,hi,rake=.08):
    # Octagonal cross sections with a lightly crowned roof
    return [(x,y,z) for y,z in [(-w+.07,lo),(-w,lo+.09),(-w,hi-.10),(-w+rake,hi-.015),
            (0.,hi), (w-rake,hi-.015),(w,hi-.10),(w,lo+.09),(w-.07,lo)]]

def car(van):
    start()
    l=2.79 if van else 2.37
    w=1.03 if van else .963
    top=2.39 if van else 1.77
    belt=1.29 if van else 1.17
    axle=1.79 if van else 1.49
    # Cut the sill at each axle. The wheel arches follow the tyre, including
    # the lip above each sidewall, so the rims can turn independently in UE.
    sections=[(-l,.33),(-l+.14,.26)]
    for x in (-axle,axle):
        sections.append((x-.46,.235))
        for i in range(13):
            t=pi*i/12
            sections.append((x-.417*cos(t),.353+.431*sin(t)))
        sections.append((x+.46,.235))
    sections.extend([(l-.12,.27),(l,.35)])
    def hood(x):
        return belt-.18*max(0.,(x-.87)/(l-.87))-.089*max(0.,(-x-l+.32)/.32)
    loft([panel(x,w-.079*max(0.,(abs(x)-l+.24)/.24),b,hood(x)) for x,b in sections],"Auto",.013,False)
    if van:
        loft([panel(x,y,belt-.19,z) for x,y,z in [
            (-l+.02,.979,top-.12),(-l+.1,1.016,top),(-.28,1.016,top),(.6,.978,top-.06),
            (.89,.949,top-.15),(1.96,.944,1.38),(2.12,.933,1.25)]],"Auto",.026,False)
        cube((1.42,0,1.808),(.046,1.788,1.34),"Glass",.026,(0,.926,0))
        cube((-.922,0,top+.015),(3.36,1.67,.053),"Pearl",.023)
        for k in (-1,1):
            cube((-l+.013,k*.431,1.38),(.066,.838,1.8),"Auto",.033)
            cube((-l-.032,k*.431,1.71),(.043,.756,.69),"Glass",.026)
            cube((-l-.052,k*.858,1.19),(.075,.134,.939),"Rear",.031)
            cube((-l-.06,k*.858,1.43),(.069,.14,.196),"Lens")
            cube((-l-.08,k*.203,1.11),(.04,.18,.04),"Trim")
            cube((-.98,k*1.013,1.768),(3.29,.032,.87),"Pearl",.015)
            cube((-.98,k*1.036,1.562),(3.2,.024,.137),"Accent",.008)
            for x in (-1.88,-1.47,-1.06):
                cube((x,k*1.042,1.94),(.183,.034,.382),"Auto",.01,(0,.4,0))
            cube((.98,k*.997,1.704),(.628,.042,.753),"Glass",.032)
            loft([[(x,k*y,z0),(x,k*(y+.047),z0),(x,k*(y+.047),z1),(x,k*y,z1)]
                for x,y,z0,z1 in [(1.26,.981,1.292,1.97),(1.86,.952,1.274,1.431)]],"Glass",.014)
    else:
        loft([panel(x,width,1.09,h,.115) for x,width,h in [
            (-2.23,.81,1.235),(-1.86,.867,1.635),(-1.56,.866,1.75),(-.14,.873,1.77),
            (.512,.867,1.70),(1.318,.865,1.245),(1.45,.84,1.206)]],"Glass",.035,False)
        cube((-.568,0,1.753),(2.3,1.57,.097),"Auto",.048,(0,.013,0))
        cube((-1.77,0,1.747),(.336,1.74,.073),"Trim",.022)
        cube((1.79,0,1.087),(1.06,1.63,.085),"Auto",.039,(0,.132,0))
        for k in (-1,1):
            for x in (-1.58,-.66,.25):
                cube((x,k*.869,1.435),(.084,.045,.58),"Trim",.022,(0,.12,0))
            tube((.47,.816*k,1.682),(1.31,.896*k,1.149),.048,"Auto")
            tube((-1.73,.814*k,1.703),(-2.234,.867*k,1.164),.072,"Auto")
            tube((-1.528,.689*k,1.847),(.327,.69*k,1.84),.038,"Alloy")
            for x in (-1.46,.27):
                cube((x,k*.693,1.798),(.16,.072,.118),"Trim")
            tube((-2.,k*.92,1.132),(1.453,k*.935,1.124),.024,"Alloy")
            cube((-l-.013,k*.64,1.007),(.08,.516,.117),"Rear",.036)
            cube((-l-.037,k*.665,1.016),(.064,.41,.035),"Rear",.014)
            cube((-l-.019,k*.33,.424),(.095,.239,.103),"Alloy",.035)
    for k in (-1,1):
        for a in (-axle,axle):
            for j in range(12):
                def edge(q):
                    return (a+.422*cos(q*pi/12),k*w,.306+.468*sin(q*pi/12))
                tube(edge(j),edge(j+1),.027,"Trim")
        cube((0,k*w,.299),(axle*2-.818,.049,.119),"Trim")
        cube((0,k*w,.874),(axle*2-.833,.029,.045),"Accent")
        for door in (-.632,.45):
            cube((door,k*(w+.021),1.032),(.177,.035,.038),"Alloy")
        tube((1.01,k*.9,1.226),(.942,k*(w+.143),1.32),.036,"Trim")
        ball((.94,k*(w+.125),1.334),(.19,.264,.155),"Auto")
        cube((l+.01,k*.681,hood(l)-.122),(.075,.506,.182),"Glass",.044)
        cube((l+.055,k*.686,hood(l)-.067),(.047,.415,.04),"Lens")
        cube((l-.23,k*(w-.019),.883),(.309,.048,.057),"Amber")
    cube((l+.005,0,.732),(.057,.816,.374),"Trim",.021)
    for z in (.62,.697,.771,.85):cube((l+.04,0,z),(.029,.81,.019),"Alloy",.006)
    cube((l+.018,0,.44),(.064,1.68,.141),"Trim",.04)
    cube((-l,0,.383),(.085,1.83,.148),"Trim",.044)
    for k in (-1,1):
        cube((k*(l+.077),0,.558 if k>0 else .707),(.044,.499,.124),"Plate")
    export("SM_Courier" if van else "SM_Uplander")

def bus():
    start()
    cube((0,0,1.921),(9.42,2.52,2.838),"Auto",.225)
    cube((0,0,.552),(9.27,2.32,.527),"Trim",.089)
    cube((-.29,0,3.396),(6.12,2.21,.223),"Pearl",.084)
    for k in (-1,1):
        cube((k*4.674,0,2.057),(.099,2.381,1.956),"Glass",.047)
        cube((k*4.733,0,2.761),(.044,1.816,.356),"Trim")
        for dx in (-.663,-.5,-.32,-.16,.071,.202,.29,.45,.6):
            cube((k*4.761,dx,2.757),(.031,.077,.095),"Amber")
        cube((k*4.694,0,.583),(.097,2.153,.219),"Trim",.04)
        cube((k*4.75,0,.728),(.041,.492,.122),"Plate")
        for side in (-1,1):
            cube((k*4.695,side*.898,.909),(.118,.405,.155),"Rear" if k<0 else "Lens",.04)
        for i in range(8):
            x=-3.826+i*1.092
            cube((x,k*1.253,2.134),(1.077,.066,1.508),"Glass",.03)
            cube((x,k*1.296,2.47),(1.021,.025,.032),"Alloy",.009)
        for i in (-2.67,2.74):
            tube((i,1.15*k,.466),(i,1.271*k,.466),.509,"Trim")
        for x in (-.96,3.88):
            cube((x,k*1.298,1.701),(.908,.034,2.321),"Trim")
            for s in (-1,1):cube((x+s*.21,k*1.327,1.857),(.349,.031,1.916),"Glass")
        cube((.017,k*1.269,3.066),(8.91,.083,.162),"Pearl")
        cube((-2.792,k*1.287,1.223),(3.21,.052,.161),"Accent")
        tube((4.349,k*1.22,2.7),(4.769,k*1.458,2.517),.038,"Trim")
        cube((4.77,k*1.451,2.286),(.162,.16,.51),"Trim",.051)
    for z in (1.3,1.43,1.56,1.69,1.82):cube((-4.746,0,z),(.051,1.95,.069),"Trim")
    export("SM_Bus")

def wheel():
    start()
    tube((0,-.116,0),(0,.121,0),.358,"Tire")
    tube((0,-.127,0),(0,.127,0),.235,"Alloy")
    for d in (-1,1):
        tube((0,d*.12,0),(0,d*.135,0),.209,"Trim")
        for j in range(5):
            angle=2*pi*j/5
            cube((.106*sin(angle),d*.146,.106*cos(angle)),(.054,.026,.214),"Alloy",.008,(0,angle,0))
        tube((0,d*.134,0),(0,d*.166,0),.064,"Alloy")
    export("SM_RoadWheel")

def cruiser(ferry):
    start()
    if ferry:
        hull=[(-15,3.85,-1,1.9),(-9,4.234,-1.34,1.96),(9,4.234,-1.3,2.01),(13,3.22,-.43,2.318),(16,.21,.9,2.941)]
    else:
        hull=[(-7.93,1.759,-.446,.762),(-6.34,2.228,-.78,1.23),(-3.31,2.311,-.85,1.363),
              (3.4,2.144,-.63,1.932),(6.35,1.58,.11,2.12),(8.98,.034,1.69,2.37)]
    def shape(x,w,b,top):
        return [(x,0,b),(x,-w*.82,b+.367),(x,-w,top),(x,-w*.91,top+.063),
                (x,w*.91,top+.063),(x,w,top),(x,w*.82,b+.367)]
    loft([shape(*h) for h in hull],"Auto",.073,False)
    for side in (-1,1):
        for i,(x,w,_,z) in enumerate(hull[:-1]):
            x1,w1,_,z1=hull[i+1]
            for rise,r,mat in [(0,.083,"Pearl"),(.557,.032,"Alloy"),(-.32,.041,"Amber")]:
                tube((x,side*w,z+rise),(x1,side*w1,z1+rise),r,mat)
            for j in range(4):
                t=j*.25
                a=(x+(x1-x)*t,side*(w+(w1-w)*t),z+(z1-z)*t)
                tube(a,(a[0],a[1],a[2]+.557),.021,"Alloy")
        for j in range(4):
            ball((j*1.01-2.03,side*2.235,.966),(.7,.117,.258),"Glass")
    if ferry:
        cube((-1.,0,3.32),(22.55,7.88,2.59),"Pearl",.379)
        cube((-1.6,0,4.79),(23.81,8.26,.351),"Auto",.15)
        cube((3.76,0,5.91),(9.266,6.16,2.23),"Pearl",.31)
        cube((4.13,0,6.959),(8.925,6.461,.242),"Auto",.111)
        cube((8.39,0,6.154),(.53,5.907,1.043),"Glass",.17,(0,.145,0))
        for k in (-1,1):
            for j in range(15):
                cube((-10.841+1.398*j,k*3.928,3.6),(1.248,.135,1.244),"Glass",.063)
            for j in range(7):
                cube((.459+j*1.14,k*3.09,6.105),(.954,.117,.968),"Glass",.034)
            for j in range(15):
                x=-12.3+j*1.396
                tube((x,3.863*k,4.86),(x,3.863*k,5.76),.041,"Alloy")
            for rise in (5.323,5.76):tube((-12.31,3.863*k,rise),(7.5,3.863*k,rise),.046,"Pearl")
            cube((-6.92,k*1.887,6.43),(2.411,1.027,3.45),"Auto",.193,(0,-.19,0))
            cube((-7.173,k*1.887,7.692),(2.483,1.109,.563),"Trim",.154,(0,-.19,0))
        tube((4.,0,6.97),(4.,0,11.3),.124,"Alloy")
        tube((4.,-2.,9.26),(4.,2.,9.26),.146,"Pearl")
        cube((4.,0,8.136),(1.239,.901,.894),"Pearl",.184)
    else:
        cube((-1.,0,1.4),(11.,3.945,.457),"Pearl",.137)
        loft([panel(x,w,b,t,.219) for x,w,b,t in [(-4.2,1.87,1.49,2.776),(-3.301,1.929,1.486,3.26),
            (1.02,1.84,1.733,3.253),(3.531,1.691,1.751,2.127)]],"Glass",.078,False)
        cube((-1.579,0,3.247),(6.622,3.922,.238),"Pearl",.108)
        for side in (-1,1):
            for x in (-3.937,.054):tube((x,side*1.82,1.53),(x-.412,side*1.826,3.243),.106,"Pearl")
            tube((-1.,side*1.148,3.365),(-1.6,side*.992,4.55),.14,"Pearl")
            ball((-5.49,side*1.416,1.901),(1.37,.641,.672),"Saddle")
        cube((-1.62,0,4.58),(2.214,2.631,.202),"Pearl",.091)
        ball((-1.369,0,4.987),(.772,.791,.836),"Pearl")
        tube((-.799,0.,4.51),(-1.02,0.,6.34),.043,"Alloy")
        cube((-7.212,0,1.167),(1.51,3.491,.073),"Saddle",.034)
    export("SM_SoundFerry" if ferry else "SM_Sundancer")


def sail():
    start()
    hull=[(-5.788,1.116,-.225,.667),(-3.221,1.901,-.661,.735),(.31,1.892,-.706,.757),(3.,1.424,-.42,.854),(6.314,.072,.428,1.067)]
    loft([[(x,0,b),(x,-w*.86,b+.32),(x,-w,z),(x,w,z),(x,w*.86,b+.32)] for x,w,b,z in hull],"Pearl",.043,False)
    for k in (-1,1):
        for j,(x,w,b,z) in enumerate(hull[:-1]):
            u,v,_,h=hull[j+1]
            tube((x,k*w,z-.126),(u,k*v,h-.126),.071,"Auto")
            tube((x,k*w,z+.443),(u,k*v,h+.443),.021,"Alloy")
            tube((x,k*w,z),(x,k*w,z+.443),.021,"Alloy")
        tube((.54,0,14.55),(.39,1.73*k,.78),.018,"Alloy")
    cube((-.222,0,1.069),(4.838,2.52,.826),"Glass",.337)
    cube((-.317,0,1.419),(4.917,2.614,.223),"Pearl",.102)
    tube((.54,0,.7),(.54,0,16.368),.098,"Pearl")
    tube((.54,0,2.2),(-5.27,0,2.342),.072,"Alloy")
    for front in (False,True):
        for k in range(10):
            rings=[]
            for j in range(3):
                t=(k+j*.5)/10.
                points=[]
                for l in range(13):
                    u=l/12.
                    if front:
                        x=5.875-(4.967*t)-5.473*(1-t)*u
                        height=1.51+t*11.543+.741*u*(1-t)
                    else:
                        x=.435-u*(5.638*(1.-t)+.303)
                        height=2.273+13.771*t+.144*u
                    y=(.751+.112*u)*sin(pi*u)*(1.-t)+.298*u*(1.-t)
                    points.append((x,y,height))
                rings.append(points+[(x,y-.031,z) for x,y,z in reversed(points)])
            loft(rings,"Auto" if k in ((1,2,7,8) if front else (1,5,6,9)) else "Pearl",0,True)
    tube((.54,0,16.12),(-5.617,0,.811),.019,"Alloy")
    tube((.54,0,16.12),(6.173,0,1.126),.019,"Alloy")
    export("SM_Sloop")

def jet():
    start()
    profile=[(-17.86,1.92,.133),(-15.101,1.27,.742),(-10.22,.42,1.482),(-6.48,.21,1.758),
            (10.13,.21,1.758),(12.641,.224,1.611),(14.31,.172,1.278),(15.768,-.09,.886),(16.409,-.149,.453),(16.792,-.164,.137)]
    loft([ellipse(x,z,r,r) for x,z,r in profile],"Pearl")
    loft([foil(x,0,z,c,t,True) for x,z,c,t in [(-12.844,1.227,7.835,.324),(-13.748,3.472,4.92,.268),(-16.76,8.85,1.861,.162)]],"Auto")
    for side in (-1,1):
        loft([foil(x,side*y,z,c,t) for x,y,z,c,t in [(1.37,1.038,-.739,6.913,.473),(-.273,6.,-.427,4.384,.242),(-5.64,16.63,.65,1.455,.132)]],"Alloy")
        loft([foil(x,side*y,z,c,t) for x,y,z,c,t in [(-5.64,16.63,.65,1.455,.129),(-6.39,17.432,2.949,.764,.053)]],"Auto")
        loft([foil(x,side*y,z,c,t) for x,y,z,c,t in [(-13.376,.428,1.346,4.126,.223),(-16.013,6.728,2.57,1.487,.105)]],"Alloy")
        cyl=5.175*side
        cube((1.987,cyl,-1.11),(2.652,.312,1.46),"Alloy",.121,(0,-.224,0))
        tube((.073,cyl,-2.116),(3.733,cyl,-2.116),1.187,"Auto")
        tube((3.592,cyl,-2.116),(3.889,cyl,-2.116),1.2,"Alloy")
        tube((3.867,cyl,-2.116),(3.924,cyl,-2.116),1.04,"Trim")
        tube((-.969,cyl,-2.116),(.124,cyl,-2.116),.778,"Trim")
        for j in range(31):
            x=-8.296+j*.663
            ball((x,side*1.719,.594),(.294,.184,.396),"Glass")
        tube((-8.411,side*1.703,-.21),(11.834,side*1.678,-.21),.132,"Auto")
        cube((14.274,side*.717,1.025),(1.074,1.272,.369),"Glass",.158,(.44*side,.426,.116*side))
    export("SM_Skybus")

def balloon():
    start()
    def gore(t,k,inside):
        # Fabric gores pinched between load tapes, tapering to the burner.
        angle=2*pi*k/20.
        r=(.94+6.48*(sin(t*pi)**.773)*(.477+.921*t))*(.987+.024*sin(pi*k)**2)-inside
        return (r*cos(angle),r*sin(angle),4.873+t*19.1)
    for i in range(20):
        for j in range(10):
            rings=[]
            for s in range(3):
                rings.append([gore((j+s*.5)/10.,i+k/4.,0.) for k in range(5)]+
                             [gore((j+s*.5)/10.,i+k/4.,.043) for k in range(4,-1,-1)])
            loft(rings,"Pearl" if (j==3 or j==7 or (i%2 and j in (2,6))) else ("Auto" if i%2==0 else "Accent"))
    tube((0.,0.,23.89),(0.,0.,23.985),1.02,"Auto")
    cube((0,0,.645),(2.227,1.692,1.326),"Saddle",.116)
    cube((0,0,1.297),(2.247,1.73,.178),"Trim",.071)
    for k in (-1,1):
        for l in (-1,1): tube((k*1.03,l*.772,1.296),(k*.698,l*.691,4.972),.043,"Trim")
    tube((0,0,3.411),(0,0,3.897),.47,"Alloy")
    export("SM_Aerostat")

if __name__=="__main__":
    car(False)
    car(True)
    bus()
    wheel()
    cruiser(False)
    cruiser(True)
    sail()
    jet()
    balloon()

