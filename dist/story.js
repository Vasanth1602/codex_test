// Decisions sit alongside the original answers. Only the first rescue is scored.
// Replaying conversations never advances a puzzle or rewinds the investigation.
const Chronicle=(()=>{
  const people=['Iris','Finn','Kit','Ada'];
  const scenes=[
    {
      title:'A coat on the rail',place:'Sundial pier',
      line:()=> 'I put Ada’s coat there. She wanted you to find the Marlin. But the bell has started again, and I’ve only got two hands. What do I do?',
      choices:['Wake the crews along the pier.','Set the automatic lamps running.'],
      replies:['I’ll start with the ferry hands. We still know the old knock. Two fast, then one slow.','I’ll prime the oil feed. If you see a row of lights skipping across the water, that’s me.'],
      discovery:'The glasshouse is now open in Explore → Places.'
    },
    {
      title:'The extra stroke',place:'The Marlin',
      line:c=>(c[0]===0?'Iris has half the pier out in their nightshirts.':'Iris lit the old channel lamps. I’d forgotten how far they reach.')+
        ' Listen. That thirteenth stroke came before we saw the flare. The tower knew they were in danger. Who should I send up?',
      choices:['Send a watchman with a handbell.','Send an engineer to trace the cable.'],
      replies:['Old Nell can ring a warning in a gale. She’ll have every window open before the next tide.','I’ll go. I spliced that wire myself. The council paid me to cut it ten years ago.'],
      discovery:'The observatory is now open in Explore → Places.'
    },
    {
      title:'A voice in the pipe',place:'Under the clocktower',
      line:c=>(c[1]===0?'I can hear Nell through the pipe!':'Finn’s got the line working!')+
        ' It’s Kit. Ben and I are trapped with Ada. I found her mother’s drawings. The water itself rings the bell. I can get one thing up this pipe before it floods.',
      choices:['Send the old rescue roster.','Send the plans for the tide alarm.'],
      replies:['Here. Every name on that list belongs to a family with a boat. My grandfather’s first.','Take the dry copy. See the float under the floor? The higher the water, the harder the bell rings.'],
      discovery:'A little brass cylinder lands at your feet. The knocking stops.'
    },
    {
      title:'The last keeper',place:'At the sea gate',
      line:c=>'My mother, Mara, signed the order to silence that bell. Then she hid a second line under the quay. It rang tonight because the archive flooded. It saved us.'+
        (crew(c)?' The pier is full of people ready to take a watch.':' We have enough working parts to rebuild her alarm.')+
        ' What shall we do with her secret?',
      choices:['Tell the whole harbour at dawn.','Keep the secret between the keepers.','Show Ada both halves of the message.']
    }
  ];
  const endings=[
    ['A hundred lanterns','At dawn Iris reads out the names of the volunteers. One by one, the families in the square hang a lantern in a window. By winter there is a light within sight of every stretch of the cove.'],
    ['The night watch','There is no ceremony. Each night another pair of boots appears beside Ada’s at the door. A year later, a child knocks twice quickly and once slowly. “Mum says it’s my turn.”'],
    ['The tide speaks','Finn sets a glass model on the pier. A child pours in a cup of water and the little bell rings. Three towns order alarms before the demonstration is over. Each carries the name of Mara Vale.'],
    ['The invisible line','At low tide you bury the new cable under the quay. The next storm takes the lamps and the tower roof. From somewhere under the cobbles, a bell still rings thirteen times.'],
    ['Two keepers','The pressed swallow fits the blank space on the telegram. Its pinholes pick out a second signature. “Finn,” Ada whispers. “He was only an apprentice.” He kept her mother’s line alive all these years. At first light, Ada hands him the other lighthouse key.']
  ];
  const crew=c=>c.slice(0,3).filter(v=>v===0).length>=2;
  const ending=c=>c[3]===2?4:(crew(c)?0:2)+c[3];
  const has=id=>state.inquiry.items.includes(id);
  const proof=()=>has('swallow')&&has('telegram');
  const completed=()=>state.index+Number(state.solved);
  const story=()=>state.tale;
  function restore(raw,count=0,inquiry={items:[]}){
    const ready=inquiry.items.includes('swallow')&&inquiry.items.includes('telegram');
    const choices=[];
    for(let i=0;i<Math.min(4,Math.floor(count/5));i++){
      const v=raw?.choices?.[i];
      if(v!==0&&v!==1&&!(i===3&&ready&&v===2))break;
      choices.push(v);
    }
    const earned=count===20&&Array.isArray(raw?.earned)?
      [...new Set(raw.earned.filter(i=>Number.isInteger(i)&&i>=0&&i<endings.length&&(i!==4||ready)))]:[];
    if(choices.length===4&&!earned.includes(ending(choices)))earned.push(ending(choices));
    return {choices,earned};
  }
  const portrait=i=>'<span aria-hidden="true" class="portrait face'+i+'"></span>';
  const person=i=>'<div class="witness">'+portrait(i)+'<div><b>'+people[i]+'</b>'+scenes[i].place+'</div></div>';
  const footer=label=>'<button id="proceed" class="wide gold">'+label+'</button>';
  function result(index){
    const [name,body]=endings[index];
    show(name,'<div class="storyEnd">'+portrait(3)+'<p class="discovery">'+body+'</p></div>'+
      '<p class="small">'+story().earned.length+' of 5 endings discovered</p>'+footer('View casebook')+
      '<button class="textBtn" id="seePaths">Review endings and choices</button>','Epilogue · '+(index+1)+' / 5');
    $('proceed').onclick=()=>book();
    $('seePaths').onclick=paths;
  }

  // A pre-dialogue save can be several chapters ahead. Fill in only missing scenes.
  function converse(through,done){
    const c=story().choices;
    if(c.length===4)return result(ending(c));
    const i=Math.min(through,c.length),s=scenes[i];
    if(i<c.length)return reply(i,through,done);
    show(s.title,person(i)+'<p class="discovery">“'+s.line(c)+'”</p>'+
      '<div class="answers">'+s.choices.map((v,k)=>k===2&&!proof()?
        '<p class="lockedLine">'+icon('lock')+' Find the glasshouse and observatory evidence to unlock another reply.</p>':
        '<button class="response" data-reply="'+k+'">'+v+'</button>').join('')+'</div>',
      'Your decision · '+(i+1)+' / 4');
    $('inside').querySelectorAll('[data-reply]').forEach(b=>b.onclick=()=>{
      c.push(+b.dataset.reply);
      if(i===3){
        const id=ending(c);
        if(!story().earned.includes(id))story().earned.push(id);
        save();play('good');result(id);
      }else{
        save();play('book');reply(i,through,done);
      }
    });
  }
  function reply(i,through,done){
    const s=scenes[i],v=story().choices[i];
    const next=i<through?'Speak with '+people[i+1]:done===paths?'Back to decisions':'Next case';
    show(s.title,person(i)+'<p class="yourLine">'+s.choices[v]+'</p><p class="discovery">“'+s.replies[v]+'”</p>'+
      '<p class="small">'+s.discovery+'</p>'+footer(next),'Decision recorded');
    $('proceed').onclick=i===through?done:()=>converse(through,done);
  }
  function paths(){
    const c=story().choices,complete=completed()===20;
    const ready=Math.floor(completed()/5);
    const replay=c.length===4,available=replay||c.length<ready;
    const decisions=scenes.map((s,i)=>'<div class="pathRow">'+(i<ready?portrait(i):icon('lock'))+
      '<div><b>'+(i<ready?people[i]:'Case '+(i+1))+'</b><span>'+
      (i>=ready?'Complete this case':s.choices[c[i]]||'Awaiting your reply')+'</span></div></div>').join('');
    const unlocked=story().earned;
    show('Decisions',decisions+
      (available?footer(replay?'Replay decisions':'Speak with '+people[c.length]):'')+
      (complete?'<p class="small">Replay the four conversations to find other endings. Your puzzle answers, discoveries and medals stay with you.</p>':'')+
      '<div class="eyebrow">Endings · '+unlocked.length+' of 5</div>'+
      endings.map(([name],i)=>'<button data-ending="'+i+'" class="row" '+(unlocked.includes(i)?'':'disabled')+'>'+
        icon(unlocked.includes(i)?'book':'lock')+(unlocked.includes(i)?name:'Ending '+(i+1))+'</button>').join('')+
      '<p class="small">The first three choices decide who keeps the cove safe. Your last reply decides who hears the story.</p>'+
      '<button class="textBtn" id="backBook">Back to casebook</button>','The thirteenth bell');
    if(available)$('proceed').onclick=()=>{
      if(replay){story().choices=[];save()}
      converse(ready-1,paths);
    };
    $('inside').querySelectorAll('[data-ending]').forEach(b=>b.onclick=()=>result(+b.dataset.ending));
    $('backBook').onclick=()=>book();
  }
  const ranks=['Shore scout','Investigator','Detective','Inspector','Keeper of the Cove'];
  function achievements(){
    const n=completed(),wins=state.weekly?.wins||0;
    return [
      ['First light','Enter the lighthouse',n>=1,'open'],
      ['Old salt','Finish the ship case',n>=10,'Anchor'],
      ['Safe passage','Rescue the archivists',n===20,'Wave'],
      ['Beachcomber','Open the tin on shore',has('postcard'),'Moon'],
      ['Inventor','Assemble both tools',has('scope')&&has('grapple'),'gear'],
      ['Archivist','Recover the lost logbook',has('log'),'book'],
      ['Botanist','Find the glasshouse evidence',has('swallow'),'Sun'],
      ['Stargazer','Solve the observatory signal',has('telegram'),'Star'],
      ['On patrol','Solve a daily challenge',state.brain.wins>0,'calendar'],
      ['Harbour sleuth','Close a weekly case',wins>0,'compass'],
      ['Second opinion','Find two different endings',story().earned.length>=2,'Bell'],
      ['All paths home','Find all five endings',story().earned.length===5,'key']
    ];
  }
  function rank(){
    const count=achievements().filter(a=>a[2]).length;
    return {count,name:ranks[Math.floor(count/3)]};
  }
  function medals(){
    const {count,name}=rank();
    show(name,'<div class="rankTrack"><i style="width:'+count/12*100+'%"></i></div>'+
      '<p class="small">'+(count===12?'Highest rank reached.':'Earn '+(3-count%3)+' more to reach '+ranks[Math.floor(count/3)+1]+'.')+'</p>'+
      '<div class="medals">'+achievements().map(([title,desc,won,glyph])=>
        '<div class="medal '+(won?'earned':'')+'">'+icon(glyph)+'<div><b>'+title+'</b><span>'+desc+'</span></div>'+
        (won?icon('check'):icon('lock'))+'<span class="sr">'+(won?'Earned':'Locked')+'</span></div>').join('')+'</div>'+
      footer('Back to casebook'),count+' of 12 achievements');
    $('proceed').onclick=()=>book();
  }
  function buttons(){
    const {name,count}=rank();
    return '<div class="caseLinks"><button id="rank">'+icon('Star')+'<span>'+name+'<small>'+count+' / 12 medals</small></span></button>'+
      '<button id="paths">'+icon('compass')+'<span>Decisions<small>'+story().earned.length+' / 5 endings</small></span></button></div>';
  }
  return {restore,converse,paths,medals,buttons,portrait};
})();
