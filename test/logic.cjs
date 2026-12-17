const {puzzles}=require('../dist/cases.js');
const assert=require('node:assert/strict');
const range=n=>Array.from({length:n},(_,i)=>i);
const codes=range(1000).map(i=>String(i).padStart(3,'0'));
function unique(n,values){assert.deepEqual(values,[puzzles[n-1].answer],puzzles[n-1].name)}
function permutations(items){
  if(!items.length)return [[]];
  return items.flatMap(t=>permutations(items.filter(s=>s!==t)).map(a=>[t,...a]));
}
assert.equal(puzzles.length,20);
unique(1,codes.filter(s=>{const [x,y,z]=s.split('').map(Number);return x===2*z&&y===z+2&&x+y+z===14}));
unique(2,permutations(puzzles[1].tiles).filter(a=>a.indexOf('Wave')+1===a.indexOf('Moon')&&a.indexOf('Star')>a.indexOf('Moon')&&[1,2].includes(a.indexOf('Anchor'))).map(a=>a.join(' ')));
unique(3,puzzles[2].options.filter(v=>[v==='Iron',v!=='Iron',['Ash','Copper'].includes(v),v!=='Oak'].filter(Boolean).length===1));
let xy=[2,4];for(const [dx,dy] of [[1,0],[0,-2],[1,0],[0,1]])xy=[xy[0]+dx,xy[1]+dy];
unique(4,['ABCDE'[xy[0]]+xy[1]]);
const az='ABCDEFGHIJKLMNOPQRSTUVWXYZ';
unique(5,[puzzles[4].clue.at(-1).split(' ').map(c=>az[(az.indexOf(c)+23)%26]).join('')]);
const tanks=[8,0,0];
for (const [i,j] of [[0,1],[1,2],[2,0],[1,2],[0,1],[1,2],[2,0]]){
  const q=Math.min(tanks[i],puzzles[5].tanks[j]-tanks[j]); tanks[i]-=q;tanks[j]+=q;
}
unique(6,[tanks.join(' ')]);
unique(7,puzzles[6].options.filter((_,i)=>{
 const [a,b,c,d,e,f]=range(6).map(j=>1+Number(i===j));
 return a+b>c+d&&b+e>a+f&&e+c===d+a;
}));
unique(8,[String([1,2,3,4,5].reduce((s,i)=>s*2+i,2))]);
unique(9,permutations(puzzles[8].tiles).filter(a=>a[2]==='Finn'&&a.indexOf('Nell')===a.indexOf('Milo')+1&&a.indexOf('Ada')>a.indexOf('Iris')&&a[0]!=='Iris').map(a=>a.join(' ')));
unique(10,range(25).filter(k=>[[1,0,5],[2,4,2],[3,1,2]].every(([x,y,d])=>Math.abs(x-k%5)+Math.abs(y-Math.floor(k/5))===d)).map(k=>'ABCDE'[k%5]+(Math.floor(k/5)+1)));
const actualMinutes=12*60-(8*60+35);
unique(11,[String(Math.floor(actualMinutes/60)*100+actualMinutes%60)]);
unique(12,[12/4*6+' seconds']);
unique(13,[['Mercury','Venus','Earth','Mars','Jupiter'].reverse().join(' ')]);
unique(14,[puzzles[13].clue.join(' ').split(' ').map(s=>s[0]).join('').toUpperCase()]);
unique(15,codes.filter(s=>new Set(s).size===3&&[['682',1,1],['614',1,0],['206',2,0],['738',0,0],['780',1,0]].every(([tryCode,total,exact])=>{
 const chars=tryCode.split('');
 return chars.filter(c=>s.includes(c)).length===total&&chars.filter((c,i)=>s[i]===c).length===exact;
})));
unique(16,[puzzles[15].clue.at(-1).trim().split(/ +/).map(([row,col])=>az.replace('J','')[5*(row-1)+Number(col)-1]).join('')]);
unique(17,range(512).filter(bits=>{
 const a=puzzles[16].setup.split('').map(Number);
 for(let i=0;i<9;i++)if(bits & 1<<i)for(let j=0;j<9;j++)if(Math.abs(i%3-j%3)+Math.abs(Math.floor(i/3)-Math.floor(j/3))<=1)a[j]^=1;
 return a.every(Boolean);
}).map(bits=>{assert.equal(bits,[0,3,4,5,7,8].reduce((s,i)=>s+(1<<i),0));return '111111111'}));
unique(18,puzzles[17].options.filter(t=>[t==='Pearl'||t==='Copper',t!=='Jade',t==='Slate',t!=='Copper'].filter(Boolean).length===2));
// Shortest-path search. The low four bits mark who is across, bit 4 marks the lantern.
const cost=Array(32).fill(Infinity);cost[0]=0;
for(let pass=0;pass<32;pass++)for(let s=0;s<32;s++)for(let move=1;move<16;move++){
  if((s&move)!==((s&16)?move:0))continue;
  const times=[5,10,25,50].filter((_,i)=>move & (1<<i));
  if(times.length>2)continue;
  const next=s^move^16;
  cost[next]=Math.min(cost[next],cost[s]+Math.max(...times));
}
unique(19,[String(cost[31]).padStart(3,'0')]);
const seals=puzzles.filter(p=>p.seal).map(p=>Number(p.seal.at(-1)));
unique(20,[[seals[0]-seals[1],seals.find(x=>Number.isInteger(Math.sqrt(x))),seals.find(x=>x%2===0)].join('')]);
console.log('Verified all 20 solutions.');
