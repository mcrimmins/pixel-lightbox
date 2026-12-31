import manifold3d as m, numpy as np, trimesh, math
W=20; T=4.5; H=28; L=20; F=4; R=.8; PAD=6; CH=4
# profile (x from wall, y from plate): pad touches plate at y=0
prof=[(0,R),(L-PAD-R,R),(L-PAD,0),(L,0),(L,F+R-.8),(L-.8,F+R),(T+CH,F+R),(T,F+R+CH),(T,H),(0,H)]
body=m.Manifold.extrude(m.CrossSection([prof]),W)
D=3.6; HD=6.8; cd=(HD-D)/2/math.tan(math.radians(41))
def tool(y):
    c=m.Manifold.cylinder(T+2,D/2,D/2,48).translate([0,0,-1])
    k=m.Manifold.cylinder(cd,D/2,HD/2,48).translate([0,0,T-cd])
    k2=m.Manifold.cylinder(1,HD/2,HD/2,48).translate([0,0,T])
    # cylinder axis z -> x
    return [q.rotate([0,90,0]).translate([0,y,W/2]) for q in(c,k,k2)]
a,b=tool(13),tool(22)
for p,q in zip(a,b): body-=m.Manifold.batch_hull([p,q])
def save(M,f):
    g=M.to_mesh(); t=trimesh.Trimesh(g.vert_properties[:,:3],g.tri_verts); t.export(f)
    t=trimesh.load(f); print(f,t.is_watertight,t.bounds.tolist(),round(t.volume/1000,2),'cm3',t.body_count,'body')
save(body,'plate_clip.stl')
save(m.Manifold.batch_boolean([body.translate([i*28,j*36,0]) for i in(0,1) for j in(0,1)],m.OpType.Add),'plate_clip_x4.stl')
