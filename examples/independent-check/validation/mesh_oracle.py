"""Verification only: derive the shell, then sum oriented tetrahedra and face areas."""
import math

def shell(w,h,x,y,d):
    if min(w,h,x,y,d) <= 0 or x >= w or y >= h:
        raise ValueError("valid L section required")
    outline=[(0,0),(w,0),(w,y),(x,y),(x,h),(0,h)]
    pts=[(a,b,z) for z in (0,d) for a,b in outline]
    faces=[]
    for i in range(1,5):
        faces.extend([(0,i+1,i),(6,6+i,6+i+1)])
    for i in range(6):
        j=(i+1)%6
        faces.extend([(i,j,j+6),(i,j+6,i+6)])
    return pts, faces

def measure(w,h,x,y,d):
    pts,faces=shell(w,h,x,y,d)
    triangles=[];tetrahedra=[]
    for i,j,k in faces:
        a,b,c=pts[i],pts[j],pts[k]
        u=[b[m]-a[m] for m in range(3)];v=[c[m]-a[m] for m in range(3)]
        normal=[u[(m+1)%3]*v[(m+2)%3]-u[(m+2)%3]*v[(m+1)%3] for m in range(3)]
        triangles.append(math.hypot(*normal)/2)
        tetrahedra.append(sum(a[m]*normal[m] for m in range(3))/6)
    return [math.fsum(triangles),math.fsum(tetrahedra)]
