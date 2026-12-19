'use strict';
// The lost logbook is a parallel investigation. Story progress opens destinations.
// No visit, item, or failed attempt here changes a story answer or daily score.
const Rooms=(()=>{
  const el=id=>document.getElementById(id);
  const stage=el('arrival');
  const rooms=[
    {art:'shore',title:'The lighthouse shore',at:0,
      intro:'A little tin is wedged in the cottage wall. Three marks along the shore will open it.',
      goal:'postcard',spots:[
        ['beacon','Beacon',9,31],['surf','Tide pool',35,79],['moon','Moon',87,21],['tin','Cottage',88,69]
      ]},
    {art:'office',title:'The keeper’s study',at:1,
      intro:'A ship is signalling across the bay. Read its call and reply with Ada’s lamp.',
      goal:'scope',spots:[
        ['ship','Ship',55.8,32],['ledger','Signal book',68.4,55],['cup','Teacup',39.9,56],['lamp','Lamp',29.5,45]
      ]},
    {art:'cabin',title:'The navigator’s cabin',at:5,
      intro:'A glint of brass catches your eye below the helm. Something heavy has slipped between the boards.',
      goal:'cog',spots:[
        ['lantern','Lantern',34,28],['rope','Rope',27,55],['helm','Helm',50.8,46.5],['chest','Sea chest',73,56]
      ]},
    {art:'belfry',title:'The bell chamber',at:10,
      intro:'The great bell is silent. A tiny key hangs inside its rim, well beyond your reach.',
      goal:'key',spots:[
        ['bell','Bell',36,31],['score','Score',31,57],['pendulum','Pendulum',51.5,60],['gears','Gears',68,39]
      ]},
    {art:'vault',title:'The flooded stacks',at:15,
      intro:'Seawater is seeping into the map vault. Save the missing logbook before the ink washes away.',
      goal:'log',spots:[
        ['sphere','Globe',30,40],['door','Vault',50,36],['valve','Valve',67.5,41],['box','Box',50,62]
      ]},
    {art:'glasshouse',title:'The salt glasshouse',at:5,
      intro:'Mara’s field journal has a curious lock. Trace three watering instructions through the glasshouse.',
      goal:'swallow',spots:[
        ['cage','Birdcage',26,41],['window','Swallow',50,25],['lilies','Lilies',72,43],['journal','Journal',50,63]
      ]},
    {art:'observatory',title:'The tide observatory',at:10,
      intro:'The last telegram from the night of the flood is caught in a machine that tracks sea and sky.',
      goal:'telegram',spots:[
        ['tide','Tide dial',28.5,48],['stars','Telescope',49,31],['crescent','Moon',69,28],['radio','Telegraph',56,62]
      ]}
  ];
  const objects={
    swallow:['Paper swallow','A folded swallow slips from the spine. Pinholes dot its wings. Mara wrote “Lay me across the last telegram.”','Sun'],
    telegram:['Telegram','The paper reads “SECOND LINE IN SERVICE.” Below Mara’s signature is a jumble of letters the size of a folded bird.','Star'],
    postcard:['Postcard','The first keeper and her daughter on the steps. The child is holding a tiny brass telescope. On the back, “For Ada, who always looks twice.”','Moon'],
    lens:['Smoked lens','A dark glass disc from under the teacup. It needs a tube to focus the light.','Sun'],
    tube:['Brass tube','A hollow telescope from the lamp base. A small circle of glass is missing.','compass'],
    scope:['Spyglass','The lens cuts through glare. Try it on the lantern in the navigator’s cabin.','scope'],
    line:['Sea line','A sailor’s line, long enough to reach below the floorboards. Tie something to the end.','Wave'],
    hook:['Iron hook','A little steel hook from the sea chest. Thread a line through its eye.','Anchor'],
    grapple:['Grapnel','Lower this hooked line through the open grate beneath the helm.','Anchor'],
    course:['Bearings','The cabin lantern revealed a course. West, North, East, South.','compass'],
    grate:['Open grate','The helm released the grate. A little wheel lies in the bilge.','open'],
    cog:['Brass cog','A wheel from the bilge. A tiny bell is engraved between two teeth.','gear'],
    ticking:['Clock repaired','The clock turns again. The pendulum tells you which way to read the score.','gear'],
    key:['Tide key','A small key from the bell. Its bow is shaped like the ship on the archive box.','key'],
    plate:['Seal plate','The three seals fit here. Turn the valve to the Wave’s number. The globe gives the order.','Star'],
    drained:['Dry vault','The valve drained the lock. A brass panel waits for three seals.','Wave'],
    log:['Keeper’s log','“We kept no list of wrecks. We wrote down every life we brought home.” Beneath the last entry, two names are pencilled in — Kit and Ben.','book']
  };
  const recipes={scope:['lens','tube'],grapple:['line','hook']};
  // Explicit prerequisites also keep a partial or damaged import playable.
  const requires={
    course:['scope'],grate:['course'],cog:['grate','grapple'],ticking:['cog'],
    key:['ticking'],plate:['key'],drained:['plate'],log:['drained']
  };
  const loot=[['postcard'],['lens','tube','scope'],['line','hook','grapple','course','grate','cog'],
    ['ticking','key'],['plate','drained','log'],['swallow'],['telegram']];
  const codes=[['.--','Fog ahead','--.'],['-..','Pilot needed','.-.'],['..-','Clear passage','...']];
  const seals=puzzles.filter(q=>q.seal).map(q=>q.seal.split(' '));
  const trials={
    tin:{symbols:['Star','Moon','Wave'],solution:'201',prize:'postcard',verb:'Open tin',
      task:'From the water to the sky, press the three marks in order.',retry:'Begin at the tide pool. The moon is highest.'},
    lamp:{symbols:['Short','Long'],solution:codes[1][2].replaceAll('.','0').replaceAll('-','1'),prize:'tube',verb:'Signal',
      task:'Reply to the ship with three flashes.',retry:'The ship repeats its call. Look across to the Reply column.'},
    helm:{symbols:['N','E','S','W'],solution:'3012',prize:'grate',verb:'Steer',
      task:'Set four bearings in the order shown by the lantern.',retry:'Follow the lantern from left to right, starting west.'},
    bell:{symbols:['Low','Mid','High'],solution:'2010',prize:'key',verb:'Chime',
      task:'Play four notes. Check the score and the pendulum.',retry:'Read the score from the star end, right to left.'},
    door:{symbols:seals.map(s=>s[0]),solution:seals.map((_,i)=>i).sort((a,b)=>seals[a][1]-seals[b][1]).join(''),
      prize:'log',verb:'Open vault',task:'Set the three seals in the order on the globe.',retry:'Use the numbers, from smallest to largest.'}
  };
  const info=()=>state.inquiry;
  const have=id=>info().items.includes(id);
  const unlocked=i=>rooms[i].at<=state.index+Number(state.solved);
  let current=0,selected=null,visit={},stopAudio=null,animations=[];
  function restore(raw,count=0){
    const list=k=>Array.isArray(raw?.[k])?raw[k]:[];
    const items=[],seen=[],drafts={};
    rooms.forEach(({at,spots},i)=>{
      if(at>count)return;
      for(const id of loot[i]){
        if(list('items').includes(id)&&(recipes[id]||requires[id]||[]).every(part=>items.includes(part)))items.push(id);
      }
      for(const [id] of spots){
        if(list('seen').includes(id))seen.push(id);
        const t=trials[id],v=raw?.drafts?.[id];
        if(typeof v==='string'&&((id==='journal'&&/^[0-4]{3}$/.test(v))||
            (id==='radio'&&/^[0-7]{3}$/.test(v))))drafts[id]=v;
        if(t&&typeof v==='string'&&v.length<=t.solution.length&&/^\d+$/.test(v)&&
           [...v].every(d=>Number(d)<t.symbols.length))drafts[id]=v;
      }
    });
    // Keep the order in which the player found evidence across loads and transfers.
    for(const [keys,field] of [[items,'items'],[seen,'seen']]){
      keys.sort((a,b)=>list(field).indexOf(a)-list(field).indexOf(b));
    }
    const gauge=raw?.gauge;
    return {items,seen,drafts,gauge:Number.isInteger(gauge)&&gauge>=0&&gauge<=9?gauge:0};
  }
  function collect(id){
    if(have(id))return;
    info().items.push(id);
    save();
    play('good');
    sync();
    if(!stage.hidden&&!dialog.open&&state.motion){
      const source=stage.querySelector('[aria-pressed="true"][data-spot]');
      if(!source)return;
      const from=source.getBoundingClientRect(),to=el('roomBag').getBoundingClientRect();
      const coin=document.createElement('span');
      coin.className='evidenceToken';
      coin.innerHTML=icon(objects[id][2]);
      stage.appendChild(coin);
      const x=from.left+from.width/2,y=from.top+from.height/2;
      coin.animate([
        {transform:`translate(${x}px,${y}px) scale(.3)`,opacity:0},
        {transform:`translate(${x}px,${y-48}px) scale(1.25)`,opacity:1,offset:.32},
        {transform:`translate(${to.left+to.width/2}px,${to.top+20}px) scale(.5)`,opacity:0}
      ],{duration:880,easing:'ease-in-out'}).onfinish=()=>coin.remove();
    }
  }
  function sync(){
    if(stage.hidden)return;
    el('roomBag').innerHTML=icon('bag')+'Inventory'+(info().items.length?' <span>'+carried().length+'</span>':'');
    el('roomAudio').innerHTML=icon(state.sound?'sound':'mute');
    el('roomAudio').setAttribute('aria-label',state.sound?'Mute sounds':'Enable sounds');
    stage.classList.toggle('drained',have('drained'));
    stage.classList.toggle('repaired',have('ticking'));
    stage.querySelectorAll('[data-spot]').forEach(b=>{
      b.classList.toggle('visited',info().seen.includes(b.dataset.spot));
      b.setAttribute('aria-pressed',b.dataset.spot===selected);
    });
  }
  // An isolated Web Audio bus for each room. Never leave a loop running off screen.
  function ambient(){
    stopAudio?.();stopAudio=null;
    if(!state.sound||stage.hidden||document.hidden||!soundContext)return;
    try{
      const ctx=soundContext,bus=ctx.createGain(),start=ctx.currentTime;
      bus.gain.setValueAtTime(0,start);bus.gain.linearRampToValueAtTime(1,start+1.3);
      bus.connect(ctx.destination);
      const sources=[];
      function loop(source){source.start();sources.push(source)}
      stopAudio=()=>{bus.disconnect();for(const s of sources)s.stop()};
      const buffer=ctx.createBuffer(1,ctx.sampleRate*4,ctx.sampleRate);
      const samples=buffer.getChannelData(0);
      for(let i=0;i<samples.length;i++)samples[i]=Math.random()*2-1;
      const noise=ctx.createBufferSource(),filter=ctx.createBiquadFilter(),level=ctx.createGain();
      noise.buffer=buffer;noise.loop=true;
      filter.frequency.value=[720,260,1400,300,530,910,410][current];
      level.gain.value=[.065,.042,.046,.021,.046,.033,.04][current];
      noise.connect(filter).connect(level).connect(bus);loop(noise);
      const swell=ctx.createOscillator(),amount=ctx.createGain();
      swell.frequency.value=[.14,.19,.09,.12,.21,.25,.16][current];amount.gain.value=level.gain.value*.65;
      swell.connect(amount).connect(level.gain);loop(swell);
      // A quiet suspended chord. Each location has a different tonal centre.
      const root=[98,110,82.41,146.83,130.81,164.81,123.47][current];
      for(const [ratio,rate] of [[1,.081],[1.5,.113],[2.25,.047]]){
        const voice=ctx.createOscillator(),tremolo=ctx.createOscillator();
        const volume=ctx.createGain(),depth=ctx.createGain();
        voice.frequency.value=root*ratio;
        volume.gain.value=.009/ratio;
        depth.gain.value=.008/ratio;
        tremolo.frequency.value=rate;
        tremolo.connect(depth).connect(volume.gain);
        voice.connect(volume).connect(bus);loop(voice);loop(tremolo);
      }
      if((current===3&&have('ticking'))||current===4){
        const tick=ctx.createBufferSource(),chime=ctx.createBuffer(1,ctx.sampleRate*(current===3?2:4),ctx.sampleRate);
        const wave=chime.getChannelData(0);
        for(const at of (current===3?[0,1]:[.4,2.82,3.06])){
          for(let i=0;i<ctx.sampleRate*.23;i++){
            const t=i/ctx.sampleRate;
            wave[Math.floor(at*ctx.sampleRate)+i]=current===3?
              .045*Math.exp(-90*t)*(samples[i]+Math.sin(t*(at?3500:4900))):
              .034*Math.exp(-21*t)*Math.sin(t*(3640+at*490+3800*t));
          }
        }
        tick.buffer=chime;tick.loop=true;tick.connect(bus);loop(tick);
      }
    }catch{stopAudio?.();stopAudio=null}
  }
  document.addEventListener('visibilitychange',()=>{if(!stage.hidden)ambient()});
  function note(hz,duration=.22){
    if(!state.sound||!soundContext)return;
    try{
      const ctx=soundContext,now=ctx.currentTime;
      for(const ratio of [1,2.01,3.04]){
        const o=ctx.createOscillator(),g=ctx.createGain();
        o.frequency.value=hz*ratio;
        g.gain.setValueAtTime(.0001,now);
        g.gain.exponentialRampToValueAtTime(.08/(ratio*ratio),now+.01);
        g.gain.exponentialRampToValueAtTime(.0001,now+duration);
        o.connect(g).connect(ctx.destination);o.start();o.stop(now+duration+.02);
      }
    }catch{}
  }
  function cancelEffects(){animations.forEach(a=>a.cancel());animations=[]}
  function blink(target,seq,delay=100){
    cancelEffects();
    if(!state.motion)return;
    const light=stage.querySelector('.'+target);
    if(!light)return;
    for(const mark of seq){
      const duration=mark==='-'?700:230;
      animations.push(light.animate([{opacity:0},{opacity:1,offset:.1},{opacity:1,offset:.82},{opacity:0}],{duration,delay}));
      delay+=duration+360;
    }
  }
  function hide(){
    cancelEffects();stopAudio?.();stopAudio=null;
    document.body.classList.remove('arrived');
    stage.hidden=true;
    stage.replaceChildren();
    stage.className='';
    visit={};
  }
  function depart(){
    if(visit.leave)return visit.leave();
    hide();
    el('explore').focus({preventScroll:true});
    window.scrollTo(0,0);
  }
  function open(i,options={}){
    if(!unlocked(i))return;
    visit=options;
    el('inside').replaceChildren();
    document.body.classList.add('arrived');
    stage.hidden=false;
    travel(i);
  }
  function travel(i){
    if(!unlocked(i))return;
    current=i;selected=null;
    const r=rooms[i],landing=visit.landing&&i===1;
    stage.className='room '+r.art;
    stage.setAttribute('aria-label',r.title);
    const label=visit.replay?'Back to game':landing?'Inspect desk':visit.landing?'Continue story':
      visit.arrival&&i===p.chapter+1?['','','Open ballast hatch','Read the clock','Read the directory'][i]:
      state.index===0&&!state.solved?'Return to door':'Back to puzzle';
    stage.innerHTML=`
      <div class="roomArt" aria-hidden="true">
        <div class="picture"></div><div class="weather"></div><div class="shine"></div>
        <div class="needle"></div><div class="shipLight"></div><div class="lampLight"></div>
      </div>
      <div class="roomBar">
        <button class="book" id="places">${icon('compass')}Places</button>
        <div><button class="book" id="roomBag"></button>
        <button class="circle" id="roomAudio"></button>
        <button class="circle" id="roomHelp" aria-label="Investigation help">?</button></div>
      </div>
      <div class="points" role="group" aria-label="Inspect ${r.title}">
        ${r.spots.map(([id,name,x,y])=>`<button class="point" data-spot="${id}" style="--x:${x}%;--y:${y}%"><span>${name}</span></button>`).join('')}
        ${landing?'<button class="desk" aria-label="Inspect the writing desk"><span></span></button>':''}
      </div>
      <div class="roomPanel">
        <div id="discovery" aria-live="polite"></div>
        <div class="roomFoot">
          <button class="gold" id="next">${label}</button>
          ${landing&&state.motion?'<button class="replayWalk" aria-label="Replay entrance" title="Replay entrance">'+icon('reset')+'</button>':''}
        </div>
      </div>`;
    el('next').onclick=depart;
    if(landing){
      stage.querySelector('.desk').onclick=depart;
      if(state.motion)stage.querySelector('.replayWalk').onclick=()=>stepInside(visit.replay);
    }
    el('roomBag').onclick=()=>inventory();
    el('places').onclick=places;
    el('roomHelp').onclick=help;
    el('roomAudio').onclick=()=>{
      state.sound=!state.sound;
      controls();save();play('book');sync();ambient();
    };
    stage.querySelectorAll('[data-spot]').forEach(b=>b.onclick=()=>{
      play();
      const id=b.dataset.spot;
      if(!info().seen.includes(id)){info().seen.push(id);save()}
      selected=selected===id?null:id;
      inspect();
    });
    play('book');ambient();
    inspect();
    if(i===1)blink('shipLight',codes[1][0],850);
    window.scrollTo(0,0);
    stage.querySelector('h2').focus({preventScroll:true});
  }
  document.addEventListener('keydown',e=>{
    if(e.key!=='Escape'||stage.hidden||dialog.open||Entrance.moving)return;
    if(selected){selected=null;inspect()}else depart();
  });
  function places(){
    show('Places',rooms.map((r,i)=>(i===5?'<div class="eyebrow detour">Hidden ending</div>':'')+`<button class="chapter" data-place="${i}" ${unlocked(i)?'':'disabled'}>
      ${icon(!unlocked(i)?'lock':have(r.goal)?'check':'compass')} ${r.title}
      <span class="small">${!unlocked(i)?'After '+r.at:i===current?'Here':'Visit'}</span></button>`).join('')+
      '<p class="small">Solve story puzzles to reach new places. Travelling keeps your current answer.</p>','Chart of the cove');
    el('inside').querySelectorAll('[data-place]').forEach(b=>b.onclick=()=>{close();travel(+b.dataset.place)});
  }
  function lead(){
    if(!stage.hidden&&current===5&&!have('swallow'))return 'The cage gives the ivy count, the lilies give their own, and the window gives the fern count. Each control waters two plants.';
    if(!stage.hidden&&current===6&&!have('telegram'))return 'Read the tide dial first. Each tap turns a pointer one eighth of a circle clockwise. The moon and telescope tell you how far to turn.';
    if(!stage.hidden&&current>=5)return have('swallow')&&have('telegram')?'Both pieces are safe. Show them to Ada at the end of the story.':'Find the other half of Mara’s message in the '+(have('swallow')?'observatory.':'glasshouse.');
    if(!unlocked(1))return 'Turn the brass dials on the lighthouse door to reach the study. The tin on shore is a separate keepsake.';
    if(!have('lens'))return 'In the study, look under the saucer for a piece of dark glass.';
    if(!have('tube'))return 'Match the ship’s flashes with the signal book and send the reply from the study lamp.';
    if(!have('scope'))return 'Fit the smoked lens into the brass tube in your inventory.';
    if(!unlocked(2))return 'Finish the lighthouse case to take your spyglass aboard the ship.';
    if(!have('course'))return 'Look through your spyglass at the lantern in the navigator’s cabin.';
    if(!have('grate'))return 'Follow the four bearings at the helm to open the grate.';
    if(!have('grapple'))return 'Check the rope and sea chest. Combine a line with the hook in your inventory.';
    if(!have('cog'))return 'Go back to the helm and lower your grapnel through the grate.';
    if(!unlocked(3))return 'Finish the ship case to reach the bell chamber.';
    if(!have('ticking'))return 'Repair the gears in the bell chamber with the brass cog.';
    if(!have('key'))return 'Check the pendulum for the starting mark. Play the score at the bell.';
    if(!unlocked(4))return 'Finish the clocktower case to reach the archive.';
    if(!have('plate'))return 'Use the tide key on the box in the flooded stacks.';
    if(!have('drained'))return 'Set the valve to the number on your Wave seal.';
    if(!have('log'))return 'Read the globe and arrange the seals at the vault.';
    return 'The logbook is safe. Its final page is in your inventory.';
  }
  function help(){
    show(current>=5?'Mara’s message':'The lost logbook',(current>=5?'<p>Collect both pieces to open a new reply to Ada at the sea gate.</p>':'<p>Ada’s rescue log vanished in the flood. Trace its path through the four rooms. This investigation is optional.</p>')+
      '<div class="inset"><b>Next lead</b><p>'+lead()+'</p></div>'+
      '<p>Inspect glowing markers to find evidence. Select two objects in Inventory to combine them. Visit earlier rooms through Places. Use the gold button to resume the main story.</p>'+
      (visit.landing?'<details><summary>How the lock opened</summary><p>'+puzzles[0].why+'</p></details>':'')+
      '<button class="gold wide" id="returnRoom">Back to room</button>','Field guide');
    el('returnRoom').onclick=close;
  }
  function carried(){
    return info().items.filter(id=>!Object.entries(recipes).some(([tool,parts])=>have(tool)&&parts.includes(id)));
  }
  function inventory(back){
    const chosen=[];
    function redraw(message=''){
      const items=carried();
      show('Inventory',`<div class="inset"><b>Next lead</b><p>${lead()}</p></div>
        ${items.length?`<div class="pack">${items.map(id=>{
          const [title,,glyph]=objects[id];
          return `<button data-item="${id}" aria-pressed="${chosen.includes(id)}">${icon(glyph)}${title}</button>`;
        }).join('')}</div>`:'<p>Explore a room to collect evidence.</p>'}
        <div id="itemInfo" role="status"></div>
        ${items.length>1?'<button class="gold wide" id="combine">Combine</button>':''}
        <button class="textBtn" id="putAway">${back?'Back to casebook':'Back to room'}</button>`,
        'The lost logbook · '+rooms.slice(1,5).filter(r=>have(r.goal)).length+' of 4');
      const update=msg=>{
        el('itemInfo').textContent=msg||(chosen.length===1?objects[chosen[0]][1]:chosen.length===2?
          chosen.map(id=>objects[id][0]).join(' + '):items.length?'Select a find to examine it, or two to combine.':'');
        if(el('combine'))el('combine').disabled=chosen.length!==2;
      };
      update(message);
      el('inside').querySelectorAll('[data-item]').forEach(b=>b.onclick=()=>{
        const item=b.dataset.item;
        const index=chosen.indexOf(item);
        if(index!==-1)chosen.splice(index,1);
        else{if(chosen.length===2)chosen.shift();chosen.push(item)}
        el('inside').querySelectorAll('[data-item]').forEach(btn=>btn.setAttribute('aria-pressed',chosen.includes(btn.dataset.item)));
        update();play();
      });
      if(el('combine'))el('combine').onclick=()=>{
        const tool=Object.keys(recipes).find(k=>recipes[k].every(v=>chosen.includes(v)));
        if(!tool)return update('Those don’t fit together. Select a different pair.');
        collect(tool);chosen.length=0;
        if(!stage.hidden)inspect();
        redraw(objects[tool][0]+' assembled. '+objects[tool][1]);
      };
      el('putAway').onclick=back||close;
    }
    redraw();
  }
  function panel(title,content,kicker=rooms[current].title){
    el('discovery').innerHTML=`<div class="eyebrow">${kicker}</div><h2 tabindex="-1">${title}</h2>${content}`;
  }
  function textPanel(title,text,kicker){
    panel(title,'<p>'+text+'</p>',kicker);
  }
  function award(id,story){
    const [title,desc]=objects[id];
    panel(title,'<p>'+ (story||desc)+'</p><button class="found" id="viewFind">'+icon('bag')+'View inventory</button>','Evidence collected');
    el('viewFind').onclick=()=>inventory();
  }
  function use(title,text,label,prize){
    if(have(prize))return award(prize);
    panel(title,`<p>${text}</p><button class="roomAction" id="useItem">${label}</button>`);
    el('useItem').onclick=()=>{
      collect(prize);
      if(prize==='ticking')ambient();
      inspect();
      stage.querySelector('h2').focus({preventScroll:true});
    };
  }
  const flashes=code=>'<span class="flashes" role="img" aria-label="'+[...code].map(s=>s==='-'?'long':'short').join(', ')+'">'+
    [...code].map(s=>'<i class="'+(s==='-'?'long':'')+'"></i>').join('')+'</span>';
  function marks(name){
    return ['Moon','Star','Bell','Wave'].includes(name)?icon(name):name;
  }
  function sealsText(){
    return '<div class="sealList">'+seals.map(([s,n])=>'<span>'+icon(s)+s+' '+n+'</span>').join('')+'</div>';
  }
  // Four input styles use the same editable, persistent sequence and undo behavior.
  function trial(title,id){
    const {symbols,solution,prize,verb,task,retry}=trials[id];
    if(have(prize))return award(prize);
    const drafts=info().drafts;
    let input=drafts[id]||'';
    panel(title,(id==='door'?sealsText():'')+
      `<div class="sequence"><div id="entered"></div>
       <button class="circle" id="removeMark" aria-label="Undo last mark">${icon('reset')}</button></div>
       <div class="keys">${symbols.map((name,i)=>`<button data-mark="${i}" aria-label="${name}">${marks(name)}</button>`).join('')}
       <button id="sendMark">${verb}</button></div><p id="prompt" role="status"></p>`);
    const keys=[...stage.querySelectorAll('[data-mark]')];
    const update=message=>{
      if(input)drafts[id]=input;
      else delete drafts[id];
      el('entered').innerHTML=[...solution].map((_,i)=>{
        const value=symbols[input[i]];
        return '<span>'+(value?marks(value):'·')+'</span>';
      }).join('');
      el('entered').setAttribute('aria-label',[...input].map(i=>symbols[i]).join(', ')||'Empty');
      el('entered').setAttribute('role','img');
      if(id==='helm')stage.style.setProperty('--bearing',((Number(input.at(-1))||0)*90)+'deg');
      keys.forEach(b=>b.disabled=input.length===solution.length);
      el('removeMark').disabled=!input;
      el('sendMark').disabled=input.length!==solution.length;
      el('prompt').textContent=message||task;
    };
    keys.forEach((b,i)=>b.onclick=()=>{
      input+=i;
      if(id==='bell')note([294,370,494][i],1.3);
      else if(id==='lamp')note(430,i ? .45 : .14);
      else play('dial');
      update();save();
      if(input.length===solution.length)el('sendMark').focus({preventScroll:true});
    });
    el('removeMark').onclick=()=>{input=input.slice(0,-1);update();save();play()};
    el('sendMark').onclick=()=>{
      if(id==='lamp')blink('lampLight',input.replaceAll('0','.').replaceAll('1','-'));
      if(input!==solution){
        input='';play('bad');update(retry);save();keys[0].focus({preventScroll:true});
        return;
      }
      delete drafts[id];
      collect(prize);
      if(id==='lamp')award(prize,'A lantern dips in thanks. In the lamp base you find the brass body of Ada’s spyglass.');
      else inspect();
      stage.querySelector('h2').focus({preventScroll:true});
    };
    update();
  }
  function gauge(){
    if(!have('plate'))return textPanel('A jammed valve','A thin slot above the dial looks like it takes a metal plate. Check the box.');
    if(have('drained'))return award('drained');
    panel('The tide valve',sealsText()+
      '<div class="keys"><button id="less" aria-label="Turn left">−</button><output id="dial"></output><button id="plus" aria-label="Turn right">+</button><button id="drain">Drain lock</button></div><p id="prompt" role="status">Set the dial to the Wave seal.</p>');
    el('dial').textContent=info().gauge;
    stage.style.setProperty('--bearing',info().gauge*36+'deg');
    const turn=by=>{
      info().gauge=(info().gauge+by+10)%10;
      el('dial').textContent=info().gauge;
      stage.style.setProperty('--bearing',info().gauge*36+'deg');
      el('prompt').textContent='Set the dial to the Wave seal.';
      play('dial');save();
    };
    el('less').onclick=()=>turn(-1);
    el('plus').onclick=()=>turn(1);
    el('drain').onclick=()=>{
      if(info().gauge!==Number(seals.find(s=>s[0]==='Wave')[1])){
        play('bad');el('prompt').textContent='The pipe shudders. Check the number beside the Wave.';return;
      }
      collect('drained');inspect();
      stage.querySelector('h2').focus({preventScroll:true});
    };
  }
  // The two annexes share three persistent dials. The journal controls are coupled.
  function mechanism(garden){
    const id=garden?'journal':'radio',prize=garden?'swallow':'telegram';
    if(have(prize))return award(prize);
    const values=(info().drafts[id]||'000').split('').map(Number);
    const names=garden?['Ivy','Lily','Fern']:['Wave','Moon','Star'];
    const bearings=['N','NE','E','SE','S','SW','W','NW'];
    const instruction=garden?'Water a plant and its neighbour on the right. Fern also waters Ivy. After 4 comes 0.':
      'Tap to turn 45° clockwise. Match all three instruments.';
    panel(garden?'Water the specimens':'Align the pointers',
      '<div class="instruments">'+names.map((name,i)=>'<button data-control="'+i+'"><span>'+name+'</span>'+
        '<div class="reading"></div></button>').join('')+'</div><p id="prompt" role="status"></p>'+
        '<div class="keys"><button id="clearDials">Reset</button><button id="tryDials">'+(garden?'Open journal':'Receive')+'</button></div>');
    function update(){
      stage.querySelectorAll('[data-control]').forEach((b,i)=>{
        const n=values[i],label=garden?n:bearings[n];
        b.setAttribute('aria-label',names[i]+' '+label);
        b.querySelector('.reading').innerHTML=(garden?'<span class="drops">'+[1,2,3,4].map(k=>'<i class="'+(k<=n?'full':'')+'"></i>').join('')+'</span>':
          '<span class="bearing" style="--turn:'+n*45+'deg">↑</span>')+'<b>'+label+'</b>';
      });
      el('prompt').textContent=instruction;
    }
    function record(){
      info().drafts[id]=values.join('');
      update();save();play('dial');
    }
    stage.querySelectorAll('[data-control]').forEach((b,i)=>b.onclick=()=>{
      values[i]=(values[i]+1)%(garden?5:8);
      const next=(i+1)%3;
      if(garden)values[next]=(values[next]+1)%5;
      record();
    });
    el('clearDials').onclick=()=>{values.fill(0);record()};
    el('tryDials').onclick=()=>{
      if(values.join('')!==(garden?'343':'137')){
        el('prompt').textContent=garden?'The clasp holds. Check the counts at the cage, lilies and swallow.':'Only static. Start from the tide dial, then set the moon and star.';
        play('bad');return;
      }
      delete info().drafts[id];
      collect(prize);inspect();
      stage.querySelector('h2').focus({preventScroll:true});
    };
    update();
  }
  function inspect(){
    cancelEffects();sync();
    stage.classList.toggle('steering',selected==='helm'&&have('course')&&!have('grate'));
    stage.classList.toggle('turning',selected==='valve'&&have('plate')&&!have('drained'));
    const r=rooms[current];
    if(!selected){
      const done=have(r.goal);
      textPanel(r.title,done?lead():r.intro,done?'Investigation complete':current===0?'Sundial Beach':current>=5?'Mara’s message':cases[current-1].name);
      return;
    }
    switch(selected){
      case 'cage':return textPanel('A cage full of ivy','In place of a bird, ivy trails over the perch. Three drops are cut into its copper label.');
      case 'window':return textPanel('A bird of blue glass','The swallow carries a fern frond in its beak. Three glass raindrops hang from the frond.');
      case 'lilies':return textPanel('A thirsty bloom','Four drops are painted on the lily pot. A little arrow on the rim points to a drawing of a fern.');
      case 'journal':return mechanism(true);
      case 'tide':return textPanel('The tide rises','The needle on the tide dial points northeast. Set the Wave pointer to match it.');
      case 'crescent':return textPanel('A silver crescent','“The Moon leads the Wave by a quarter turn clockwise.” A compass rose is stamped into the metal.');
      case 'stars':return textPanel('Through the telescope','The guide star lies exactly opposite the Moon on the instrument’s compass.');
      case 'radio':return mechanism(false);
      case 'beacon':
        return textPanel('A star in the glass','Halfway up the cliff, a star is cut into the lantern glass. Its light sweeps over the water.');
      case 'surf':
        return textPanel('A wave in stone','A wave is carved into a stone at the waterline. Above it, two more marks line the shore.');
      case 'moon':
        return textPanel('The highest mark','A crescent is painted inside the moon on the keeper’s chart.');
      case 'tin':return trial('The cottage tin','tin');
      case 'ship':
        panel('Three flashes','<p>The ship repeats its call through the mist.</p><div class="call">'+flashes(codes[1][0])+' Long, short, short</div>'+
          (state.motion?'<button class="found" id="watch">Watch again</button>':''));
        blink('shipLight',codes[1][0]);
        if(el('watch'))el('watch').onclick=()=>blink('shipLight',codes[1][0]);
        return;
      case 'ledger':
        panel('The keeper’s code','<table class="ledger"><thead><tr><th>Ship</th><th>Meaning</th><th>Reply</th></tr></thead><tbody>'+
          codes.map(([call,msg,reply])=>'<tr><td>'+flashes(call)+'</td><td>'+msg+'</td><td>'+flashes(reply)+'</td></tr>').join('')+
          '</tbody></table><p class="legend">Dot = short flash · Line = long flash</p>');
        return;
      case 'cup':return use('Under the saucer','The tea is still warm. A dark glass disc rests on a note. “If the crew calls for a pilot, tell them I’m on my way.”','Take smoked lens','lens');
      case 'lamp':return trial('Send a reply','lamp');
      case 'lantern':
        if(!have('scope'))return textPanel('An unreadable course','Letters shimmer behind the glare. Assemble the spyglass in the keeper’s study to read them.');
        return use('Four bearings','The spyglass fits a bracket on the lantern. The lens should cut the glare.','Use spyglass','course');
      case 'chest':return use('Beneath the blue cloth','A little hook is caught in the navigator’s coat. It could lift something out of reach.','Take iron hook','hook');
      case 'rope':return use('A sailor’s knot','One end trails through the scuppers. The other is tied in a neat bowline.','Take sea line','line');
      case 'helm':
        if(!have('course'))return textPanel('A locked helm','Four directions are scratched around the hub. A sketch of a lantern points to the missing course.');
        if(!have('grate'))return trial('The navigator’s course','helm');
        if(!have('grapple'))return textPanel('An open grate','A brass cog glints below the helm. Find a line and a hook in the cabin and combine them in Inventory.');
        return use('The bilge','A little brass wheel lies just beyond your fingertips.','Lower grapnel','cog');
      case 'gears':
        if(!have('cog'))return textPanel('A missing wheel','An empty spindle bears a ship’s crest. Search below the helm in the navigator’s cabin.');
        return use('The missing tooth','The spindle is the same size as the hole in the brass cog.','Fit brass cog','ticking');
      case 'score':
        return panel('A tune in the margin',
          '<div class="staff" aria-hidden="true"><i></i><i></i><i></i><i></i>'+icon('Star')+'</div>'+
          '<p>Low  ·  Mid  ·  Low  ·  High  ✧</p>','Four notes');
      case 'pendulum':
        if(!have('ticking'))return textPanel('A frozen pendulum','A message is hidden behind the bob. Repair the gears to set it swinging.');
        return textPanel('A star on the bob','As the pendulum swings away, you glimpse an inscription. “Start at the star. Play back towards the spine.”');
      case 'bell':
        if(!have('ticking'))return textPanel('The thirteenth bell','The hammers are stuck. A trail of filings leads to the gears.');
        return trial('The keeper’s melody','bell');
      case 'box':
        if(!have('key'))return textPanel('A ship in gold','The ship on the lid has a little bell for a sail. The key must still be up in the bell chamber.');
        return use('The brass box','The tide key fits the lock under the ship. There’s a metal plate inside.','Use tide key','plate');
      case 'valve':return gauge();
      case 'sphere':
        return textPanel('An orbit in brass','“The smallest number rises first. The greatest sets last.” The symbols on the globe match the seals in your Casebook.');
      case 'door':
        if(!have('drained'))return textPanel('The map vault','The lock is underwater. Find the seal plate and drain the mechanism with the red valve.');
        return trial('The missing logbook','door');
    }
  }
  function epilogue(){
    if(!have('log'))return '<p class="small">One mystery remains. Explore the rooms to recover the keeper’s lost logbook.</p>';
    return '<div class="inset"><b>The last entry</b><p>Ada dries the rescued log beside the beacon. Under Kit and Ben’s names she adds yours, in a column headed “Those who came back for us.”</p></div>';
  }
  return {restore,open,hide,inventory,epilogue};
})();
