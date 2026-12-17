// Exercise the portable edition across local dates, using an in-memory save store.
const {chromium}=require('playwright');
const Daily=require('../dist/daily.js');
const fs=require('node:fs');
const assert=require('node:assert/strict');
const html=fs.readFileSync(process.argv[2]||'Cipher-Cove.html','utf8');
const errors=[];
let browser;
async function open(day,save,width=390,content=html){
  const p=await browser.newPage({hasTouch:true,viewport:{width,height:844}});
  p.on('pageerror',e=>errors.push(e.message));
  p.setDefaultTimeout(4500);
  await p.clock.setFixedTime(new Date(day+'T12:00:00'));
  await p.evaluate(value=>{
    const store=new Map([['cipher-cove-save-v1',value]]);
    Object.defineProperty(window,'localStorage',{value:{getItem:k=>store.get(k),setItem:(k,v)=>store.set(k,v)}});
  },save);
  await p.setContent(content);
  await p.evaluate(()=>document.fonts.ready);
  return p;
}
const saved=p=>p.evaluate(()=>localStorage.getItem('cipher-cove-save-v1'));
const state=async p=>JSON.parse(await saved(p));
const tap=(p,q)=>p.locator(q).tap();
const screenshot=async(p,label)=>{
  if(process.env.SHOTS)await p.screenshot({path:process.env.SHOTS+'/daily-'+label+'.png',fullPage:true});
};
async function solve(p,q){
  const index=i=>tap(p,'#game [data-index="'+i+'"]');
  if(q.type==='order'){
    for(const [pos,name] of q.answer.split(' ').entries()){
      const i=(await state(p)).brain.today.answer.split(' ').indexOf(name);
      if(pos!==i){await index(i);await index(pos)}
    }
  }else if(q.type==='map')await p.getByRole('button',{name:q.answer,exact:true}).tap();
  else if(q.type==='lock')await p.keyboard.type(q.answer);
  else if(q.type==='lights')for(const i of q.why.split('.')[0].match(/\d+/g))await index(i-1);
  assert.equal((await state(p)).brain.today.answer,q.answer);
  await tap(p,'#submit');
  assert.equal((await state(p)).brain.today.solved,true);
  assert.equal(await p.locator('#dialog-title').textContent(),'Daily solved');
}
async function remoteDay(p,day){
  await p.clock.setFixedTime(new Date(day+'T12:00:00'));
  await p.evaluate(()=>window.dispatchEvent(new Event('focus')));
}
async function test(){
  const old=JSON.stringify({index:0,solved:false,answer:'100',notes:'I saw a wave',hints:{},sound:false,motion:false});
  let p=await open('2026-12-17',old);
  const check=sel=>tap(p,sel);
  assert.equal((await state(p)).answer,'100');
  assert.equal((await state(p)).brain.score,2);
  await check('#notes');
  assert.match(await p.innerText('.clue-copy'),/digits add up to 14/);
  assert.equal(await p.inputValue('#memo'),'I saw a wave');
  await screenshot(p,'notes');await check('#close');
  await check('#submit');await check('#submit');
  assert.deepEqual((await state(p)).misses,['100']);
  await check('#daily');
  assert.equal((await state(p)).brain.today.tier,2);
  await screenshot(p,'intro');
  await check('[data-index="0"]');await check('[data-index="1"]');
  const locked=(await state(p)).brain.today;
  await check('#daily');assert.equal((await state(p)).answer,'100');
  await p.keyboard.type('653');await check('#submit');await check('#next');
  assert.equal((await state(p)).brain.score,3);
  await check('#daily');assert.deepEqual((await state(p)).brain.today,locked);
  const partial=await saved(p);await p.close();
  p=await open('2026-12-17',partial);
  assert.deepEqual((await state(p)).brain.today,locked);
  assert.equal((await state(p)).brain.playing,true);
  await check('#progress');await check('#back');
  for(let i=0;i<5;i++){
    const day='2026-12-'+(17+i);
    if(i)await remoteDay(p,day);
    const b=(await state(p)).brain;
    assert.equal(b.today.day,day);
    assert.equal(b.today.tier,[2,3,4,5,5][i]);
    const q=Daily.generate(day,b.today.tier);
    await screenshot(p,'day'+i);
    if(i===4){
      await check('#hint');await check('#more');await check('#more');await check('#back');
    }
    await solve(p,q);
    const after=(await state(p)).brain;
    assert.equal(after.streak,i+1);
    assert.equal(after.wins,i+1);
    if(i===4)assert.equal(after.score,6);
    if(i===0)await screenshot(p,'result');
    await check('#next');
    assert.equal((await state(p)).index,1);
    await check('#daily');await check('#close');
    assert.equal((await state(p)).brain.wins,i+1);
    assert.equal((await state(p)).brain.score,after.score);
  }
  await remoteDay(p,'2026-12-23');
  const daily=(await state(p)).brain.today;
  assert.equal(daily.tier,4);
  await solve(p,Daily.generate(daily.day,daily.tier));
  assert.equal((await state(p)).brain.streak,1);
  await check('#next');await check('#settings');await check('#transfer');
  const code=await p.inputValue('#out');
  const result=await state(p);
  await p.close();
  p=await open('2026-12-23',null,1366);
  await check('#settings');await check('#transfer');await p.fill('#in',code);
  await check('#load');await check('#confirm');
  assert.deepEqual(await state(p),result);
  await p.close();
  p=await open('2026-12-17',old,390,html.replace(/url\(data:image\/webp;base64,[^)]+\)/g,'url(data:image/webp;base64,AAAA)'));
  await p.waitForSelector('html.plain-paper .paper');
  assert.equal(await p.locator('.paper').evaluate(el=>getComputedStyle(el).backgroundColor),'rgb(245, 222, 176)');
  await screenshot(p,'broken-art');await p.close();
  for(const width of [320,390,768,1366]){
    const day='2026-12-17';
    const high=JSON.parse(old);
    high.brain={score:8,streak:0,wins:0,last:'',today:null,playing:false};
    p=await open(day,JSON.stringify(high),width);
    await check('#daily');
    for(let i=0;i<5;i++){
      if(i)await remoteDay(p,'2026-12-'+(17+i));
      assert.equal(await p.evaluate(()=>document.body.scrollWidth<=innerWidth),true);
      if(i===0||width===390)await screenshot(p,'high'+width+'-'+i);
    }
    await p.close();
  }
  assert.deepEqual(errors,[]);
  console.log('Verified note fallback, save migration, story/daily switching, five challenge types, streaks, difficulty, rollover and transfer.');
}
(async()=>{
  browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH||'/usr/bin/chromium',headless:true});
  try{await test()}finally{await browser.close()}
})().catch(e=>{console.error(e,errors);process.exitCode=1});
