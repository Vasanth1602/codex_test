const assert=require('node:assert/strict');
const fs=require('node:fs');
const {chromium}=require('playwright');
const W=require('../dist/weekly.js');
const html=fs.readFileSync(process.argv[2]||'Cipher-Cove.html','utf8');
const errors=[];
const legacy={index:19,answer:'592',notes:'Saved before the storm',solved:false,sound:false,motion:false,hints:{},misses:[]};
const data=p=>p.evaluate(()=>JSON.parse(localStorage.getItem('cipher-cove-save-v1')));
let browser;

async function open(width,height,initial){
  const p=await browser.newPage({viewport:{width,height},hasTouch:width<1000,timezoneId:'America/Los_Angeles'});
  p.on('pageerror',e=>errors.push(e.message));
  p.setDefaultTimeout(5000);
  // Already Monday in UTC. The current local week should still have a few minutes left.
  await p.clock.setFixedTime(new Date('2026-12-28T07:50:00Z'));
  await p.evaluate(value=>{
    const store=new Map([['cipher-cove-save-v1',value]]);
    Object.defineProperty(window,'localStorage',{value:{getItem:k=>store.get(k),setItem:(k,v)=>store.set(k,v)}});
  },JSON.stringify(initial));
  await p.setContent(html);
  await p.evaluate(()=>document.fonts.ready);
  return p;
}
async function play(width,height){
  let p=await open(width,height,legacy);
  const click=sel=>width<1000?p.locator(sel).tap():p.locator(sel).click();
  const pick=v=>click('[data-pick="'+v+'"]');
  const spot=id=>click('[data-spot="'+id+'"]');
  const travel=async i=>{await click('#places');await click('[data-place="'+i+'"]')};
  async function dial(sequence){
    for(const n of sequence)await click('[data-control="'+n+'"]');
  }
  async function reload(){
    const saved=await data(p);
    await p.close();p=await open(width,height,saved);
    assert.deepEqual(await data(p),saved);
  }
  await click('#explore');await travel(5);
  for(const name of ['cage','window','lilies','journal'])await spot(name);
  await dial('0');await click('#tryDials');
  assert.match(await p.innerText('#prompt'),/clasp/);
  await reload();
  await click('#explore');await travel(5);await spot('journal');
  assert.equal((await data(p)).inquiry.drafts.journal,'110');
  await click('#clearDials');await dial('00112');
  assert.equal((await data(p)).inquiry.drafts.journal,'343');
  await click('#tryDials');
  assert.deepEqual((await data(p)).inquiry.items,['swallow']);
  await travel(6);
  for(const name of ['tide','stars','crescent','radio'])await spot(name);
  await click('#tryDials');
  assert.match(await p.innerText('#prompt'),/static/);
  await dial('01112222222');
  assert.equal((await data(p)).inquiry.drafts.radio,'137');
  await click('#tryDials');
  const found=(await data(p)).inquiry;
  assert.equal(found.seen.length,8);
  assert.deepEqual(found.items,['swallow','telegram']);
  assert.deepEqual(found.drafts,{});
  await click('#next');
  await click('#submit');await click('#next');
  const finish=await data(p);
  const endings=new Set(),earned=[];
  for(const [path,id] of [['0111',3],['0100',0],['1001',1],['1010',2],['0102',4]]){
    if(earned.length){await click('#seePaths');await click('#proceed')}
    for(let i=0;i<4;i++){
      assert.equal(await p.innerText('.witness b'),['Iris','Finn','Kit','Ada'][i]);
      await click('[data-reply="'+path[i]+'"]');
      if(i<3)await click('#proceed');
    }
    endings.add(await p.innerText('#dialog-title'));
    earned.push(id);
    const progress=await data(p);
    assert.deepEqual(progress.tale,{choices:[...path].map(Number),earned});
    assert.deepEqual({...progress,tale:finish.tale},finish);
  }
  assert.equal(endings.size,5);
  await click('#proceed');await click('#paths');
  assert.equal(await p.locator('[data-ending]:enabled').count(),5);
  await click('[data-ending="4"]');
  assert.match(await p.innerText('#inside'),/Two keepers/);
  await click('#proceed');await click('#rank');
  assert.equal(await p.locator('.medal').count(),12);
  assert.equal(await p.locator('.medal.earned').count(),7);
  await click('#close');
  const start=await data(p);
  await click('#weekly');
  const q=W.generate('2026-12-21');
  assert.equal(await p.innerText('#dialog-title'),q.title);
  assert.ok(await p.isDisabled('#weekCheck'));
  await click('#weekHint');
  assert.ok((await p.innerText('#weekFeedback')).includes(q.order[0]));
  for(const n of q.order.slice().reverse())await pick(n);
  await click('#weekCheck');
  assert.match(await p.innerText('#weekFeedback'),/Check the order/);
  for(const n of q.order)await pick(n);
  await pick(q.order[0]);await reload();await click('#weekly');
  assert.deepEqual((await data(p)).weekly.order,[q.order[0]]);
  for(const n of q.order.slice(1))await pick(n);
  await click('#weekCheck');
  assert.equal((await data(p)).weekly.stage,1);
  await pick(q.cell);await click('#weekCheck');
  assert.equal((await data(p)).weekly.stage,2);
  await pick(q.person);await click('#weekCheck');
  await click('#weekDone');await click('#weekly');
  assert.equal((await data(p)).weekly.wins,1);
  assert.equal((await data(p)).weekly.stage,3);
  await p.clock.setFixedTime(new Date('2026-12-28T08:00:01Z'));
  await p.evaluate(()=>window.dispatchEvent(new Event('focus')));
  const end=await data(p);
  assert.equal(end.weekly.week,'2026-12-28');
  assert.equal(end.weekly.stage,0);
  assert.equal(end.weekly.wins,1);
  assert.deepEqual({...end,weekly:start.weekly},start);
  await click('#close');await click('#book');await click('#rank');
  assert.equal(await p.locator('.medal.earned').count(),8);
  await click('#close');await click('#settings');await click('#transfer');
  const code=await p.inputValue('#out');
  await p.close();p=await open(width,height,null);
  await click('#settings');await click('#transfer');await p.fill('#in',code);
  await click('#load');await click('#confirm');
  assert.deepEqual(await data(p),end);
  await p.close();
  console.log(width,'two locations, five endings, replay, medals, weekly case, Monday rollover and transfer passed.');
}
(async()=>{
  browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH||'/usr/bin/chromium'});
  try{
    await Promise.all([play(1366,768),play(390,844)]);
    // A restored save without both pieces of evidence cannot skip the final lock.
    const p=await open(320,568,{...legacy,solved:true,tale:{choices:[1,0,0,2],earned:[4,2,2,-1]},inquiry:{items:['telegram']}});
    assert.deepEqual((await data(p)).tale,{choices:[1,0,0],earned:[2]});
    await p.click('#submit');await p.click('#next');
    assert.equal(await p.locator('[data-reply]').count(),2);
    assert.match(await p.innerText('.lockedLine'),/glasshouse/);
    await p.close();
    const partial=await open(390,844,{...legacy,index:10,answer:'000'});
    await partial.click('#book');await partial.click('#paths');await partial.click('#proceed');
    for(const who of ['Iris','Finn']){
      assert.equal(await partial.innerText('.witness b'),who);
      await partial.click('[data-reply="1"]');await partial.click('#proceed');
    }
    assert.equal(await partial.innerText('#dialog-title'),'Decisions');
    assert.equal(await partial.locator('#proceed').count(),0);
    assert.deepEqual((await data(partial)).tale,{choices:[1,1],earned:[]});
    assert.equal((await data(partial)).index,10);
    await partial.close();
    const master=await open(320,568,{...legacy,solved:true,
      brain:{wins:1,score:4,last:'2026-12-25',streak:1},
      weekly:{week:'2026-12-21',last:'2026-12-21',stage:3,wins:1},
      tale:{choices:[0,0,0,2],earned:[0,1,2,3,4]},
      inquiry:{items:['postcard','lens','tube','scope','line','hook','grapple','course','grate','cog',
        'ticking','key','plate','drained','log','swallow','telegram']}});
    await master.click('#book');await master.click('#rank');
    assert.equal(await master.innerText('#dialog-title'),'Keeper of the Cove');
    assert.equal(await master.locator('.medal.earned').count(),12);
    assert.equal(await master.evaluate(()=>document.querySelector('dialog').scrollWidth<=document.querySelector('dialog').clientWidth),true);
    await master.click('#close');await master.click('#settings');await master.click('#restart');await master.click('#erase');
    assert.equal((await data(master)).weekly,null);
    assert.deepEqual((await data(master)).tale,{choices:[],earned:[]});
    await master.click('#book');await master.click('#rank');
    assert.equal(await master.locator('.medal.earned').count(),0);
    await master.close();
    console.log('Story catch-up, evidence requirements, highest rank and reset passed.');
    assert.deepEqual(errors,[]);
  }finally{await browser.close()}
})().catch(e=>{console.error(e,errors);process.exitCode=1});
