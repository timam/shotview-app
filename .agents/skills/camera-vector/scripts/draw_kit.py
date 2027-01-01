"""Helpers for drawing a real camera in photo pixels on the 202 x 153 canvas.

A drawing script calls setup() first, then builds three lists of (name, svg) rows, one per
line width (2, 1.1 and 0.7), and passes them to write(). write() prints the --place values
for a 1616 x 1224 render. P: path (absolute M L C Q H V Z only). C: circles. E: ellipse.
behind() and ring(): the same, cut where the lens covers them. behind() also drops a last
piece under 45 photo pixels that comes out past the lens. lens(): the approved generic lens.
"""
import re,sys,math
S=TX=TY=LX=LY=R=GAP=0
def setup(box,lens):
    '''box: camera x0,y0,x1,y1 in photo pixels; lens: centre x,y and rim radius.'''
    global S,TX,TY,LX,LY,R,GAP
    x0,y0,x1,y1=box;S=min(196/(x1-x0),147/(y1-y0));TX=101-(x0+x1)/2*S;TY=76.5-(y0+y1)/2*S
    LX,LY,R=lens;GAP=R+1.25/S
f=lambda x,y:(round(x*S+TX,1),round(y*S+TY,1))
def P(d):
    out=[]
    for c,a in re.findall(r'([MLCQZHV])([^MLCQZHV]*)',d):
        n=[float(v) for v in re.findall(r'-?[\d.]+',a)]
        if c=='H': out.append('H%g'%f(n[0],0)[0])
        elif c=='V': out.append('V%g'%f(0,n[0])[1])
        else: out.append(c+' '.join('%g %g'%f(n[i],n[i+1]) for i in range(0,len(n),2)))
    return '<path d="%s"/>'%' '.join(out)
def C(x,y,*rs): return ''.join('<circle cx="%g" cy="%g" r="%g"/>'%(*f(x,y),round(r*S,1)) for r in rs)
def E(x,y,a,b,t=0): X,Y=f(x,y);return '<ellipse cx="%g" cy="%g" rx="%g" ry="%g"%s/>'%(X,Y,round(a*S,1),round(b*S,1),' transform="rotate(%g %g %g)"'%(t,X,Y) if t else '')
out=lambda q:math.hypot(q[0]-LX,q[1]-LY)>=GAP
def at(b,t):
    while len(b)>1:b=[((1-t)*p[0]+t*q[0],(1-t)*p[1]+t*q[1]) for p,q in zip(b,b[1:])]
    return b[0]
def part(b,t0,t1):
    def left(b,t):
        l=[]
        while b:l.append(b[0]);b=[((1-t)*p[0]+t*q[0],(1-t)*p[1]+t*q[1]) for p,q in zip(b,b[1:])]
        return l
    b=left(b,t1);return left(b[::-1],1-t0/t1)[::-1] if t0 else b
def cross(g,a,b):  # t where g changes between inside and outside
    s=out(g(a))
    for _ in range(40):
        m=(a+b)/2
        if out(g(m))==s:a=m
        else:b=m
    return a
def behind(d):
    """The path with everything under the lens removed; curves stay curves."""
    res='';cur=None;last=None
    for c,a in re.findall(r'([MLCQHV])([^MLCQHV]*)',d):
        n=[float(v) for v in re.findall(r'-?[\d.]+',a)]
        if c=='M':cur=(n[0],n[1]);continue
        if c=='H':n=[n[0],cur[1]]
        if c=='V':n=[cur[0],n[0]]
        k={'C':3,'Q':2}.get(c,1);pts=list(zip(n[::2],n[1::2]))
        for i in range(0,len(pts),k):
            b=[cur]+pts[i:i+k];cur=b[-1];g=lambda t:at(b,t);N=60;t=0
            while t<N:
                if not out(g(t/N)):t+=1;continue
                e=t
                while e<N and out(g((e+1)/N)):e+=1
                t0=t/N if t==0 else cross(g,t/N,(t-1)/N);t1=1 if e==N else cross(g,e/N,(e+1)/N)
                q=part(b,t0,t1)
                if t0 and math.dist(q[0],q[-1])<45 and d.rstrip().endswith('%g %g'%q[-1]):t=e+1;continue  # stray tail past the lens
                if t0 or last!=q[0]:res+='M%f %f '%q[0]
                res+={1:'L',2:'Q',3:'C'}[k]+' '.join('%f %f'%v for v in q[1:])+' ';last=q[-1];t=e+1
    return P(res)
def ring(x,y,a,b):
    """An upright ellipse with everything under the lens removed."""
    g=lambda t:(x+a*math.cos(t),y+b*math.sin(t));N=360;o=[out(g(2*math.pi*i/N)) for i in range(N)]
    if all(o):return E(x,y,a,b) if a!=b else C(x,y,a)
    if not any(o):return ''
    i=next(i for i in range(N) if o[i] and not o[i-1]);n=0
    while o[(i+n)%N]:n+=1
    u=2*math.pi/N;p=f(*g(cross(g,i*u,(i-1)*u)));q=f(*g(cross(g,(i+n-1)*u,(i+n)*u)))
    return '<path d="M%g %gA%g %g 0 %d 1 %g %g"/>'%(*p,round(a*S,1),round(b*S,1),n>N/2,*q)
def arc(k,a0,a1):
    p=[(LX+k*R*math.cos(math.radians(a)),LY+k*R*math.sin(math.radians(a))) for a in(a0,a1)]
    return '<path d="M%g %gA%g %g 0 0 1 %g %g"/>'%(*f(*p[0]),round(k*R*S,1),round(k*R*S,1),*f(*p[1]))
def lens(glass=.68):
    main=[('lens',C(LX,LY,R,glass*R))]
    k=glass/.68
    fine=[('lens rim and glass elements',C(LX,LY,.89*R,.36*R*k,.18*R*k)),('glass reflections',arc(.555*k,188,262)+arc(.47*k,200,238)+arc(.555*k,28,62))]
    tiny=[('inner elements',C(LX,LY,.27*R*k)+arc(.105*k,185,265))]
    return main,fine,tiny
def write(path,main,fine,tiny):
    g=lambda w,rows:' <g stroke-width="%s">\n'%w+''.join('  <!-- %s -->\n  %s\n'%r for r in rows if r[1])+' </g>\n'
    open(path,'w').write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 202 153" fill="none" stroke="#111827" stroke-linecap="round" stroke-linejoin="round">\n'+g(2,main)+g(1.1,fine)+g(.7,tiny)+'</svg>\n')
    print(S*8,TX*8,TY*8)
