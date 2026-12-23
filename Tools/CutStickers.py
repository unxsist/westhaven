"""Cut the drawn symbols loose from their flat magenta ground: one PNG with a clean edge for each.
Reads Art/Interface/sheets/s1.png .. (four across, three down), writes Art/Interface/sticker/<Name>.png.
Needs Pillow and numpy. Run Tools/BuildIcons.py afterwards. The names below are the names in the code (Dash::Play::<Name>).
"""
from pathlib import Path
from PIL import Image, ImageFilter
import numpy as np

root=Path(__file__).resolve().parents[1]
sheets,output=root/'Art/Interface/sheets',root/'Art/Interface/sticker'
Names={
 's1':'Star Car Plane Heli Boat Rocket Chute Garage Train Helmet Flag Trophy',
 's2':'House Towers Mountain Palm Ferris Lighthouse Castle Diving Dolphin Chest Siren Pin',
 's3':'Chart Shirt Gift Lens Speech Lock Gear Coin Pizza Ball Brush Shield',
 's4':'Hoop Pins Drop Flame Boom Fireworks Rainbow Smile Bolt Tyre Hook Horn',
 's5':'Sun Cloud Rain Storm Mist Moon Snow Tree Dawn Noon Dusk Night',
 's6':'Stadium Volcano Pirate Tractor Falls Crane Dino Coaster Beach Kart Rig Saloon',
 's7':'Walk Sprint Jump Wave Swimmer Diver StepIn StepOut Glide Look Drive Hug',
 's8':'Hand Palmed Go Leave Again Music Loud Mic Slow Quick Rat Bend',
 's9':'Gas Brake Land Height Wheel Anchor Pot Crown Collar Toys Digger Photo',
 's10':'Trousers Shoes Hair Skin Cap Bone Snowman Sleigh Dodgem Booth Egg Swan'}

def grow(mask,n):
    return np.asarray(Image.fromarray((mask*255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2*n+1)))>127
def lumps(mask,step=3):
    "The separate drawings of a sheet: a number for every one, worked out on a coarse copy."
    H,W=mask.shape; h,w=H//step+1,W//step+1
    full=np.zeros((h*step,w*step),bool); full[:H,:W]=mask
    small=full.reshape(h,step,w,step).any(axis=(1,3))
    number=np.zeros((h,w),int); found=[]
    for y0,x0 in zip(*np.nonzero(small)):
        if number[y0,x0]: continue
        n=len(found)+1; number[y0,x0]=n; todo=[(y0,x0)]; seen=[]
        while todo:
            y,x=todo.pop(); seen.append((y,x))
            for v in range(max(0,y-1),min(h,y+2)):
                for u in range(max(0,x-1),min(w,x+2)):
                    if small[v,u] and not number[v,u]: number[v,u]=n; todo.append((v,u))
        found.append((np.mean([q[0] for q in seen])/h,np.mean([q[1] for q in seen])/w,len(seen)))
    return np.repeat(np.repeat(number,step,0),step,1)[:H,:W],found

def key(im):
    "Colour without the ground in it, and how much of the ground it hides."
    p=np.asarray(im.convert('RGB')).astype(np.float32)
    corner=np.median(p[:6,:6].reshape(-1,3),axis=0)
    tint=np.minimum(p[...,0],p[...,2])-p[...,1]
    full=min(corner[0],corner[2])-corner[1]
    ground=tint>full*.86
    near=grow(ground,4)
    a=np.clip((full-tint)/(full+14.),0,1)
    a=np.where(near,a,1.); a=np.where(ground,0.,a)
    a=np.clip((a-.06)/.88,0,1)
    colour=(p-(1-a[...,None])*corner)/np.maximum(a[...,None],.2)
    # What is left of the pink in the edge goes; the drawing itself has none there.
    spill=np.clip(np.minimum(colour[...,0],colour[...,2])-colour[...,1]-6,0,None)*(near & (a<1))
    colour[...,0]-=spill; colour[...,2]-=spill
    return np.clip(colour,0,255),a

def main():
    output.mkdir(parents=True,exist_ok=True); count=0
    for sheet,names in Names.items():
        colour,a=key(Image.open(sheets/(sheet+'.png')))
        H,W=a.shape
        # Loose parts (spray, rays) go with the cell their middle lies in.
        lump,found=lumps(a>.05)
        for i,name in enumerate(names.split()):
            cx,cy=i%4,i//4
            mine=[k+1 for k,(y,x,size) in enumerate(found) if int(x*4)==cx and int(y*3)==cy and size>5]
            alpha=np.where(np.isin(lump,mine),a,0.)
            im=Image.fromarray(np.dstack([colour,alpha*255]).round().astype(np.uint8),'RGBA')
            box=im.getchannel('A').point(lambda v:255*(v>6)).getbbox()
            im.crop(box).save(output/(name+'.png')); count+=1
            if name=='Pot':
                # The paint by itself, in grey, so that the game can give it any colour.
                pot=np.asarray(im.crop(box)).astype(np.float32); r,g,b,al=[pot[...,k] for k in range(4)]
                green=np.clip((g-np.maximum(r,b)-26)/60.,0,1)
                # And a wide band of it round the tin, so that the colour shows from afar.
                h,w=al.shape; yy,xx=np.mgrid[0:h,0:w].astype(np.float32); u=np.clip((xx/w-.5)/.47,-1,1); sag=np.sqrt(1-u*u)*h*.075
                body=np.clip((np.minimum(yy-sag-h*.46,h*.80+sag-yy))/2.,0,1)*(al>.9)*(np.abs(xx/w-.5)<.445)
                tin=(r*.3+g*.4+b*.3); tone=np.clip(tin/235.,0,1); keep=green
                light=np.clip(g/ max(1.,np.percentile(g[green>.9],60))*.86,0,1)
                light=light*keep+(1-keep)*np.clip(.35+tone*.7,0,1); green=np.maximum(keep,body*(tin>60)); Image.fromarray(np.dstack([light*255]*3+[al*green]).round().astype(np.uint8),'RGBA').save(output/'Paint.png')
                grey=np.dstack([(r*.3+g*.4+b*.3)*.9]*3)
                pot[...,1]=np.minimum(g,np.maximum(r,b)); rgb=pot[...,:3]*(1-keep[...,None])+grey*keep[...,None]
                Image.fromarray(np.dstack([rgb,al]).round().astype(np.uint8),'RGBA').save(output/'Pot.png')
    print(count,'stickers')

if __name__=='__main__': main()
