const assert=require('node:assert/strict');
const W=require('../dist/weekly.js');
const D=require('../dist/daily.js');
const orders=(a)=>a.length?a.flatMap(n=>orders(a.filter(x=>n!==x)).map(rest=>[n,...rest])):[[]];
const watches=orders(['Iris','Finn','Kit','Ada']);
const squares=Array.from({length:16},(_,i)=>'ABCD'[i%4]+(1+Math.floor(i/4)));
const cases=new Set();
assert.equal(W.monday('2027-01-03'),'2026-12-28');
assert.equal(W.monday('2027-01-04'),'2027-01-04');
for(let n=0;n<520;n++){
  const date=d=>new Date((D.ordinal('2025-01-06')+7*n+d)*86400000).toISOString().slice(0,10);
  const week=W.monday(date(0));
  assert.equal(week,date(0));
  assert.equal(W.monday(date(6)),week);
  assert.notEqual(W.monday(date(7)),week);
  const q=W.generate(week);
  assert.deepEqual(watches.filter(a=>q.watch.every(rule=>rule.test(a))),[q.order]);
  assert.deepEqual(squares.filter(a=>q.chart.every(rule=>rule.test(a))),[q.cell]);
  assert.ok(q.length>0);
  const people=q.order.filter((_,i)=>Math.abs(i+65-q.cell.charCodeAt(0))+4-Number(q.cell[1])===q.length);
  assert.deepEqual(people,[q.person]);
  assert.equal(JSON.stringify(W.generate(week)),JSON.stringify(q));
  cases.add(q.title+q.order.join()+q.cell+q.person);
}
assert.ok(cases.size>440);
console.log('520 weeks verified. Each watch list, locker and witness has a unique solution.');
