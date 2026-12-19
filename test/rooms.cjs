// Use the saved game from the start of the archive to revisit every room.
// No access to game state except the public save and in-game controls.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const {chromium}=require('playwright');
const html=fs.readFileSync(process.argv[2]||'Cipher-Cove.html','utf8');
const errors=[];
const original={index:15,answer:'VA',notes:'Keep the key',solved:false,sound:true,motion:true,hints:{},misses:[]};
let browser;
async function open(width,height,initial){
  const p=await browser.newPage({viewport:{width,height},hasTouch:width<1000});
  p.on('pageerror',e=>errors.push(e.message));
  p.setDefaultTimeout(4500);
  await p.evaluate(value=>{
    const store=new Map([['cipher-cove-save-v1',value]]);
    Object.defineProperty(window,'localStorage',{value:{getItem:k=>store.get(k),setItem:(k,v)=>store.set(k,v)}});
  },JSON.stringify(initial));
  await p.setContent(html);
  await p.evaluate(()=>document.fonts.ready);
  return p;
}
const data=p=>p.evaluate(()=>JSON.parse(localStorage.getItem('cipher-cove-save-v1')));
async function play(width,height){
  let p=await open(width,height,{...original,motion:width>1000});
  const start=await data(p);
  const click=sel=>width<1000?p.locator(sel).tap():p.locator(sel).click();
  const spot=name=>click('[data-spot="'+name+'"]');
  const item=name=>click('[data-item="'+name+'"]');
  const travel=async n=>{
    await click('#places');await click('[data-place="'+n+'"]');
    assert.equal(await p.locator('.point:visible').count(),4);
    assert.equal(await p.evaluate(()=>document.body.scrollWidth<=innerWidth),true);
  };
  const owns=async id=>assert.ok((await data(p)).inquiry.items.includes(id),'missing '+id);
  const enter=async codes=>{for(const n of codes)await click('[data-mark="'+n+'"]')};
  const submit=async codes=>{await enter(codes);await click('#sendMark')};
  const use=async (name,loot)=>{await spot(name);await click('#useItem');await owns(loot)};
  const pair=async(a,b,product)=>{
    await click('#roomBag');await item(a);await item(b);await click('#combine');await owns(product);
    assert.equal(await p.locator('[data-item="'+a+'"]').count(),0);
    await click('#close');
  };
  const shot=async name=>{
    if(!process.env.SHOTS)return;
    await p.evaluate(()=>Promise.all(document.getAnimations().filter(a=>a.animationName==='roomEnter').map(a=>a.finished)));
    await p.screenshot({path:process.env.SHOTS+'/room-'+width+'-'+name+'.png',fullPage:true});
  };
  await click('#explore');
  await spot('door');assert.match(await p.innerText('#discovery'),/underwater/);
  await travel(0);await spot('beacon');await spot('moon');await spot('surf');await spot('tin');
  await submit('201');await owns('postcard');
  await travel(1);
  await shot('study');
  await click('#roomAudio');await click('#roomAudio');
  await click('#roomHelp');await click('#returnRoom');
  await use('cup','lens');await spot('ship');await spot('ledger');await shot('book');
  await spot('lamp');await submit('111');
  assert.match(await p.innerText('#prompt'),/repeats/);
  await enter('00');await click('#removeMark');await spot('ledger');
  const partial=await data(p);
  await p.close();
  p=await open(width,height,partial);
  await click('#explore');await travel(1);await spot('lamp');
  assert.equal((await data(p)).inquiry.drafts.lamp,'0');
  await submit('10');await owns('tube');
  await click('#roomBag');await item('postcard');await item('tube');await click('#combine');
  assert.match(await p.innerText('#itemInfo'),/don’t fit/);await click('#close');
  await pair('lens','tube','scope');
  await travel(2);await shot('cabin');
  await use('lantern','course');await spot('helm');await submit('3012');await owns('grate');
  await use('chest','hook');await use('rope','line');await pair('hook','line','grapple');
  await use('helm','cog');
  await travel(3);await shot('bell');
  await spot('bell');assert.match(await p.innerText('#discovery'),/stuck/);
  await use('gears','ticking');await spot('score');await spot('pendulum');await spot('bell');
  await submit('2010');await owns('key');
  await travel(4);await shot('vault');
  await use('box','plate');await spot('sphere');await spot('valve');
  await click('#drain');assert.match(await p.innerText('#prompt'),/shudders/);
  await click('#plus');await click('#plus');await click('#drain');await owns('drained');
  await spot('door');await enter('10');await shot('seals');await submit('2');
  await owns('log');await shot('log');await click('#next');
  const end=await data(p);
  assert.deepEqual({...end,inquiry:start.inquiry},start,'exploring did not change story progress or daily score');
  assert.equal(end.inquiry.seen.length,20);
  assert.equal(await p.inputValue('.wordbox input'),'VA');
  await click('#book');await click('#inventoryTab');await item('log');
  assert.match(await p.innerText('#itemInfo'),/Kit and Ben/);await click('#close');
  await click('#settings');await click('#transfer');const code=await p.inputValue('#out');
  await p.close();p=await open(width,height,null);
  await click('#settings');await click('#transfer');await p.fill('#in',code);await click('#load');await click('#confirm');
  await owns('log');
  assert.deepEqual(await data(p),end);
  await p.close();
  p=await open(width,height,{...end,index:19,answer:'592',solved:false});
  await click('#submit');
  assert.match(await p.innerText('#inside'),/Those who came back for us/);
  await click('#close');
  await click('#settings');await click('#restart');await click('#erase');
  assert.deepEqual((await data(p)).inquiry.items,[]);
  await click('#explore');await click('#places');
  assert.equal(await p.locator('[data-place]:disabled').count(),6);
  await click('#close');await click('#next');
  assert.equal((await data(p)).index,0);
  await p.close();
  console.log(width,'all 20 objects, lockouts, combinations, partial entry, reload, transfer and reset passed.');
}
(async()=>{
  browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH||'/usr/bin/chromium',headless:true});
  try{
    await Promise.all([play(1366,768),play(390,844)]);
    const p=await open(320,568,{...original,index:19,answer:'592',solved:true,inquiry:{items:['log','<i>','tube'],seen:[0,'bogus'],drafts:{lamp:'<',helm:'8'},gauge:-5}});
    const saved=await data(p);
    assert.deepEqual(saved.inquiry,{items:['tube'],seen:[],drafts:{},gauge:0});
    await p.close();
    assert.deepEqual(errors,[]);
  }finally{await browser.close()}
})().catch(e=>{console.error(e,errors);process.exitCode=1});
