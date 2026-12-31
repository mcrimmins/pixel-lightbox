# Built in "seen from outside" coords: x right, y up, z = into the box. Mirrored in x at the end.
import manifold3d as m,trimesh,math,sys
M=m.Manifold; Add=m.OpType.Add
SW,JK,KN,SLOT=18.2,8.2,7.0,2.1          # fit-tile sizes
S,T=183.5,3.0
CY=38.0; ZB=19.5; BT=1.6                # main board centre, height of its ESP32 face
BL,BW=89.14,52.08
KY=-16.0                                # connector board centre plane
def box(x0,x1,y0,y1,z0,z1): return M.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
def cyl(x,y,z0,z1,d,d2=None): return M.cylinder(z1-z0,d/2,(d2 or d)/2,72).translate([x,y,z0])
def slotx(x,y,L,h): return M.batch_hull([cyl(x-L/2+h/2,y,-1,T+1,h),cyl(x+L/2-h/2,y,-1,T+1,h)])
E=.02; add=[];sub=[]
h=S/2; r=2
add.append(M.batch_hull([cyl(a*(h-r),b*(h-r),0,T,2*r) for a in(1,-1) for b in(1,-1)]))
# magnets, matching corner_cleat (13,7)/(7,13) from the 185 mm walls
for a in(1,-1):
    for b in(1,-1):
        for p,q in((79.5,85.5),(85.5,79.5)): sub.append(cyl(a*p,b*q,T-2.1,T+1,6.25))
# stiffening ribs between the brackets, finger notches at the sides
for b in(1,-1):
    y=b*(h-4); add.append(box(-54 if b>0 else -49,54,y-1,y+1,T-E,T+5))
    for c in(1,-1): add.append(box(b*(h-4)-1,b*(h-4)+1,min(c*13,c*54),max(c*13,c*54),T-E,T+5))
    sub.append(cyl(b*h,0,-1,T+1,16))
# vents: a few long 6 mm slots
VH=6.0; V=[]
for q in(1,-1):
    V+= [(q*28,y,46,0) for y in(82,73)]+[(q*25,y,42,0) for y in(-82,-73)]+[(q*26,-27,44,0)]
    V+= [(q*x,42.5,24,1) for x in(65,77)]
V+= [(-9.5,y,36,0) for y in(30,41,52)]
for x,y,L,v in V:
    d=(L-VH)/2; a_=(0,d) if v else (d,0)
    sub.append(M.batch_hull([cyl(x+a_[0],y+a_[1],-1,T+1,VH),cyl(x-a_[0],y-a_[1],-1,T+1,VH)]))
print('vents',len(V),'open mm2',round(sum(L*VH-(1-math.pi/4)*VH**2 for _,_,L,_ in V)))
# controls
sub+= [cyl(-55,-50,-1,T+1,SW),cyl(0,-60,-1,T+1,JK),cyl(66,0,-1,T+1,KN)]
sub.append(box(-55-2.75,-55+2.75,-95,-50,-1,T+1))   # wire slot for the pre-wired switch
# screen window, bevelled outward
wx,wy=29.9,CY+1.2
sub.append(M.batch_hull([box(wx-13,wx+13,wy-7,wy+7,T,T+1),box(wx-16.5,wx+16.5,wy-10.5,wy+10.5,-.5,0)]))
# main board: two side slots at the USB end
for s in(1,-1):
    y0,y1=sorted((CY+s*17,CY+s*28.4)); add.append(box(39,48.5,y0,y1,T-E,ZB+BT+.6+2.6))
    y0,y1=sorted((CY+s*16,CY+s*26.5)); sub.append(box(38,45.1,y0,y1,ZB,ZB+BT+.6))
    sub.append(box(38,40.4,y0,y1,ZB,ZB+20))
    y0,y1=sorted((CY+s*7,CY+s*14)); add.append(box(-45.5,-39.6,y0,y1,T-E,ZB))
add.append(cyl(-36.25,CY,T-E,ZB,10,5.8)); sub.append(cyl(-36.25,CY,ZB-13,ZB+1,2.4))
# connector board: end towers
for s in(1,-1):
    x0,x1=sorted((s*39.5,s*48.5)); add.append(box(x0,x1,KY-5,KY+5,T-E,37))
    x0,x1=sorted((s*39,s*45.0)); sub.append(box(x0,x1,KY-SLOT/2,KY+SLOT/2,T,40))
# cable-tie anchors
for x,y in((-28,-60),(28,-60),(-28,-38),(28,-38),(62,22)):
    add.append(box(x-3.5,x+3.5,y-5,y+5,T-E,T+5.5)); sub.append(box(x-5,x+5,y-2.6,y+2.6,T+.6,T+3))
# mic pocket: 14 mm round board sits on a ledge (solder bumps below), port outward
mx,my=-59,3
add.append(cyl(mx,my,T-E,T+4.5,18)); sub+= [cyl(mx,my,T+1.4,T+6,14.3),cyl(mx,my,T,T+2,12),cyl(mx,my,-.5,T+1,5,2.2)]
sub.append(box(mx-4,mx+4,my-10,my,T+2.2,T+6))
# light-sensor arm: plug pass-through and two screw bosses
LX,LY=-4,1
sub.append(box(LX-8.5,LX+8.5,LY-4,LY+4,-1,T+1))
for x in(-15,15): add.append(cyl(LX+x,LY,T-E,T+7,7)); sub.append(cyl(LX+x,LY,-1,T+5.8,2.4))
c=M.batch_boolean(add,Add)-M.batch_boolean(sub,Add)
# --- interference check with stand-ins
par={'main board':box(-BL/2,BL/2,CY-BW/2,CY+BW/2,ZB+.05,ZB+BT),
 'ESP32':box(-11,49,CY-15.8,CY+15.8,ZB-14.4,ZB-.1),
 'connector board':box(-BL/2,BL/2,KY-.8,KY+.8,T+.05,T+BW),
 'terminal':box(-46,-33,CY-31,CY-16.5,ZB-11,ZB-.1),
 'connector plugs':box(-37,37,KY+.8,KY+24,T+5,T+48),
 'main plugs':box(-37,37,CY-26,CY+26,ZB+BT+1,ZB+31),
 'switch body':cyl(-55,-50,T+.01,30,26),'jack':cyl(0,-60,T+.01,22,14),
 'knob board':box(53,80,-10,10,T+.01,20),'temp board':box(53,72,13,32,T+5.6,T+18)}
for a in(1,-1):
    for b in(1,-1):
        L=[(92.5,92.5),(92.5,58.5),(85.5,58.5),(85.5,66.5),(66.5,85.5),(58.5,85.5),(58.5,92.5)]
        q=[(a*x,b*y) for x,y in L]; q=q if a*b<0 else q[::-1]
        par[f'bracket{a}{b}']=M.extrude(m.CrossSection([q]),15).translate([0,0,T+.01])
par['switch collar']=cyl(-55,-50,T+.01,T+7,28)
n=[k for k in par]
for i,k in enumerate(n):
    v=(c^par[k]).volume(); 
    if v>.5: print('HIT cover /',k,round(v,1))
    for j in n[i+1:]:
        w=(par[k]^par[j]).volume()
        if w>.5: print('hit',k,'/',j,round(w,1))
print('bracket vol',par['bracket11'].volume())
def save(M_,f):
    g=M_.to_mesh(); t=trimesh.Trimesh(g.vert_properties[:,:3],g.tri_verts); t.export(f); t=trimesh.load(f)
    print(f,t.is_watertight,t.bounds.round(2).tolist(),t.body_count,round(t.volume/1000,1),'cm3')
save(c.mirror([1,0,0]),'back_cover.stl')

# ---- switch collar: slides over the wires, squeezed by a cable tie
col=cyl(0,0,0,7,25)-cyl(0,0,-1,8,17.7)-box(-2.75,2.75,0,20,-1,8)-(cyl(0,0,2,5.4,30)-cyl(0,0,1,6,22.6))
save(col,'switch_collar.stl')
# ---- light-sensor shelf: local x, y (0 = cable hole centre), w outward (w=0 on the bed)
a=[box(-21,21,-9.5,9.5,0,3.2),box(-11,11,0,24.5,0,3.2),box(-11,11,20,24.5,0,22)]
for q in(1,-1):
    x0,x1=sorted((q*8.2,q*11))
    pr=m.CrossSection([[(4.5,3),(4.5,9),(8,9),(20.2,21.5),(20.2,3)][::-1]])
    a.append(M.extrude(pr,x1-x0).transform([[0,0,1,x0],[1,0,0,0],[0,1,0,0]]))
shelf=M.batch_boolean(a,Add)-box(-8.5,8.5,-4,4,-1,5)-box(-8.45,8.45,22.1,30,2.4,19.4)-box(-7.5,7.5,18,23,3.2,9)
for x in(-15,15): shelf=shelf-cyl(x,0,-1,5,3.2)-cyl(x,0,1.6,3.3,3.2,6.6)
save(shelf,'light_sensor_shelf.stl')
out=shelf.mirror([0,0,1]).translate([LX,LY,0])
print('shelf/cover overlap',(out^c).volume(),'shelf/window',(out^box(wx-16.5,wx+16.5,wy-10.5,wy+10.5,-30,0)).volume())
for v in V:
    pass
