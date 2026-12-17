const assert=require('node:assert/strict');
const D=require('../dist/daily.js');
const range=n=>Array.from({length:n},(_,i)=>i);
const digits=range(1000).map(i=>String(i).padStart(3,'0'));
const coords=range(25).map(i=>'ABCDE'[i%5]+(Math.floor(i/5)+1));
const d=(a,b)=>Math.abs(a.charCodeAt(0)-b.charCodeAt(0))+Math.abs(a[1]-b[1]);
function combos(a){
  return a.length===1?[a]:a.flatMap((x,i)=>combos(a.filter((_,j)=>i!==j)).map(r=>[x,...r]));
}
function possible(p){
  if(p.type==='map'){
    return coords.filter(x=>p.clue.every(line=>{
      const [a,b]=line.match(/[A-E][1-5]/g)||[];
      const n=Number(line.match(/\d+ (?:step|closer)/)?.[0]?.split(' ')[0]);
      if(line.includes('total'))return d(x,a)+d(x,b)===n;
      if(line.includes('closer'))return d(x,b)-d(x,a)===n;
      if(line.includes('away'))return d(x,a)===n;
      if(line.includes('bottom'))return 6-Number(x[1])===Number(line.match(/\d/)[0]);
      if(line.includes('column')||line.includes('Column'))return x[0]===line.match(/column ([A-E])/i)[1];
      return x[1]===line.match(/\d/)[0];
    }));
  }
  if(p.type==='lights'){
    const min=Number(p.clue[0].match(/(\d+) presses/)[1]);
    const moves=range(512).filter(mask=>{
      const a=p.setup.split('').map(Number);
      for(let i=0;i<9;i++)if(mask&(1<<i))for(const j of [i,i-3,i+3,i%3?i-1:-1,i%3===2?-1:i+1])if(j>=0&&j<9)a[j]^=1;
      return a.every(Boolean);
    });
    assert.equal(moves.length,1);
    assert.equal(moves[0].toString(2).replaceAll('0','').length,min);
    return ['111111111'];
  }
  if(p.type==='order'){
    assert.notEqual(p.tiles.join(' '),p.answer);
    return combos(p.tiles).filter(order=>p.clue.every(line=>{
      const [a,b,c]=line.match(/Wave|Bell|Star|Moon|Anchor|Sun/g).map(x=>order.indexOf(x));
      const n=Number(line.match(/\d/)?.[0]);
      if(line.includes('slot'))return a===n-1;
      if(line.includes('just before'))return b===a+1;
      if(line.includes('comes before'))return a<b;
      if(line.includes('next to'))return Math.abs(a-b)===1;
      if(line.includes('apart'))return Math.abs(a-b)===n;
      if(line.includes('between'))return a>Math.min(b,c)&&a<Math.max(b,c);
      throw Error(line);
    })).map(a=>a.join(' '));
  }
  if(p.clue[0].includes('exact')){
    return digits.filter(v=>new Set(v).size===3&&p.clue.every(line=>{
      const [guess,fixed,other]=line.match(/\d+/g);
      return [...v].filter((x,i)=>guess[i]===x).length===+fixed&&
        [...v].filter(x=>guess.includes(x)).length===Number(fixed)+Number(other);
    }));
  }
  const names=p.story.match(/Pearl|Ring|Coin/g);
  const equations=p.clue.map(line=>{
    const [lhs,rhs]=line.split(' = ');
    return {terms:lhs.split(' + ').map(x=>[names.indexOf(x.split(' ').at(-1)),parseInt(x)||1]),rhs:Number(rhs)};
  });
  return digits.filter(code=>equations.every(e=>e.terms.reduce((sum,[i,k])=>sum+k*Number(code[i]),0)===e.rhs));
}
const seen=new Set();
for(let i=0;i<365;i++){
  const day=D.dateKey(new Date(2027,0,i+1));
  for(let level=1;level<=5;level++){
    const p=D.generate(day,level);
    assert.deepEqual(D.generate(day,level),p);
    assert.deepEqual(possible(p),[p.answer],day+' '+p.name+' L'+level+' '+p.clue.join(' '));
    assert.equal(p.hints.length,2);
    seen.add(p.name);
  }
}
assert.equal(seen.size,5);
assert.equal(D.level(D.update(2,0,0)),3);
assert.equal(D.level(D.update(4,0,3)),2);
assert.equal(D.level(D.update(4,3,0)),2);
assert.equal(D.level(D.update(6,2,0)),4);
assert.equal(D.level(D.update(6,0,2)),4);
assert.equal(D.level(D.update(8,0,0)),5);
assert.equal(D.level(D.update(0,3,3)),1);
console.log('Verified 1,825 daily puzzles across five levels and five families.');
