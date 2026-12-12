from xml.sax.saxutils import escape
RED='#d62828'; BRN='#a0541a'; BLK='#111111'; BLU='#1d5fd1'; GRN='#1b9a3a'; PUR='#7b2cbf'; ORG='#e07b00'
MARK={'red':RED,'brn':BRN,'blk':BLK,'blu':BLU,'grn':GRN,'pur':PUR}
class S:
    def __init__(s,w,h):
        s.w=w;s.h=h;s.o=[]
    def add(s,x): s.o.append(x)
    def line(s,pts,c=BLK,w=2,dash=None,arrow=None,fill='none',join=True):
        p=' '.join(f'{x},{y}' for x,y in pts)
        d=f' stroke-dasharray="{dash}"' if dash else ''
        m=''
        if arrow:
            col=[k for k,v in MARK.items() if v==c][0]
            m=f' marker-end="url(#a_{col})"'
        s.add(f'<polyline points="{p}" fill="{fill}" stroke="{c}" stroke-width="{w}"{d}{m} stroke-linejoin="round" stroke-linecap="round"/>')
    def rect(s,x,y,w,h,fill='#fff',stroke=BLK,sw=1.5,rx=0,dash=None,extra=''):
        d=f' stroke-dasharray="{dash}"' if dash else ''
        s.add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"{d} {extra}/>')
    def circ(s,x,y,r,fill='#fff',stroke=BLK,sw=1.5):
        s.add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')
    def path(s,d,fill='none',stroke=BLK,sw=1.5,dash=None):
        dd=f' stroke-dasharray="{dash}"' if dash else ''
        s.add(f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"{dd} stroke-linecap="round"/>')
    def text(s,x,y,t,size=12,anchor='start',fill='#222',bold=False,halo=False,rot=None,italic=False):
        a=f' text-anchor="{anchor}"' if anchor!='start' else ''
        b=' font-weight="bold"' if bold else ''
        i=' font-style="italic"' if italic else ''
        h=' paint-order="stroke" stroke="#fff" stroke-width="4"' if halo else ''
        r=f' transform="rotate({rot} {x} {y})"' if rot else ''
        s.add(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}"{a}{b}{i}{h}{r}>{escape(t)}</text>')
    def dot(s,x,y,c=BLK,r=3.5): s.circ(x,y,r,fill=c,stroke=c,sw=1)
    def save(s,fn,first=''):
        defs=''.join(f'<marker id="a_{k}" markerUnits="userSpaceOnUse" markerWidth="12" markerHeight="10" refX="11" refY="5" orient="auto"><path d="M0,0 L12,5 L0,10 z" fill="{v}"/></marker>' for k,v in MARK.items())
        head=f'<svg xmlns="http://www.w3.org/2000/svg" width="{s.w}" height="{s.h}" viewBox="0 0 {s.w} {s.h}" font-family="Segoe UI, Arial, sans-serif">\n<defs>{defs}</defs>\n<rect width="{s.w}" height="{s.h}" fill="#fff"/>\n'
        open(fn,'w',encoding='utf-8').write(head+'\n'.join(s.o)+'\n</svg>\n')
