import manifold3d as m,trimesh,numpy as np
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
M,C=m.Manifold,m.CrossSection
W,D,T=96,62,3
b=M.cube([W,D,T])
def hole(x,y,d):
    return M.cylinder(T+2,d/2,d/2,96).translate([x,y,-1])
holes=[(15,45,17.7,'17.7'),(41,45,18.2,'18.2'),(11,17,7.9,'7.9'),(27,17,8.2,'8.2'),(43,17,7.0,'7.0'),(59,17,7.3,'7.3')]
def txt(s,x,y,h=4):
    tp=TextPath((0,0),s,size=h*1.35,prop=FontProperties(family='DejaVu Sans',weight='bold'))
    ps=[p[:-1] if np.allclose(p[0],p[-1]) else p for p in tp.to_polygons()]
    w=max(p[:,0].max() for p in ps)
    return M.extrude(C([p[::-1] for p in ps]),1).translate([x-w/2,y,T-.6])
for x,y,d,s in holes:
    b-=hole(x,y,d); b-=txt(s,x,y-d/2-6.2,3.5)
for x in(15,41): b-=M.cube([7,20,T+2]).translate([x-3.5,45,-1])
b-=txt('JACK',19,25); b-=txt('KNOB',51,25)
# screen window 26 x 14, center 75,45
b-=M.cube([26,14,T+2]).translate([62,38,-1]); b-=txt('SCREEN',75,54.5)
for y,s,l in[(8,1.9,'1.9'),(25,2.2,'2.2')]:
    blk=M.cube([20,8,10.01]).translate([74,y-4,T-.01])-M.cube([22,s,9]).translate([73,y-s/2,T+2])
    b+=blk; b-=txt(l,69.5,y-7 if y<10 and 0 else y-1.7,3.2)
g=b.to_mesh(); t=trimesh.Trimesh(g.vert_properties[:,:3],g.tri_verts); t.export('fit_test_tile.stl')
t=trimesh.load('fit_test_tile.stl');print(t.is_watertight,t.bounds.tolist(),t.body_count,round(t.volume/1000,1))
