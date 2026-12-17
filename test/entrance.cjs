// Run against the portable build so both the artwork and game scripts are exercised.
const {chromium}=require('playwright');
const fs=require('node:fs');
const assert=require('node:assert/strict');
const {puzzles}=require('../dist/cases.js');
const html=fs.readFileSync(process.argv[2]||'Cipher-Cove.html','utf8');
const errors=[];
let browser;
async function open(mobile,initial=null,reduced=false){
  const p=await browser.newPage({
    viewport:mobile?{width:390,height:844}:{width:1366,height:768},
    hasTouch:mobile,reducedMotion:reduced?'reduce':'no-preference'
  });
  p.on('pageerror',e=>errors.push(e.message));
  p.setDefaultTimeout(9000);
  await p.evaluate(value=>{
    const store=new Map([['cipher-cove-save-v1',value]]);
    Object.defineProperty(window,'localStorage',{value:{getItem:k=>store.get(k),setItem:(k,v)=>store.set(k,v)}});
  },initial);
  await p.setContent(html);
  await p.evaluate(()=>document.fonts.ready);
  return p;
}
const save=p=>p.evaluate(()=>localStorage.getItem('cipher-cove-save-v1'));
const data=async p=>JSON.parse(await save(p));
async function checkAudio(){
  const p=await open(false);
  await p.keyboard.type(puzzles[0].answer);
  const heard=await p.evaluate(async()=>{
    const ctx=new OfflineAudioContext(1,44100*4,44100);
    ctx.resume=()=>Promise.resolve();
    soundContext=ctx;
    document.querySelector('#submit').click();
    const rendered=await ctx.startRendering();
    const data=rendered.getChannelData(0);
    return [.08,.8,1.6,2.48,3.35].map(t=>{
      const start=Math.round(t*44100);
      return data.subarray(start,start+4410).some(v=>Math.abs(v)>.005);
    });
  });
  assert.deepEqual(heard,[true,true,true,true,true],'latch, hinge and all three footsteps');
  await p.close();
}
async function test(mobile){
  let p=await open(mobile);
  const press=q=>mobile?p.locator(q).tap():p.locator(q).click();
  await press('#submit');
  assert.equal(await p.isVisible('#skip'),false);
  assert.equal(await p.isVisible('#entrance'),true);
  await p.keyboard.type(puzzles[0].answer);
  await press('#submit');
  await p.waitForSelector('#slab #game .brass');
  assert.equal(await p.isVisible('#slab .paper'),true);
  assert.equal(await p.isVisible('#skip'),true);
  const checkpoint=await save(p);
  assert.equal(JSON.parse(checkpoint).solved,true);
  // Wait for the real hinge to turn and the camera to move.
  await p.waitForFunction(()=>{
    const slab=document.querySelector('#slab');
    return /rotateY\(9\d/.test(slab.style.transform)&&
      document.querySelector('#masonry').getBoundingClientRect().height>innerHeight*1.1;
  });
  await p.waitForSelector('#arrival h2');
  assert.equal(await p.isVisible('#skip'),false);
  assert.equal(await p.isVisible('#scene.study'),true);
  assert.equal(await p.locator('#stage #game .brass').count(),1);
  assert.equal(await p.locator('#arrival h2').textContent(),'The keeper’s study');
  await press('#arrival .replayWalk');
  if(mobile)await press('#skip');
  else await p.keyboard.press('Escape');
  await p.waitForSelector('#arrival h2');
  assert.equal(await save(p),checkpoint);
  await press('#arrival .desk');
  assert.equal((await data(p)).index,1);
  await press('.tiles [data-index="0"]');await press('.tiles [data-index="1"]');
  const story=await save(p);
  for(const daily of [false,true]){
    if(daily)await press('#daily');
    const before=await save(p);
    await press('#book');await press('#again');
    await press('#skip');
    assert.equal(await p.locator('#next').textContent(),'Back to game');
    await press('#next');
    assert.equal(await save(p),before);
    if(daily)await press('#daily');
    assert.equal((await data(p)).answer,JSON.parse(story).answer);
    assert.equal(await p.isVisible('#game .tiles'),true);
  }
  await p.close();

  // A browser closed during entry must already have saved the solved lock.
  p=await open(mobile,checkpoint);
  assert.equal(await p.locator('#submit').textContent(),'Enter');
  await press('#submit');await press('#skip');await press('#next');
  assert.equal((await data(p)).brain.score,JSON.parse(checkpoint).brain.score);
  assert.equal((await data(p)).index,1);
  await p.close();
  p=await open(mobile,null,true);
  await p.keyboard.type(puzzles[0].answer);
  await press('#submit');
  assert.equal(await p.isVisible('#skip'),false);
  assert.equal(await p.isVisible('#arrival'),true);
  assert.equal(await p.isVisible('.replayWalk'),false);
  await press('#next');
  assert.equal(await p.isVisible('#game .tiles'),true);
  await p.close();
  console.log((mobile?'Touch':'Desktop')+' entrance, save, replay, skip and reduced motion passed.');
}
(async()=>{
  browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH||'/usr/bin/chromium',headless:true});
  try{await checkAudio();await test(false);await test(true);assert.deepEqual(errors,[])}finally{await browser.close()}
})().catch(e=>{console.error(e,errors);process.exitCode=1});
