// A week is a local calendar Monday, independent of timezone and daylight saving.
const Weekly=(()=>{
  const calendar=typeof module==='undefined'?Daily:require('./daily.js');
  const monday=(date=calendar.dateKey())=>{
    const n=calendar.ordinal(date);
    return new Date((n-((n+3)%7+7)%7)*86400000).toISOString().slice(0,10);
  };
  const names=['Iris','Finn','Kit','Ada'];
  const cells=Array.from({length:16},(_,i)=>'ABCD'[i%4]+(1+Math.floor(i/4)));
  const distance=(a,b)=>Math.abs(a.charCodeAt(0)-b.charCodeAt(0))+Math.abs(a[1]-b[1]);
  const stories=[
    ['The empty frame','The portrait of the first keeper has vanished. A watcher hid it in a dry locker before the rain.','The picture is dry. Behind the frame is a tiny painting of the cove before the lighthouse was built.'],
    ['A song for the fog','The foghorn has fallen silent. One watcher stowed its missing reed on the quay.','The reed bears the imprint of a gull’s beak. The watcher rescued it from a nest on the roof.'],
    ['The runaway moon','The brass moon has rolled off the tide clock. Someone carried it to a locker across the harbour.','Inside the moon is a handful of loose screws. A hurried repair had turned the tide clock into a rattle.'],
    ['The last crossing','A ferry ticket stamped thirty years ago turned up last night. A watcher left it in a locker for its owner.','On the back is a marriage proposal in pencil. Underneath, in fresh ink, is a single word. “Yes.”'],
    ['Letters from the deep','A sack of letters came up in a fishing net. A watcher took it to the quay to dry.','Every envelope is addressed to the same house. Its owner has been waiting a decade to hear from her brother.'],
    ['The phantom light','A green light led a boat onto the sand. Someone secured the strange lantern for inspection.','Glowworms fill a glass fishing float. The beach children made a lantern so their father could spot them from the sea.'],
    ['Salt and silver','The silver prize cup is missing from the regatta. A watcher hid it before the protest began.','Two names share the fresh engraving. From the end of the pier the watcher had seen the perfect tie.'],
    ['The uncharted island','A chart showing an island where there is only open sea was left in a locker. Find the witness who put it there.','Held to the light, the chart reveals a ship beneath the island. It marks the silhouette of a wreck at low tide.']
  ];
  const permutations=list=>list.length?list.flatMap(a=>permutations(list.filter(v=>v!==a)).map(rest=>[a,...rest])):[[]];
  const schedules=permutations(names);

  function generate(week){
    const index=(calendar.ordinal(week)-4)/7;
    let seed=(Math.imul(index,2654435761)+131)>>>0;
    function pick(list){
      seed=(Math.imul(seed,1664525)+1013904223)>>>0;
      return list[Math.floor(seed/4294967296*list.length)];
    }
    const [title,intro,ending]=stories[(index%stories.length+stories.length)%stories.length];
    const order=pick(schedules);
    // Keep only clues that shrink the candidate set without giving away the answer in one step.
    function narrow(candidates,rules){
      const all=candidates,clues=[];
      while(candidates.length>1){
        const useful=rules.map(rule=>({...rule,left:candidates.filter(rule.test)})).filter(r=>r.left.length<candidates.length);
        const gentle=useful.filter(r=>r.left.length>1);
        const rule=pick(gentle.length?gentle:useful);
        candidates=rule.left;
        clues.push(rule);
      }
      // A later clue can make an earlier one redundant. Keep just the useful ones.
      for(let i=clues.length-1;i>=0&&clues.length>2;i--){
        const rest=clues.filter((_,j)=>i!==j);
        if(all.filter(value=>rest.every(c=>c.test(value))).length===1)clues.splice(i,1);
      }
      return clues;
    }
    const rules=[];
    for(const [i,a] of order.entries()){
      for(const b of order.slice(i+1)){
        rules.push({text:a+' came before '+b+'.',test:list=>list.indexOf(a)<list.indexOf(b)});
        if(order.indexOf(b)===i+1)rules.push({text:b+' came immediately after '+a+'.',test:list=>list.indexOf(b)===list.indexOf(a)+1});
        if(order.indexOf(b)===i+2)rules.push({text:'One watch separated '+a+' and '+b+'.',test:list=>Math.abs(list.indexOf(a)-list.indexOf(b))===2});
      }
    }
    const watch=narrow(schedules,rules);
    const cell=pick(cells);
    const chart=narrow(cells,cells.filter(c=>c!==cell).map(c=>{
      const d=distance(c,cell);
      return {text:c+' is '+d+(d===1?' step':' steps')+' away.',test:place=>distance(c,place)===d};
    }));
    const steps=order.map((_,i)=>distance('ABCD'[i]+'4',cell));
    const length=pick(steps.filter(d=>d>0&&steps.indexOf(d)===steps.lastIndexOf(d)));
    const person=order[steps.indexOf(length)];
    return {week,title,intro,ending,order,cell,person,watch,chart,length,steps};
  }
  function restore(raw){
    if(!raw||!calendar.validDate(raw.week)||monday(raw.week)!==raw.week)return null;
    const stage=Number.isInteger(raw.stage)&&raw.stage>=0&&raw.stage<=3?raw.stage:0;
    const validName=n=>names.includes(n);
    const order=Array.isArray(raw.order)&&raw.order.length<=4&&raw.order.every(validName)&&
      new Set(raw.order).size===raw.order.length?raw.order:[];
    const wins=Number.isInteger(raw.wins)&&raw.wins>=0&&raw.wins<=1000000?raw.wins:0;
    const last=calendar.validDate(raw.last)&&monday(raw.last)===raw.last?raw.last:'';
    return {week:raw.week,stage,order,cell:cells.includes(raw.cell)?raw.cell:'',
      person:validName(raw.person)?raw.person:'',hint:raw.hint===true,wins,last};
  }
  function open(){
    const week=monday();
    const old=state.weekly;
    if(old?.week!==week){
      state.weekly=restore({week,wins:old?.wins,last:old?.last,stage:old?.last===week?3:0});
      save();
    }
    render(generate(week));
  }
  function refresh(){
    if(dialog.open&&$('weeklyCase')&&state.weekly?.week!==monday())open();
  }
  function render(q){
    const run=state.weekly;
    const {stage}=run;
    const label='Weekly mystery · '+dayLabel(q.week);
    const berths=q.order.map((n,i)=>'<span><b>'+'ABCD'[i]+'4</b> '+n+'</span>').join('');
    const list=clues=>'<ul class="dispatch">'+clues.map(c=>'<li>'+c.text+'</li>').join('')+'</ul>';
    const choices=(values,active)=>values.map(v=>'<button data-pick="'+v+'" aria-pressed="'+active(v)+'">'+v+'</button>').join('');
    let content='',hint='',canSubmit=false,correct=false;
    if(stage===0){
      content='<p>'+q.intro+'</p><p>Rebuild the watch list. Select the four names from earliest to latest.</p>'+
        list(q.watch)+'<div class="watchList">'+choices(names,n=>run.order.includes(n))+'</div>'+
        '<div class="lineup">'+(run.order.join(' → ')||'First · Second · Third · Fourth')+'</div>';
      hint='The first watch belonged to '+q.order[0]+'. Tap a selected name to remove it.';
      canSubmit=run.order.length===4;
      correct=q.order.join()===run.order.join();
    }else if(stage===1){
      content='<p>The watch list is back in order. Find the locker on the quay. Count horizontal and vertical steps only.</p>'+
        list(q.chart)+'<div class="quay">'+choices(cells,c=>c===run.cell)+'</div>';
      hint='Look in column '+q.cell[0]+'. A step along a row counts the same as a step up or down.';
      canSubmit=!!run.cell;
      correct=run.cell===q.cell;
    }else if(stage===2){
      content='<p>Each watcher started at a different berth, in watch order.</p><div class="berths">'+berths+'</div>'+
        '<p>The keeper of the locker walked exactly <b>'+q.length+(q.length===1?' step':' steps')+'</b> to <b>'+q.cell+'</b> by the shortest route. No diagonals. Who was it?</p>'+
        '<div class="watchList">'+choices(names,n=>n===run.person)+'</div>';
      hint='All four start on row 4. Moving to row '+q.cell[1]+' takes '+(4-q.cell[1])+' vertical steps. Count the remaining steps sideways.';
      canSubmit=!!run.person;
      correct=run.person===q.person;
    }else{
      content='<div class="witness">'+Chronicle.portrait(names.indexOf(q.person))+'<div><b>'+q.person+'</b>Locker '+q.cell+'</div></div>'+
        '<p class="discovery">'+q.ending+'</p><details><summary>Review the route</summary><p>'+q.order.map((n,i)=>n+' from '+'ABCD'[i]+'4 took '+q.steps[i]+(q.steps[i]===1?' step':' steps')).join('. ')+'. Only '+q.person+' fits the report.</p></details>'+
        '<p class="small">'+run.wins+' weekly '+(run.wins===1?'case':'cases')+' solved. A new mystery arrives on Monday.</p><button class="gold wide" id="weekDone">Back to game</button>';
    }
    show(q.title,'<div id="weeklyCase"><div class="weekSteps">'+['Watch','Locker','Witness'].map((v,i)=>
      '<span class="'+(i<=stage?'lit':'')+'">'+(stage>i?'✓ ':'')+v+'</span>').join('')+'</div>'+content+
      (stage<3?'<div id="weekFeedback" role="status">'+(run.hint?hint:'')+'</div><div class="weekActions"><button id="weekHint" class="side">Hint</button><button id="weekCheck" class="gold" '+(canSubmit?'':'disabled')+'>'+(stage===2?'Solve case':'Check')+'</button></div>':'')+'</div>',label);
    if(stage===3){$('weekDone').onclick=close;return}
    function change(action){
      if(q.week!==monday())return open();
      const top=dialog.scrollTop,focus=document.activeElement?.id;
      action();save();render(q);
      if(stage===run.stage){
        dialog.scrollTop=top;
        if(focus)$(focus)?.focus({preventScroll:true});
      }
    }
    $('weeklyCase').querySelectorAll('[data-pick]').forEach(b=>b.onclick=()=>{
      const v=b.dataset.pick;
      if(q.week!==monday())return open();
      play();
      change(()=>{
        if(!stage)run.order=run.order.includes(v)?run.order.filter(x=>x!==v):[...run.order,v];
        else if(stage===1)run.cell=v;
        else run.person=v;
      });
      $('weeklyCase').querySelector('[data-pick="'+v+'"]').focus({preventScroll:true});
    });
    $('weekHint').onclick=()=>change(()=>run.hint=!run.hint);
    $('weekCheck').onclick=()=>{
      if(q.week!==monday())return open();
      if(!correct){
        play('bad');
        $('weekFeedback').textContent=['Check the order. Tap a name to remove it, then add it again.','That locker doesn’t match every distance.','Check how far each berth is from the locker.'][stage];
        return;
      }
      play('good');
      change(()=>{
        run.stage++;
        run.hint=false;
        if(run.stage===3&&run.week>run.last){run.wins++;run.last=run.week}
      });
    };
  }
  return {monday,generate,restore,open,refresh};
})();
if(typeof module!=='undefined')module.exports=Weekly;
