'use strict';
const $ = id => document.getElementById(id);
const svg = {
  key:'<circle cx="7" cy="8" r="5"/><path d="m11 12 10 10m-6-6 3-3m0 6 3-3"/>',
  scope:'<path d="m2 13 5-1 12-9 4 10-15 3-4 3zM7 12l1 4m4-8 2 7"/>',
  compass:'<circle cx="12" cy="12" r="10"/><path d="m17 7-3 7-7 3 3-7z"/>',
  bag:'<rect x="3" y="7" width="18" height="14" rx="3"/><path d="M8 7V4h8v3M3 12h18m-10-1v3h2v-3"/>',
  calendar:'<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M7 3v4m10-4v4M3 10h18m-13 5 3 3 5-5"/>',
  notes:'<path d="M12 4H5a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2h13a2 2 0 0 0 2-2v-7M9 15l1-4L19 2l3 3-9 9-4 1ZM17 4l3 3"/>',
  Sun:'<circle cx="12" cy="12" r="5"/><path d="M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2"/>',
  book:'<path d="M12 6C9 4 5 4 2 5v14c3-1 7-1 10 1 3-2 7-2 10-1V5c-3-1-7-1-10 1Zm0 0v14"/>',
  sound:'<path d="M11 4 5.5 9H2v6h3.5l5.5 5zM15 8a6 6 0 0 1 0 8M18 4.5a10 10 0 0 1 0 15"/>',
  mute:'<path d="M11 4 5.5 9H2v6h3.5l5.5 5zM16 9l6 6m0-6-6 6"/>',
  gear:'<path d="m9.5 4 .65-2h3.7l.65 2 2.15 1.2 2.15-.4 1.95 3.3-1.45 1.7v4.4l1.45 1.7-1.95 3.3-2.15-.4L14.5 20l-.65 2h-3.7l-.65-2-2.15-1.2-2.15.4-1.95-3.3 1.45-1.7V9.8L3.25 8.1l1.95-3.3 2.15.4Z"/><circle cx="12" cy="12" r="3.5"/>',
  reset:'<path d="M3 4v6h6M3.6 9a8.5 8.5 0 1 1 .3 7.1"/>',
  lock:'<rect x="4.5" y="10" width="15" height="11.5" rx="2"/><path d="M7.25 10V7a4.75 4.75 0 0 1 9.5 0v3M12 15v2"/>',
  open:'<rect x="4.5" y="10" width="15" height="11.5" rx="2"/><path d="M7.25 10V7a4.75 4.75 0 0 1 9.5 0M12 15v2"/>',
  hint:'<path d="M9 17c0-4-4-4-4-9a7 7 0 0 1 14 0c0 5-4 5-4 9zm.75 3h4.5m-3 2h1.5"/>',
  close:'<path d="M6 6l12 12M18 6 6 18"/>',
  check:'<path d="m4 12 5 5L20 6"/>',
  Star:'<path d="M12 2l3 6.5 7 .9-5.2 5 1.4 7-6.2-3.6-6.2 3.6 1.4-7-5.2-5 7-.9Z"/>',
  Moon:'<path d="M20 14A9 9 0 0 1 10 3a9.2 9.2 0 1 0 10 11Z"/>',
  Anchor:'<circle cx="12" cy="5" r="3"/><path d="M12 8v14M8 11h8M2 14q1 6 10 8 9-2 10-8M2 18v-4l4 1m12 0 4-1v4"/>',
  Wave:'<path d="M2 8q2 2 5 0t5 0 5 0 5 0M2 13q2 2 5 0t5 0 5 0 5 0M2 18q2 2 5 0t5 0 5 0 5 0"/>',
  Bell:'<path d="M5 10a7 7 0 0 1 14 0q0 5 2 7H3q2-2 2-7ZM10 20q2 3 4 0M12 1v2"/>',
  pin:'<circle cx="12" cy="12" r="7"/><circle cx="12" cy="12" r="2"/><path d="M12 1v4m0 14v4M1 12h4m14 0h4"/>'
};
function icon(name) {
  return '<svg aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round">'+svg[name]+'</svg>';
}
document.querySelectorAll('[data-icon]').forEach(el=>el.outerHTML=icon(el.dataset.icon));

const key = 'cipher-cove-save-v1';
const defaultAnswer = p => ({
  lock:'000', order:p.tiles?.join(' '), lights:p.setup, pour:'8 0 0'
}[p.type] || '');
const emptyBrain = () => ({score:2,streak:0,wins:0,last:'',today:null,playing:false});
const fresh = () => ({
  brain:emptyBrain(),misses:[],inquiry:Rooms.restore(),tale:Chronicle.restore(),weekly:null,
  index:0, solved:false, answer:'000', notes:'', hints:{},
  sound:true, motion:!matchMedia('(prefers-reduced-motion: reduce)').matches
});
function validAnswer(p,a){
  if(typeof a!=='string')return false;
  const nums=a.split(' ').map(Number);
  const ok={
    lock:/^\d{3}$/.test(a), word:/^[A-Z]*$/.test(a)&&a.length<=p.answer.length,
    map:/^([A-E][1-5])?$/.test(a), pick:!a||p.options?.includes(a),
    order:a.split(' ').sort().join(' ')===p.tiles?.slice().sort().join(' '),
    pour:/^\d \d \d$/.test(a)&&nums.every((n,i)=>n<=p.tanks?.[i])&&nums.reduce((x,y)=>x+y,0)===8,
    lights:/^[01]{9}$/.test(a)
  };
  return ok[p.type];
}
function misses(p,list){
  if(!Array.isArray(list))return [];
  return [...new Set(list.filter(a=>a&&a!==p.answer&&validAnswer(p,a)))].slice(0,3);
}
function readBrain(d,hints){
  const b=d.brain;
  if(!b){
    // Earlier versions stored hint counts, but could not distinguish first tries from retries.
    const initial=emptyBrain();
    const count=d.index+Number(d.solved);
    for(let i=Math.max(0,count-4);i<count;i++){
      const aids=hints[i]||0;
      initial.score=Daily.update(initial.score,1,aids);
    }
    return initial;
  }
  const integer=(x,max)=>Number.isInteger(x)&&x>=0&&x<=max;
  if(!integer(b.score,8)||!integer(b.wins,1000000)||!integer(b.streak,b.wins)||
    (b.last!==''&&!Daily.validDate(b.last)))throw Error('Invalid difficulty');
  let today=null;
  if(b.today){
    const t=b.today;
    if(!Daily.validDate(t.day)||!integer(t.tier,5)||!t.tier||!integer(t.hints,3)||
      typeof t.solved!=='boolean')throw Error('Invalid daily challenge');
    const q=Daily.generate(t.day,t.tier);
    if(!validAnswer(q,t.answer)||(t.solved&&t.answer!==q.answer)||t.solved!==(t.day===b.last))
      throw Error('Invalid daily progress');
    today={day:t.day,tier:t.tier,answer:t.answer,hints:t.hints,misses:misses(q,t.misses),solved:t.solved};
  }
  return {score:b.score,wins:b.wins,last:b.last,streak:b.streak,today,playing:Boolean(today&&b.playing)};
}
function validate(d) {
  if (!d || !Number.isInteger(d.index) || !puzzles[d.index] || typeof d.solved!=='boolean' ||
      typeof d.notes!=='string' || d.notes.length>5000 || typeof d.sound!=='boolean' ||
      typeof d.motion!=='boolean') throw Error('Invalid save');
  const p=puzzles[d.index], a=d.answer;
  if (!validAnswer(p,a) || (d.solved && a!==p.answer)) throw Error('Invalid progress');
  const hints={};
  puzzles.forEach((_,i)=>{ if ([1,2,3].includes(d.hints?.[i])) hints[i]=d.hints[i] });
  const count=d.index+Number(d.solved),inquiry=Rooms.restore(d.inquiry,count);
  return {index:d.index,solved:d.solved,answer:a,notes:d.notes,sound:d.sound,motion:d.motion,hints,
    misses:misses(p,d.misses),brain:readBrain(d,hints),inquiry,tale:Chronicle.restore(d.tale,count,inquiry),weekly:Weekly.restore(d.weekly)};
}
let state;
try { state=validate(JSON.parse(localStorage.getItem(key))) } catch { state=fresh() }
function save() {
  try {
    localStorage.setItem(key,JSON.stringify(state));
    $('warning').hidden=true;
  } catch { $('warning').hidden=false }
}
let soundContext;
function play(type='click'){
  if(!state.sound || !window.AudioContext) return;
  try {
    soundContext ||= new AudioContext();
    if(soundContext.state==='suspended') soundContext.resume();
    const notes=({click:[520],dial:[295,205],good:[392,493.88,587.33,783.99],bad:[220,164.81],book:[330,440]})[type];
    const short=type==='click'||type==='dial';
    notes.forEach((hz,i)=>{
      const t=soundContext.currentTime+i*(short ? .025 : .108);
      const osc=soundContext.createOscillator(), gain=soundContext.createGain();
      osc.type=short?'triangle':'sine';
      osc.frequency.setValueAtTime(hz,t);
      if(short) osc.frequency.exponentialRampToValueAtTime(hz*.4,t+.045);
      gain.gain.setValueAtTime(.0001,t);
      gain.gain.exponentialRampToValueAtTime(short ? .063 : .072,t+.006);
      gain.gain.exponentialRampToValueAtTime(.0001,t+(short ? .06 : .68));
      osc.connect(gain).connect(soundContext.destination);
      osc.start(t); osc.stop(t+(short ? .07 : .7));
    });
  }catch { /* The puzzle remains playable without Web Audio. */ }
}
const dialog=$('dialog'), area=$('game');
let p, held=null, cursor=0, history=[];
function controls(){
  $('audio').innerHTML=icon(state.sound?'sound':'mute');
  $('audio').title=state.sound?'Mute sounds':'Enable sounds';
  $('audio').setAttribute('aria-label',$('audio').title);
  document.body.classList.toggle('still',!state.motion);
}
const isDaily=()=>state.brain.playing;
const run=()=>isDaily()?state.brain.today:state;
const hintCount=()=>isDaily()?run().hints:state.hints[state.index]||0;
const dayLabel=day=>new Date(day+'T12:00:00').toLocaleDateString('en',{month:'short',day:'numeric'});
function dailyNavigation(){
  const today=state.brain.today;
  const ready=today?.day===Daily.dateKey()&&today.solved;
  const b=$('daily');
  b.innerHTML=isDaily()?icon('book')+'Story':icon(ready?'check':'calendar')+'Daily';
  b.title=isDaily()?'Return to story':ready?'Today’s challenge completed':'Daily brain challenge';
  b.setAttribute('aria-label',b.title);
}
function switchMode(playing){
  state.brain.playing=playing;
  close();draw();
  if(run().solved)solution();
}
$('weekly').onclick=()=>{play('book');Weekly.open()};
$('daily').onclick=()=>{play('book');switchMode(!isDaily())};
function draw(){
  Rooms.hide();
  $('explore').hidden=isDaily();
  const brain=state.brain, day=Daily.dateKey();
  if(isDaily()&&brain.today?.day!==day)brain.today=Daily.start(day,brain.score);
  const r=run();
  p=isDaily()?Daily.generate(r.day,r.tier):puzzles[state.index];
  const chapter=cases[p.chapter];
  held=null; cursor=0; history=[];
  $('scene').className=chapter.art;
  Entrance.show(isDaily()?'':state.index===0?'door':state.index===1||state.index===2?'study':'');
  const title=isDaily()?p.name:chapter.name;
  document.title=title+' · Cipher Cove';
  dailyNavigation();
  $('number').textContent=isDaily()?'Daily challenge · '+dayLabel(r.day):'Case '+String(p.chapter+1).padStart(2,'0');
  $('case').textContent=title;
  $('story').textContent=p.story;
  area.className=p.type;
  $('feedback').textContent='';
  const label={map:'Search',order:'Check order',pick:'Confirm',lock:'Unlock',word:'Decode',pour:'Check levels',lights:isDaily()?'Light up':'Start pumps'};
  $('submit').innerHTML=r.solved?icon('check')+(isDaily()?'Results':'Continue'):icon(({lock:'lock',map:'pin'})[p.type]||'check')+label[p.type];
  if(!isDaily()&&state.index===0&&state.solved)$('submit').innerHTML=icon('open')+'Enter';
  $('reset').disabled=$('hint').disabled=r.solved;
  area.inert=r.solved;
  const progress=$('progress');
  progress.classList.toggle('dailyProgress',isDaily());
  if(isDaily()){
    progress.setAttribute('aria-label','Level '+r.tier+' of 5. View daily progress and difficulty');
    progress.innerHTML='<span class="track">'+[1,2,3,4,5].map(i=>'<i class="'+(i<=r.tier?'done':'')+'"></i>').join('')+
      '</span><span>Level '+r.tier+' of 5 · '+(r.solved?'Completed':brain.wins+' solved')+' <span class="info">i</span></span>';
  }else{
    progress.setAttribute('aria-label','View puzzle progress in casebook');
    progress.innerHTML='<span class="track">'+chapter.puzzles.map((_,i)=>
      '<i class="'+(i<p.step||i===p.step&&state.solved?'done':i===p.step?'current':'')+'"></i>').join('')+
      '</span><span>Puzzle '+(p.step+1)+' of '+chapter.puzzles.length+'</span>';
  }
  controls();
  drawPuzzle();
  if (state.motion&&p!==puzzles[0]) $('stage').animate([{opacity:0,transform:'translateY(7px)'},{opacity:1,transform:'translateY(0)'}],{duration:340});
  window.scrollTo(0,0);
  save();
}
function drawPuzzle(a=run().answer){
  const note='<div class="paper '+(p.clue.length>3?'long':'')+'"><div>'+p.clue.map(line=>'<span>'+line+'</span>').join('')+'</div></div>';
  const buttons = (values,selected,content) => values.map((v,i)=>'<button data-index="'+i+'" aria-pressed="'+(selected===i)+'">'+content(v,i)+'</button>').join('');
  const mini='<p class="instruction">'+p.clue[0]+'</p>';
  switch(p.type){
    case 'lock':
      area.innerHTML=note+'<div class="brass">'+a.split('').map((v,i)=>
        '<div class="reel" data-wheel="'+i+'">'+
        '<button data-turn="1" aria-label="Increase digit '+(i+1)+'"><i></i></button>'+
        '<span role="spinbutton" tabindex="0" aria-valuemin="0" aria-valuemax="9" aria-valuenow="'+v+'" aria-label="Digit '+(i+1)+'">'+v+'</span>'+
        '<button data-turn="-1" aria-label="Decrease digit '+(i+1)+'"><i></i></button></div>').join('')+'</div>';
      area.querySelectorAll('.reel').forEach(bindSwipe);
      break;
    case 'word':
      area.innerHTML=note+'<label class="wordbox"><span class="guide">Enter '+p.answer.length+' letters</span>'+
        '<input type="text" name="code" value="'+a+'" maxlength="'+p.answer.length+'" spellcheck="false" autocomplete="off" autocapitalize="characters" aria-label="'+p.answer.length+' letter answer"></label>';
      area.querySelector('input').oninput=e=>{
        e.target.value=e.target.value.toUpperCase().replace(/[^A-Z]/g,'');
        setAnswer(e.target.value);
      };
      break;
    case 'pick':
      area.innerHTML=note+'<div class="choices">'+buttons(p.options,p.options.indexOf(a),v=>v)+'</div>';
      break;
    case 'order':
      area.innerHTML=note+'<div class="tiles">'+buttons(a.split(' '),held,v=>
        (svg[v]?icon(v):'')+v)+'</div><div class="guide">'+(held===null?'Select two tiles to swap them.':'Select another tile to swap it with '+a.split(' ')[held]+'.')+'</div>';
      break;
    case 'map': {
      const coords=Array.from({length:25},(_,i)=>'ABCDE'[i%5]+(Math.floor(i/5)+1));
      area.innerHTML=note+'<div class="mapbox">'+buttons(coords,coords.indexOf(a),v=>'<span class="'+(p.start===v?'origin':'')+'">'+v+'</span>')+'</div>';
      break;
    }
    case 'lights':
      area.innerHTML=mini+'<div class="bulbs">'+buttons(a.split(''),null,(v,i)=>'<span class="lamp l'+v+'"></span><span class="sr">Lamp '+(i+1)+(v==='1'?' on':' off')+'</span>')+'</div>';
      area.querySelectorAll('[data-index]').forEach((b,i)=>b.setAttribute('aria-pressed',a[i]==='1'));
      break;
    case 'pour':
      area.innerHTML=mini+'<div class="tanks">'+buttons(a.split(' '),held,(v,i)=>
        '<span class="jar" style="height:'+(55+p.tanks[i]*12)+'px"><span style="height:'+v/p.tanks[i]*100+'%"></span></span><span>'+v+' / '+p.tanks[i]+' L</span>')+
        '</div><div class="guide">'+(held===null?'Select a tank to pour from.':'Select the tank to fill.')+
        '<button id="undo" '+(history.length?'':'disabled')+'>Undo</button></div>';
      break;
  }
}
function setAnswer(value){
  run().answer=value; $('feedback').textContent=''; save();
}
function dial(index,by,number){
  const old=+run().answer[index], value=number??(old+by+10)%10;
  const a=run().answer.split('');
  a[index]=String(value);
  setAnswer(a.join(''));
  const out=area.querySelectorAll('[role=spinbutton]')[index];
  out.textContent=value;
  out.setAttribute('aria-valuenow',value);
  if(state.motion) out.animate([{transform:'translateY('+(by<0?-6:6)+'px)',opacity:.46},{transform:'translateY(0)',opacity:1}],{duration:125});
  cursor=index;
  play('dial');
}
function bindSwipe(wheel){
  let y=null, moved=false;
  wheel.addEventListener('pointerdown',e=>{
    if(!e.isPrimary||e.button!==0) return;
    y=e.clientY; moved=false;
    e.target.setPointerCapture(e.pointerId);
  });
  wheel.addEventListener('pointermove',e=>{
    if(!e.isPrimary||y===null) return;
    const diff=y-e.clientY;
    if(Math.abs(diff)<23) return;
    moved=true;
    dial(+wheel.dataset.wheel,Math.sign(diff));
    y=e.clientY;
  });
  wheel.addEventListener('pointercancel',()=>{y=null;moved=false});
  wheel.addEventListener('pointerup',()=>{y=null});
  wheel.addEventListener('click',e=>{
    const by=e.target.closest('[data-turn]')?.dataset.turn;
    if(!moved||!e.detail) dial(+wheel.dataset.wheel,+(by||1));
    moved=false;
  });
}
function choose(i){
  let a=run().answer;
  $('feedback').textContent='';
  if(p.type==='pick') setAnswer(p.options[i]);
  if(p.type==='map') setAnswer('ABCDE'[i%5]+(Math.floor(i/5)+1));
  if(p.type==='lights'){
    setAnswer(a.split('').map((v,j)=>Math.abs(i%3-j%3)+Math.abs(Math.floor(i/3)-Math.floor(j/3))<=1?1-Number(v):v).join(''));
  }
  if(p.type==='order'||p.type==='pour'){
    const list=a.split(' ');
    if(held===null){
      if(p.type==='pour'&&list[i]==='0') return feedback('That tank is empty.');
      held=i;
    }else if(held===i) held=null;
    else {
      if(p.type==='order') [list[i],list[held]]=[list[held],list[i]];
      else {
        const volume=Math.min(Number(list[held]),p.tanks[i]-Number(list[i]));
        if(!volume) return feedback('That tank is full. Choose another one.');
        history.push(a);
        list[i]=Number(list[i])+volume; list[held]=Number(list[held])-volume;
      }
      held=null; setAnswer(list.join(' '));
    }
  }
  play(); drawPuzzle();
  area.querySelectorAll('[data-index]')[i].focus({preventScroll:true});
}
area.onclick=e=>{
  if(run().solved) return;
  const option=e.target.closest('[data-index]');
  if(option) choose(+option.dataset.index);
  if(e.target.id==='undo'&&history.length){held=null;setAnswer(history.pop());drawPuzzle();play()}
};
document.addEventListener('keydown',e=>{
  if(Entrance.moving||!$('arrival').hidden||dialog.open||run().solved||e.metaKey||e.ctrlKey||e.altKey) return;
  if(e.key==='Enter'&&!e.target.closest('button')){
    e.preventDefault(); submit(); return;
  }
  if(p.type!=='lock') return;
  const i=+(e.target.closest('[data-wheel]')?.dataset.wheel??cursor);
  if(/^\d$/.test(e.key)){
    dial(i,1,+e.key);
    cursor=(i+1)%3;
  }else if(['ArrowUp','ArrowDown'].includes(e.key)){
    dial(i,e.key==='ArrowUp'?1:-1);
  }else if(['ArrowLeft','ArrowRight'].includes(e.key)){
    cursor=(i+(e.key==='ArrowRight'?1:2))%3;
  }else return;
  e.preventDefault();
  area.querySelectorAll('[role=spinbutton]')[cursor].focus({preventScroll:true});
});
function feedback(msg){
  $('feedback').textContent=msg;
  play('bad');
  if(state.motion) area.animate([0,4,-4,2,-2,0].map(x=>({transform:'translateX('+x+'px)'})),{duration:260});
}
function submit(){
  if(Entrance.moving||!$('arrival').hidden)return;
  if(run().solved) return solution();
  if(!run().answer) return feedback(({pick:'Select an answer first.',map:'Choose a square on the chart.',word:'Enter the hidden word.'})[p.type]);
  if(p.type==='word'&&run().answer.length!==p.answer.length)return feedback('Enter all '+p.answer.length+' letters.');
  if(run().answer!==p.answer) {
    const r=run();
    if(!r.misses.includes(r.answer)&&r.misses.length<3){r.misses.push(r.answer);save()}
    return feedback(({lock:'The lock holds. Try another combination.',order:'That order doesn’t fit every clue.',map:'Nothing here. Check your bearings.',word:'The message is still scrambled.',pick:'That doesn’t fit the evidence.',pour:'The two largest tanks need 4 L each.',lights:'Some lamps are still dark.'})[p.type]);
  }
  const r=run();
  r.solved=true;
  Daily.record(state.brain,r,hintCount());
  if(!isDaily()&&state.index===0){
    save();
    solution();
    return;
  }
  play('good'); draw(); solution();
}
$('submit').onclick=submit;
$('reset').onclick=()=>{if(!run().solved){play(); held=null; cursor=0; history=[]; setAnswer(defaultAnswer(p)); drawPuzzle()}};
$('audio').onclick=()=>{state.sound=!state.sound;controls();save();play('book')};

function show(title,content,kicker='Cipher Cove') {
  $('inside').innerHTML='<div class="eyebrow">'+kicker+'</div><h2 id="dialog-title">'+title+'</h2>'+content;
  if(!dialog.open) dialog.showModal();
  dialog.scrollTop=0;
  $('close').focus({preventScroll:true});
}
function close(){dialog.close()}
$('close').onclick=close;
dialog.onclick=e=>{if(e.target===dialog) close()};
function stepInside(replay=false){
  if(Entrance.moving)return;
  close();
  Rooms.hide();
  if(replay){
    p=puzzles[0];
    Entrance.show('door');
    area.className=p.type;
    $('case').textContent=cases[0].name;
    $('number').textContent='Case 01';
    $('story').textContent=p.story;
    drawPuzzle(p.answer);
  }
  $('feedback').textContent='';
  area.inert=true;
  $('reset').disabled=$('hint').disabled=true;
  $('submit').innerHTML=icon('open')+'Unlocked';
  if(state.sound)play('dial');
  Entrance.enter({motion:state.motion,audio:state.sound?soundContext:null,onArrival:()=>arrive(replay)});
}
function arrive(replay){
  Entrance.show('study');
  $('inside').replaceChildren();
  Rooms.open(1,{landing:true,replay,leave:()=>{
    if(!replay){
      state.index=1;state.solved=false;state.misses=[];
      state.answer=defaultAnswer(puzzles[1]);
    }
    play('book');draw();
  }});
}
$('explore').onclick=()=>Rooms.open(state.index===0&&!state.solved?0:p.chapter+1);
function continueStory(){
  state.index++; state.solved=false; state.misses=[];
  state.answer=defaultAnswer(puzzles[state.index]);
  close(); play('book'); draw();
}
function solution(){
  if(isDaily())return dailyResults();
  if(state.index===0)return stepInside();
  const last=state.index===puzzles.length-1;
  const end=p.step===cases[p.chapter].puzzles.length-1;
  const title=last?'All safe at dawn':end?'Case solved':p.type==='lock'?'Unlocked':'Puzzle solved';
  show(title,'<p class="discovery">'+p.find+'</p><div class="inset"><b>How it works</b><p>'+p.why+'</p></div>'+
    (last?Rooms.epilogue():'')+
    '<button class="gold wide" id="next">'+(end?'Continue story':'Next puzzle')+'</button>',
    last?'20 of 20 solved':p.name);
  $('next').onclick=()=>{
    if(!end)return continueStory();
    Chronicle.converse(p.chapter,()=>{
      continueStory();
      Rooms.open(p.chapter+1,{arrival:true});
    });
  };
}
function hint(advance=false){
  const seen=hintCount();
  const level=Math.min(3,advance?seen+1:Math.max(1,seen));
  if(isDaily())run().hints=level;
  else state.hints[state.index]=level;
  save();
  show(p.name,p.hints.slice(0,level).map((v,i)=>'<div class="inset"><b>Hint '+(i+1)+'</b><p>'+v+'</p></div>').join('')+
    (level===3?'<div class="inset"><b>Solution</b><p>'+p.why+'</p></div>':'<button class="textBtn" id="more">'+(level===1?'Show another hint':'Reveal solution')+'</button>')+
    '<button class="gold wide" id="back">Back to puzzle</button>','A little help');
  if($('more')) $('more').onclick=()=>hint(true);
  $('back').onclick=close;
}
$('hint').onclick=()=>{play('book');hint()};
function book(tab='cases',chapter=puzzles[state.index].chapter){
  const count=state.index+Number(state.solved);
  const tabs='<div class="tabs"><button id="casesTab" aria-pressed="'+(tab==='cases')+'">Cases</button><button id="inventoryTab" aria-pressed="false">Inventory</button><button id="notesTab" aria-pressed="'+(tab==='notes')+'">Notes</button></div>';
  const seals=puzzles.slice(0,count).filter(q=>q.seal).map(q=>'<span>'+icon(q.seal.split(' ')[0])+q.seal+'</span>').join('');
  let content=seals?'<div class="seals" aria-label="Collected seals">'+seals+'</div>':'';
  if(tab==='notes'){
    content='<div class="inset clue-copy"><b>'+p.name+'</b><p>'+p.story+'</p><p>'+p.clue.join('<br>')+'</p></div>'+
      '<label for="memo">Detective’s notes</label><textarea id="memo" maxlength="5000" rows="7" placeholder="Write down clues, try a calculation, or track a theory…"></textarea><p class="small" id="saved"></p>';
  }else{
    content+=Chronicle.buttons();
    content+=cases.map((c,i)=>{
      const solved=puzzles.slice(0,count).filter(q=>q.chapter===i).length;
      const locked=i>puzzles[state.index].chapter;
      const rows=chapter===i?c.puzzles.map((q,j)=>{
        const n=puzzles.findIndex(r=>r.chapter===i&&r.step===j);
        let active=n===state.index, done=n<count;
        return '<button class="row" data-detail="'+n+'" '+(!done&&!active?'disabled':'')+'>'+
          icon(done?'check':active?'pin':'lock')+'<span>'+(done||active?q.name:'Puzzle '+(j+1))+'</span>'+
          (done?'<span class="small">Review</span>':active?'<span class="small">Resume</span>':'')+'</button>';
      }).join(''):'';
      return '<button class="chapter" data-chapter="'+i+'" '+(locked?'disabled':'')+' aria-expanded="'+(i===chapter)+'"><span>'+c.name+'</span>'+
        (locked?icon('lock'):'<span class="small">'+solved+' / '+c.puzzles.length+'</span>')+'</button>'+rows;
    }).join('');
  }
  if(tab==='cases'&&count>0)content+='<button id="again" class="textBtn">'+icon('reset')+'Replay entrance</button>';
  show('Casebook',tabs+content,count+' of '+puzzles.length+' puzzles solved');
  if($('again'))$('again').onclick=()=>stepInside(isDaily()||state.index!==0);
  $('inventoryTab').onclick=()=>Rooms.inventory(()=>book(tab,chapter));
  $('casesTab').onclick=()=>book('cases',chapter);
  $('notesTab').onclick=()=>book('notes',chapter);
  if(tab==='notes'){
    $('memo').value=state.notes;
    const status=()=>$('saved').textContent=$('warning').hidden?'Saved on this browser.':'Available for this session only.';
    $('memo').oninput=()=>{state.notes=$('memo').value;save();status()};
    status();
  }else{
    $('rank').onclick=Chronicle.medals;
    $('paths').onclick=Chronicle.paths;
    $('inside').querySelectorAll('[data-chapter]').forEach(b=>b.onclick=()=>book('cases',chapter===+b.dataset.chapter?-1:+b.dataset.chapter));
    $('inside').querySelectorAll('[data-detail]').forEach(b=>b.onclick=()=>{
      const index=+b.dataset.detail;
      if(index>=count) return isDaily()?switchMode(false):close();
      const q=puzzles[index];
      show(q.name,'<p>'+q.story+'</p><div class="inset">'+q.clue.join('<br>')+'</div><p>'+q.why+'</p><p class="discovery">'+q.find+'</p><button id="return" class="gold wide">Back to casebook</button>',cases[q.chapter].name);
      $('return').onclick=()=>book('cases',q.chapter);
    });
  }
}
$('book').onclick=()=>{play('book');book()};
$('notes').onclick=()=>{play('book');book('notes')};
$('progress').onclick=()=>{play('book');if(isDaily())dailyStats();else book()};
function settings(){
  show('Settings','<label class="switch">Sound and ambience<input type="checkbox" id="sfx" '+(state.sound?'checked':'')+'></label>'+
    '<label class="switch">Animations<input type="checkbox" id="motion" '+(state.motion?'checked':'')+'></label>'+
    '<div class="inset"><b>How to play</b><p>Solve each puzzle to uncover the next lead. Turn a dial by tapping its chevrons, swiping, or typing digits. Reset only clears the current answer.</p><p>Explore each room to track down the missing logbook. Select two finds in Inventory to combine them. This optional investigation never changes your daily score.</p><p>Use Hint for a nudge. Select the pencil to read the clue and take notes. The Casebook stores solved evidence.</p></div>'+
    '<p class="small">Daily offers a new puzzle at local midnight. Its level adapts to your hints and retries in both modes.</p>'+
    '<p class="small">Progress saves in this browser. Use a transfer code to continue on a different device.</p>'+
    '<button class="wide side" id="transfer">Transfer progress</button><button class="textBtn" id="restart">Restart investigation</button>');
  $('sfx').onchange=e=>{state.sound=e.target.checked;controls();save();play()};
  $('motion').onchange=e=>{state.motion=e.target.checked;controls();save()};
  $('transfer').onclick=transfer;
  $('restart').onclick=()=>{
    show('Start over?','<p>This erases your story, inventory, endings, medals, weekly cases, daily streak, difficulty history and notes on this browser. You can transfer a copy first in Settings.</p><button class="wide gold" id="cancel">Keep playing</button><button class="textBtn" id="erase">Erase and restart</button>');
    $('cancel').onclick=close;
    $('erase').onclick=()=>{state={...fresh(),motion:state.motion,sound:state.sound};close();draw()};
  };
}
$('settings').onclick=()=>{play();settings()};
function encode(d){
  return 'COVE1-'+btoa(String.fromCharCode(...new TextEncoder().encode(JSON.stringify(d))));
}
function decode(s){
  if(!s.startsWith('COVE1-')||s.length>50000) throw Error('Invalid code');
  const bytes=Uint8Array.from(atob(s.slice(6)),c=>c.charCodeAt(0));
  return validate(JSON.parse(new TextDecoder().decode(bytes)));
}
function transfer(){
  show('Transfer progress','<p>Copy this code to take your progress and notes to another browser. On that device, open Settings and paste it below.</p>'+
    '<textarea aria-label="Your transfer code" id="out" rows="2" spellcheck="false" readonly></textarea><button class="wide side" id="copy">Copy code</button>'+
    '<label for="in">Import a saved game</label><textarea id="in" rows="3" maxlength="50000" spellcheck="false" placeholder="Paste a transfer code"></textarea>'+
    '<p class="small" role="status" id="issue"></p><button id="load" class="gold wide">Check code</button><button class="textBtn" id="to-settings">Back to settings</button>');
  $('out').value=encode(state);
  $('copy').onclick=async()=>{
    $('out').select();
    try { await navigator.clipboard.writeText($('out').value); if($('copy')) $('copy').textContent='Copied' }
    catch { if($('copy')) $('copy').textContent='Code selected. Use Copy on your device.' }
  };
  $('to-settings').onclick=settings;
  $('load').onclick=()=>{
    let data;
    try{data=decode($('in').value.trim())}catch{$('issue').textContent='Invalid code. Check that you copied the full code.';return}
    show('Replace this game?','<p>This code has '+(data.index+Number(data.solved))+' solved puzzles. Importing it replaces your current progress and notes.</p>'+
      '<button class="gold wide" id="confirm">Import game</button><button class="textBtn" id="cancel">Cancel</button>');
    $('cancel').onclick=transfer;
    $('confirm').onclick=()=>{state=data;close();draw();if(run().solved) solution()};
  };
}
function dailyStats(){
  const b=state.brain, r=run();
  const activeStreak=Daily.ordinal(r.day)-Daily.ordinal(b.last)<=1?b.streak:0;
  show('Daily challenge',
    '<p class="dailySummary">'+b.wins+' solved · '+activeStreak+'-day streak</p>'+
    '<div class="inset"><b>How difficulty works</b><p>A first-try solve without hints raises the next level. Two solves with a single hint or retry can do the same. Two hints or two distinct mistakes hold it steady. Revealing the solution or missing three different ways lowers it.</p><p>Both story and daily puzzles count. There’s no time limit.</p></div>'+
    '<p>Today’s level stays fixed. A new puzzle arrives at local midnight.</p>'+
    '<button id="back" class="gold wide">Back to challenge</button><button class="textBtn" id="storyMode">Return to story</button>',
    dayLabel(r.day)+' · Level '+r.tier+' of 5');
  $('back').onclick=close;
  $('storyMode').onclick=()=>switchMode(false);
}
function dailyResults(){
  const b=state.brain, r=b.today;
  const attempts=r.misses.length===0?'First try':r.misses.length===1?'One retry':r.misses.length===2?'Two retries':'Three or more retries';
  const help=['no hints','one hint','two hints','solution viewed'][r.hints];
  show('Daily solved',
    '<p class="dailySummary">'+attempts+' · '+help+'</p>'+
    '<div class="inset"><b>How it works</b><p>'+p.why+'</p></div>'+
    '<p>Your streak is '+b.streak+(b.streak===1?' day.':' days.')+' Your next challenge is currently level '+Daily.level(b.score)+' of 5. It unlocks at local midnight.</p>'+
    '<button class="gold wide" id="next">Return to story</button><button class="textBtn" id="levelInfo">How difficulty works</button>',
    dayLabel(r.day)+' · Level '+r.tier+' of 5');
  $('next').onclick=()=>switchMode(false);
  $('levelInfo').onclick=dailyStats;
}
function checkDay(){
  Weekly.refresh();
  if(dialog.open||Entrance.moving||!$('arrival').hidden)return;
  if(isDaily()&&run().day!==Daily.dateKey())draw();
  else dailyNavigation();
}
function scheduleDay(){
  const next=new Date();next.setHours(24,0,0,0);
  setTimeout(()=>{checkDay();scheduleDay()},Math.max(1000,next-Date.now()+50));
}
dialog.addEventListener('close',checkDay);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)checkDay()});
window.addEventListener('focus',checkDay);
scheduleDay();
draw();

// CSS supplies the ink contrast from the first frame, even before the art is decoded.
const sheet=new Image();
sheet.onerror=()=>document.documentElement.classList.add('plain-paper');
const artURL=getComputedStyle(document.documentElement).getPropertyValue('--parchment').trim().match(/^url\(["']?(.+?)["']?\)$/);
if(artURL)sheet.src=artURL[1];
else document.documentElement.classList.add('plain-paper');
if(document.fonts)document.fonts.load('600 20px Pen').catch(()=>document.documentElement.classList.add('plain-ink'));
