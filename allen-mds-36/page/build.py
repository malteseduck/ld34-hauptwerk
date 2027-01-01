# Builds the plan page (https://claude.ai/artifact/So348bVaBHdySJEuibGkWV) from plan.md, photos/ and template.html.
# From the repo root:  uv run --with pillow python allen-mds-36/page/build.py allen-mds-36 <output folder> allen-mds-36/page/template.html
# It reads plan.md by line number, and template.html has its own copy of the next steps: check both after editing plan.md.
import re,html,sys
from pathlib import Path
from PIL import Image
src=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
L=(src/'plan.md').read_text(encoding='utf-8').splitlines()
names=sorted(p.stem for p in (src/'photos').glob('*.jpg'))
for n in names:
    m=Image.open(src/'photos'/f'{n}.jpg').convert('RGB');m.thumbnail((1500,1500));c=Image.new('RGB',m.size);c.paste(m);c.save(out/f'{n}.jpg',quality=80)
label=lambda n:{'test-1-supply-leg':'Test 1: supply leg'}.get(n,n.replace('-',' ').replace('5870D','5870D')).capitalize()
def md(t):
    t=html.escape(t,quote=False)
    t=re.sub(r'`photos/([\w-]+)\.jpg`',lambda m:f'<a href="#photo-{m[1].lower()}">{label(m[1])}</a>',t)
    t=re.sub(r'\[([^\]]+)\]\((http[^)]+)\)',r'<a href="\2">\1</a>',t)
    t=re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',t)
    return re.sub(r'`([^`]+)`',r'<code>\1</code>',t)
prev='';rows={}
for i in range(17,62):
    a,b=[x.strip() for x in L[i-1].strip('|').split(' | ')] if L[i-1].count(' | ')==1 else (_ for _ in ()).throw(SystemExit(i))
    b=b.rstrip('| ')
    ph=re.findall(r'`photos/[\w-]+\.jpg`',b)
    use='`photos/drawknob-boards.jpg`, `photos/drawknob-board-chip-side.jpg`' if i==46 else prev
    b=re.sub(r'[Ss]ame photos?',lambda m:use,b)
    if ph: prev=', '.join(ph)
    a=a.replace(' (route A below)','')
    un='nproven' in b
    if i==32: b=b.replace('seen in the violet wiring above','seen in the violet wiring')
    b=re.sub(r'\*\*(Likely, unproven|Unproven)\.?\*\*\s*','',b).strip()
    rows[i]=(md(a),md(b),un)
G=[('Console','What the front and the pedals show',range(17,23),[61]),
('Keyboards','Each key moves a metal plate; what senses it is unknown',[48,49,58,59],[]),
('Loose cables','The missing computer’s cables are labelled',range(35,45),[]),
('Drawknobs','The knobs are wired in a chain',[23,24,25,26,27,28,29,32,46,47],[]),
('Rocker tabs and display','Tabs are not going to MIDI',[30,31,33,34],[]),
('Interface boards','Two small boards only clean up signals',range(50,56),[]),
('Power','No voltage has been measured',[60,45,56,57],[])]
assert sorted(x for g in G for x in [*g[2],*g[3]])==list(range(17,62))
facts=''
for k,t,r,e in G:
    facts+=f'<h3>{k}: {t[0].lower()+t[1:] if k!="Rocker tabs and display" else t[0].lower()+t[1:]}</h3><table class="stack"><thead><tr><th>Status</th><th>What we know</th><th>How</th></tr></thead><tbody>'
    for i in [*r,*e]:
        a,b,u=rows[i];facts+=f'<tr><td><span class="{"un" if u else "ok"}">{"Unproven" if u else "Seen or told"}</span></td><td>{a}</td><td>{b}</td></tr>'
    facts+='</tbody></table>'
qs=''.join(f'<li>{md(x[2:])}</li>' for x in L[91:] if x.startswith('- '))
safe=''.join(f'<li>{md(x[2:])}</li>' for x in L[66:71])
gal=''.join(f'<figure id="photo-{n.lower()}"><button type="button" aria-label="Enlarge: {label(n)}"><img loading="lazy" src="{n}.jpg" alt="{label(n)}"></button><figcaption>{label(n)}</figcaption></figure>' for n in names)
t=Path(sys.argv[3]).read_text(encoding='utf-8')
for k,v in dict(FACTS=facts,QS=qs,SAFE=safe,GAL=gal).items(): t=t.replace('{{'+k+'}}',v)
(out/'index.html').write_text(t,encoding='utf-8')
print(len(rows),sum(r[2] for r in rows.values()),len(names),qs.count('<li>'),safe.count('<li>'))
