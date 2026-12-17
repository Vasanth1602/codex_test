// The four sections of masonry and the hinged slab share a single material.
// Coordinates are measured in the 1536 × 1024 source. All travel is in CSS pixels.
const Entrance=(()=>{
  const el=id=>document.getElementById(id);
  const lobby=el('entrance');
  const masonry=el('masonry'),room=el('study'),west=el('leftStone'),east=el('rightStone');
  const slab=el('slab');
  const sky=el('scene');
  const skip=el('skip'),matte=el('matte');
  const header=document.querySelector('header'),main=document.querySelector('main');
  const pi=Math.PI;
  const ease=t=>t*t*(3-2*t);
  const unit=(t,a,b)=>Math.max(0,Math.min(1,(t-a)/(b-a)));
  let playing=false,frame=0,finish=null,focal=1,stopAudio=null,width=1,height=1;
  function carve(node,left,top,width,height){
    Object.assign(node.style,{
      left:100*left/1536+'%',top:100*top/1024+'%',width:100*width/1536+'%',height:100*height/1024+'%',
      backgroundSize:(1536/width*100)+'% '+(1024/height*100)+'%',
      backgroundPosition:(left?left/(1536-width)*100:0)+'% '+(top?top/(1024-height)*100:0)+'%'
    });
  }
  carve(el('west'),0,0,453,1024);
  carve(el('east'),1081,0,455,1024);
  carve(el('beam'),452,0,630,73);
  carve(el('step'),452,935,630,89);
  carve(slab,452,72,630,864);
  function layout(){
    const w=lobby.clientWidth,h=lobby.clientHeight;
    if(!w||!h)return;
    width=Math.max(w,Math.min(w*2.12,h*1.6));
    height=h;
    focal=Math.max(w*.65,h*.92);
    lobby.style.setProperty('--outside',width+'px');
    lobby.style.setProperty('--reveal',focal*.17+'px');
    lobby.style.setProperty('--room-width',Math.max(w*1.14,h*1.777)+'px');
    if(!playing)project(0,0,0,0);
  }
  const resize=new ResizeObserver(layout);
  resize.observe(lobby);
  // Project each solid face from the same camera, drawing back to front.
  // Keeping the faces in their own compositing layers avoids depth-sorting
  // holes at the shared jambs in software-rendered and mobile browsers.
  function project(x,y,z,angle){
    const left=width*(452/1536-.5),right=width*(1082/1536-.5);
    const top=height*(72/1024-.5);
    const face=(dx,a)=>'translate('+(-dx)+'px,'+(-top)+'px) perspective('+focal+'px) translate3d('+
      (x+dx)+'px,'+(y+top)+'px,'+z+'px) rotateY('+a+'deg)';
    const scale=focal/Math.max(focal-z,focal*.29);
    const depth=focal/(7*focal-z);
    room.style.transform='translate(-50%,-50%) translate('+(x*depth)+'px,'+(y*depth)+'px) scale('+(5.6*depth)+')';
    masonry.style.transform='translate('+(x*scale)+'px,'+(y*scale)+'px) scale('+scale+')';
    masonry.hidden=z>=focal*.71;
    west.hidden=east.hidden=z>focal*.89;
    if(!west.hidden){
      west.style.transform=face(left,90);
      east.style.transform=face(right,90);
    }
    slab.hidden=z>focal*1.16;
    if(!slab.hidden)slab.style.transform=face(left,angle);
  }
  function show(location){
    lobby.hidden=location!=='door';
    document.body.classList.toggle('outside',location==='door');
    document.body.classList.toggle('inside',location==='study');
    sky.classList.toggle('study',location==='study');
    if(!lobby.hidden)layout();
  }
  const placeholder=document.createElement('div');
  function attachLock(){
    // Put the actual puzzle on the moving face. Its position stays identical on the first frame.
    const board=el('game');
    const rect=board.getBoundingClientRect(),base=slab.getBoundingClientRect();
    // Hold the story and controls in position while they fade out.
    placeholder.style.height=rect.height+parseFloat(getComputedStyle(board).marginTop)+'px';
    board.after(placeholder);
    Object.assign(board.style,{position:'absolute',width:rect.width+'px',left:(rect.left-base.left)+'px',top:(rect.top-base.top)+'px',margin:'0'});
    slab.appendChild(board);
  }
  function detachLock(){
    const board=el('game');
    board.removeAttribute('style');
    placeholder.replaceWith(board);
  }
  function enter({motion,audio,onArrival}){
    if(playing)return;
    if(!motion){onArrival();return}
    playing=true;
    window.scrollTo(0,0);
    layout();
    attachLock();
    header.inert=main.inert=true;
    document.body.classList.add('walking');
    skip.hidden=false;
    skip.focus({preventScroll:true});
    if(audio)try{stopAudio=foley(audio)}catch{}
    const start=performance.now();
    // The far wall reaches its native size after the eye advances 1.4 focal lengths.
    function travel(now){
      const t=(now-start)/1000;
      if(t>=4.15)return finish();
      const swing=ease(unit(t,.33,2.15));
      const stride=unit(t,1.15,4.05),walk=ease(stride);
      const steps=3.25*2*pi*stride;
      const weight=Math.sin(stride*pi);
      const x=(Math.sin(steps*.5)*.009+Math.sin(stride*pi)*.018)*weight*focal;
      const y=Math.cos(steps)*weight*.006*focal;
      const z=(1.4*walk)*focal;
      project(x,y,z,swing*98);
      el('doorShade').style.opacity=.79*swing;
      room.style.opacity=.32+.68*ease(unit(t,.4,2.85));
      matte.style.opacity=(1-ease(unit(t,2.6,4.13)))*ease(unit(t,0,.64));
      frame=requestAnimationFrame(travel);
    }
    finish=()=>{
      if(!playing)return;
      playing=false;
      cancelAnimationFrame(frame);
      if(stopAudio)stopAudio();
      stopAudio=null;
      project(0,0,0,0);
      el('doorShade').style.opacity=room.style.opacity=matte.style.opacity='';
      skip.hidden=true;
      header.inert=main.inert=false;
      document.body.classList.remove('walking');
      detachLock();
      finish=null;
      onArrival();
    };
    frame=requestAnimationFrame(travel);
  }
  skip.onclick=()=>finish?.();
  document.addEventListener('keydown',e=>{
    if(playing&&['Escape','Enter',' '].includes(e.key)){
      e.preventDefault();e.stopImmediatePropagation();
      if(!e.repeat)finish?.();
    }
  },true);
  // Procedural latch, hinge friction, and the muffled heel and toe of three footfalls.
  function foley(ctx){
    const out=ctx.createGain(),start=ctx.currentTime;
    out.gain.value=.72;out.connect(ctx.destination);
    const noise=ctx.createBuffer(1,ctx.sampleRate,ctx.sampleRate);
    const values=noise.getChannelData(0);
    for(let i=0;i<values.length;i++)values[i]=Math.random()*2-1;
    function sound(at,hz,end,duration,peak,type='noise'){
      const time=start+at;
      const envelope=ctx.createGain();
      const source=type==='noise'?ctx.createBufferSource():ctx.createOscillator();
      let tone=source;
      if(type==='noise'){
        source.buffer=noise;source.loop=true;
        tone=ctx.createBiquadFilter();tone.type='lowpass';tone.Q.value=1.5;source.connect(tone);
      }else source.type=type;
      tone.frequency.setValueAtTime(hz,time);
      tone.frequency.exponentialRampToValueAtTime(end,time+duration);
      envelope.gain.setValueAtTime(.0001,time);
      envelope.gain.exponentialRampToValueAtTime(peak,time+Math.min(.06,duration*.07));
      envelope.gain.exponentialRampToValueAtTime(.0001,time+duration);
      tone.connect(envelope);envelope.connect(out);
      source.start(time);source.stop(time+duration+.02);
    }
    sound(0,3600,480,.18,.16);sound(.08,900,240,.36,.22);
    sound(.25,1150,370,.21,.27);sound(.26,960,940,.56,.055,'sine');
    sound(.36,180,70,1.85,.18);
    for(let i=1;i<38;i++){
      const pitch=112+43*Math.sin(i/9)+8*Math.sin(i*3);
      const amp=Math.sin(pi*i/38);
      sound(.42+i*.039,pitch,pitch*.89,.19,.043*amp,'triangle');
      sound(.42+i*.039,pitch*3.02,pitch*2.98,.14,.012*amp,'sine');
    }
    for(const t of [1.6,2.48,3.35]){
      sound(t,108,40,.32,.143,'sine');sound(t,560,105,.35,.19);sound(t+.11,1250,170,.245,.06);
    }
    return ()=>out.disconnect();
  }
  return {show,enter,get moving(){return playing}};
})();
