// Headless render and end-to-end test of the single-file edition. No web server required.
const {chromium}=require('playwright');
const {puzzles}=require('../dist/cases.js');
const fs=require('node:fs');
const assert=require('node:assert/strict');
const html=fs.readFileSync(process.argv[2]||'Cipher-Cove.html','utf8');
const errors=[];
let browser;
async function page(mobile,initial){
  const pg=await browser.newPage({hasTouch:mobile,viewport:mobile?{width:390,height:844}:{width:1366,height:768}});
  pg.on('pageerror',e=>errors.push(e.message));
  pg.setDefaultTimeout(2800);
  // In-memory documents have an opaque origin. Provide a persistent value between test pages.
  await pg.evaluate(data=>{const store = new Map([['cipher-cove-save-v1',data]]);
    Object.defineProperty(window,'localStorage',{value: {getItem:key=>store.get(key),setItem:(key,value)=>store.set(key,value)}});
  },initial);
  await pg.setContent(html);
  await pg.evaluate(()=>document.fonts.ready);
  return pg;
}
const saved=pg=>pg.evaluate(()=>localStorage.getItem('cipher-cove-save-v1'));
async function play(mobile){
  const pg=await page(mobile);
  const click=loc=>mobile?loc.tap():loc.click();
  const press=sel=>click(pg.locator(sel));
  const data=async()=>JSON.parse(await saved(pg));
  const shot=async name=>{
    if(process.env.SHOTS)await pg.screenshot({path:process.env.SHOTS+'/'+(mobile?'m':'d')+name+'.png',fullPage:true});
  };
  if(mobile){await press('#settings');await press('#sfx');await press('#close')}else await press('#audio');
  await press('#submit');
  assert.match(await pg.locator('#feedback').textContent(),/lock holds/);
  await press('#hint');await press('#more');await press('#more');await press('#back');
  await press('.reel:first-child button:last-child');
  assert.equal((await data()).answer,'900');
  await press('#book');await press('#notesTab');
  const memo='Seven clues 🌙 שלום';
  await pg.locator('#memo').fill(memo);await press('#close');
  const resumed=await page(mobile,await saved(pg));
  assert.equal(await resumed.locator('.reel span').first().textContent(),'9');
  await resumed.locator('#book').click();await resumed.locator('#notesTab').click();
  assert.equal(await resumed.locator('#memo').inputValue(),memo);
  await resumed.close();
  await press('#settings');await press('#motion');await press('#transfer');
  const code=await pg.locator('#out').inputValue();
  await pg.locator('#in').fill('bad code');await press('#load');
  assert.match(await pg.locator('#issue').textContent(),/Invalid/);
  await press('#close');await press('#reset');assert.equal((await data()).answer,'000');
  await press('#settings');await press('#transfer');await pg.locator('#in').fill(code);
  await press('#load');await press('#confirm');
  assert.equal((await data()).answer,'900');assert.equal((await data()).notes,memo);
  await press('#reset');
  for(const [index,q] of puzzles.entries()){
    const id=index+1;
    assert.equal((await data()).index,index);
    assert.equal(await pg.evaluate(()=>document.body.scrollWidth<=innerWidth),true,'horizontal overflow at '+id);
    if([1,2,3,4,5,6,10,13,15,17,19,20].includes(id))await shot(id);
    const tile=i=>press('#game [data-index="'+i+'"]');
    if(q.type==='lock'){
      if(mobile){
        for(const [i,d] of q.answer.split('').entries()){
          const up=Number(d)<=5;
          for(let k=0;k<(up?+d:10-d);k++)await press('[data-wheel="'+i+'"] button:'+(up?'first':'last')+'-child');
        }
      }else await pg.keyboard.type(q.answer);
    }else if(q.type==='order'){
      for(const [i,name] of q.answer.split(' ').entries()){
        const j=(await data()).answer.split(' ').indexOf(name);
        if(i!==j){await tile(j);await tile(i)}
      }
    }else if(q.type==='pick'||q.type==='map')await click(pg.getByRole('button',{name:q.answer,exact:true}));
    else if(q.type==='word')await pg.locator('.wordbox input').fill(q.answer.toLowerCase());
    else if(q.type==='pour'){
      await tile(0);await tile(2);await press('#undo');
      assert.equal((await data()).answer,'8 0 0');
      for(const i of [0,1,1,2,2,0,1,2,0,1,1,2,2,0])await tile(i);
    }else if(q.type==='lights')for(const i of [0,3,4,5,7,8])await tile(i);
    assert.equal((await data()).answer,q.answer,'input error at '+id);
    if(id===20){
      await press('#book');await shot('book');
      assert.equal(await pg.locator('.seals span').count(),3);
      await press('[data-chapter="0"]');await press('[data-detail="3"]');
      assert.ok((await pg.locator('#inside').textContent()).includes(puzzles[3].find));
      await press('#return');await press('#close');
    }
    await press('#submit');
    assert.equal((await data()).solved,true,'solved puzzle '+id);
    if(id===1||id===20)await shot('solved'+id);
    await press('#next');
    if(id%5===0){
      assert.equal(await pg.locator('.answers button').count(),2);
      await press('[data-reply="0"]');
      assert.equal((await data()).tale.choices.length,id/5);
      await press('#proceed');
    }
    if([5,10,15].includes(id)){
      assert.equal(await pg.locator('#arrival h2').textContent(),['The navigator’s cabin','The bell chamber','The flooded stacks'][id/5-1]);
      assert.equal(await pg.locator('.point').count(),4);
      await press('#arrival #next');
    }
  }
  assert.match(await pg.locator('#inside').textContent(),/20 of 20/);
  await press('#close');await press('#settings');await press('#restart');await press('#cancel');
  assert.equal((await data()).index,19);
  await press('#settings');await press('#restart');await press('#erase');
  assert.equal((await data()).index,0);assert.equal((await data()).notes,'');
  await pg.close();
  console.log(mobile?'Phone':'Desktop','playthrough passed.');
}
(async()=>{
 browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH||'/usr/bin/chromium',headless:true});
 try{await Promise.all([play(true),play(false)]);assert.deepEqual(errors,[])}
 finally{await browser.close()}
})().catch(err=>{console.error(err,errors);process.exitCode=1});
