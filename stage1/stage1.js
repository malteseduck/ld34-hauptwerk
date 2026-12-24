// ---------- stage 1: the full build's parts, filtered ----------
const map=exampleMap();
const FA=buildA(map),FB=buildB(map),FC=buildC();
const isM3=w=>/Man III/.test(w.from+' '+w.to);
const KEEP_FAR=[[47,49],[51,53]];
const A1={W:FA.W.filter(w=>w.g==='pedal'),
  C:[...FA.C.filter(c=>c.t==='teensy'||(c.t==='term'&&c.side==='near')||c.id==='CA1'),
     {...FA.C.find(c=>c.t==='term'&&c.side==='far'),blocks:KEEP_FAR},
     {t:'ghost',r1:27,r2:45,y1:'F-',y2:'i',name:'expression terminals · stage 3',sub:'leave far rows 27–45 empty'}]};
const B1={W:FB.W.filter(w=>!isM3(w)),
  C:[...FB.C.filter(c=>!/Man III/.test(c.name)),
     ...FB.C.filter(c=>/Man III/.test(c.name)).map(c=>({t:'ghost',r1:c.r,r2:c.r+7,y1:'f',y2:'e',name:c.name,sub:'stage 2 · leave empty'}))]};
const AB1=FB.AB.filter(w=>w.g!=='m3');
// step 1 = Great, 2 = Swell, 3 = pedals; tag each wire and sort the lists by step
const stepOf=w=>w.g==='pedal'?3:(w.g==='m2'||/Man II J/.test(w.to))?2:1;
const tagStep=list=>list.map(w=>({...w,sig:`Step ${stepOf(w)} · ${w.sig}`,st:stepOf(w)})).sort((x,y)=>x.st-y.st);

const ext=(list,side,bd)=>list.map(w=>({...w,here:w[side],tagText:(side==='a'?'→ ':'← ')+refStr(bd,w[side==='a'?'b':'a'])}));
document.getElementById('svgA').innerHTML=draw('A',{...A1,ext:ext(AB1,'a','B')});
document.getElementById('svgB').innerHTML=draw('B',{...B1,ext:ext(AB1,'b','A')});
chips('A',['strobe','m1','m2','pedal']);chips('B',['strobe','m1','m2']);
wireTable(document.getElementById('wiresA'),tagStep(A1.W),'A','A');
wireTable(document.getElementById('wiresB'),tagStep(B1.W),'B','B');
wireTable(document.getElementById('wiresAB'),tagStep(AB1),'A','B');
partsTable(document.getElementById('partsA1'),[
  ['Female header 1×24','A-1c to A-24c','Teensy pins GND, 0–12, 3.3V, 24–32'],
  ['Female header 1×24','A-1g to A-24g','Teensy pins VIN, GND, 3.3V, 23–14, 13, GND, 41–33'],
  ['100 nF capacitor','A-2i and A-3i','across Teensy GND and 3.3V'],
  ['Screw terminals 2-way ×4 (R1–R8)','A-27a to A-41a, odd rows','pedal rows; wire entries face you'],
  ['Screw terminals 2-way ×2 (C1–C4)','A-47j to A-53j, odd rows','pedal columns; wire entries face away. Far rows 27–45 stay empty for stage 3'],
]);
partsTable(document.getElementById('partsB1'),BROWS.slice(0,4).map((r,i)=>[`Adafruit 2104 socket: ${MAN[i>>1]} · ${i%2?'J2 treble':'J1 bass'}`,`rows ${r}–${r+7}, legs in e and f`,`IDC pin 1 at B-${r}e; triangle toward row 1`]));

// board D: pedal section only
const FD=buildD();
const D1={W:FD.W.filter(w=>w.g==='pedal'),C:[...FD.C.filter(c=>c.g==='pedal'),
  {t:'ghost',r1:27,r2:35,y1:'F-',y2:'f',name:'expression terminals',sub:'stage 3 · leave empty'},{t:'ghost',r1:25,r2:38,y1:'e',y2:'a',name:'three expression plugs',sub:'stage 3 · leave empty'},
  {t:'ghost',r1:37,r2:63,y1:'F-',y2:'f',name:'toe-stud terminals',sub:'stage 4 · leave empty'},{t:'ghost',r1:40,r2:58,y1:'e',y2:'a',name:'toe-stud plug',sub:'stage 4 · leave empty'}]};
document.getElementById('svgD').innerHTML=draw('D',D1,{to:63});
wireTable(document.getElementById('wiresD'),D1.W,'D','D');
cableTable(document.getElementById('cableD'),FD.cab.filter(w=>w.g==='pedal'));
partsTable(document.getElementById('partsD1'),[
  ['Male header 1×19','column c, rows 5–23','1051 position n at row n + 4; long pins up. Positions 9–15 connect to nothing'],
  ['Screw terminals 2-way ×6 (P1–P8, P16–P19)','D-3j to D-25j, odd rows','wire entries face away'],
]);

// colour legend: only the colours used here
const used=new Set([...A1.W,...B1.W,...AB1].map(w=>w.color));
document.getElementById('colorLegend').innerHTML=Object.entries(COLORS).filter(([k])=>used.has(k)).map(([,[v,n,u]])=>`<div><span class="sw" style="background:${v}"></span><span><strong>${n}</strong> · ${u}</span></div>`).join('');

// later stages, counted from the full build
const m3W=FB.W.filter(isM3).length, m3AB=FB.AB.filter(w=>w.g==='m3').length;
const exW=FA.W.filter(w=>w.g!=='pedal').length;
const L=[
  ['2 · Man III','Board B: two 2104 sockets at rows 41 and 51; two more keyboard cables',`${m3W} blue strobe links on board B (each starts at hole h of the Man II treble strip), ${m3AB} white BR wires A ↔ B to Teensy 28–35`,'Board A: only the 8 wire ends, into the free holes beside Teensy 28–35'],
  ['3 · Expression','Board A: five 2-way terminals at far rows 27–45 (E1–E3, spare), three 100 nF capacitors. Board D: three 4-pin headers, one 2-way and one 3-way terminal',`${exW} wires on board A: 3 purple wipers, 3 red and 3 black for 3.3V and GND; ${FD.W.filter(w=>w.g==='expr').length} on board D; one CAT5 cable D → A`,'Board B untouched'],
  ['4 · Pistons and toe studs','Board C, complete: six 74HC165 in sockets, 48 resistors, headers, capacitors. Board D: the toe-stud header and seven 2-way terminals',`${FD.W.filter(w=>w.g==='toe').length} links on board D and two more CAT5 cables D → C, ${FC.W.length} wires on board C, ${FC.AC.length} wires A → C (3.3V, GND, LOAD pin 13, CLK 37, DATA 38) into free holes A-15a, A-1a, A-14h, A-20h, A-19h`,'Boards A and B untouched apart from those 5 holes'],
];
document.getElementById('laterT').innerHTML=`<thead><tr><th>Stage</th><th>Parts added</th><th>Wires added</th><th>Notes</th></tr></thead><tbody>`+L.map(r=>`<tr><td class="sig">${r[0]}</td><td>${r[1]}</td><td>${r[2]}</td><td style="color:var(--muted)">${r[3]}</td></tr>`).join('')+'</tbody>';
})();

// ---------- nav highlight ----------
(()=>{const links=[...document.querySelectorAll('.toc a')];const map=new Map(links.map(a=>[a.getAttribute('href').slice(1),a]));
  if(!('IntersectionObserver' in window))return;
  const vis=new Set();const io=new IntersectionObserver(es=>{es.forEach(e=>e.isIntersecting?vis.add(e.target.id):vis.delete(e.target.id));
    const first=[...map.keys()].find(id=>vis.has(id));if(!first)return;links.forEach(a=>a.removeAttribute('aria-current'));const a=map.get(first);a.setAttribute('aria-current','true');
    if(innerWidth<1180){const bar=a.closest('ol');bar.scrollLeft=a.offsetLeft-bar.clientWidth/2+a.clientWidth/2}},{rootMargin:'-70px 0px -55% 0px'});
  map.forEach((a,id)=>{const el=document.getElementById(id);if(el)io.observe(el)});})();
