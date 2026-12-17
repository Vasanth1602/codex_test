// Local civil days keep the same puzzle through daylight saving changes.
// The challenge is determined by the date and the level at first opening.
const Daily = (() => {
  const dateKey=(d=new Date())=>[d.getFullYear(),String(d.getMonth()+1).padStart(2,'0'),String(d.getDate()).padStart(2,'0')].join('-');
  const ordinal=day=>Date.parse(day+'T00:00:00Z')/86400000;
  const validDate=day=>typeof day==='string' && /^\d{4}-\d{2}-\d{2}$/.test(day) &&
    Number.isFinite(ordinal(day)) && new Date(ordinal(day)*86400000).toISOString().slice(0,10)===day;
  const level=score=>Math.min(5,1+Math.floor(score/2));
  function update(score,errors,hints){
    const change=hints===3||errors>=3 ? -2 : hints>=2||errors>=2 ? 0 : hints+errors===0 ? 2 : 1;
    return Math.max(0,Math.min(8,score+change));
  }
  function start(day,score) {
    const tier=level(score);
    const p=generate(day,tier);
    return {day,tier,answer:({order:p.tiles?.join(' '),lights:p.setup,lock:'000'})[p.type]||'',solved:false,hints:0,misses:[]};
  }
  function record(brain,run,hints){
    if(run===brain.today&&brain.last===run.day)return;
    brain.score=update(brain.score,run.misses.length,hints);
    if(run===brain.today){
      brain.wins++;
      brain.streak=ordinal(run.day)-ordinal(brain.last)===1 ? brain.streak+1 : 1;
      brain.last=run.day;
    }
  }
  function generate(day,tier) {
    const n=ordinal(day);
    let seed=(n*1009+73*tier)>>>0;
    function random(limit){
      seed=(Math.imul(1664525,seed)+1013904223)>>>0;
      return Math.floor(seed/4294967296*limit);
    }
    function mix(list) {
      const a=list.slice();
      for(let i=a.length-1;i>0;i--){
        const j=random(i+1);
        [a[i],a[j]]=[a[j],a[i]];
      }
      return a;
    }
    const mode=(n%5+5)%5;
    const data=[weights,chart,lanterns,safe,flags][mode](tier,mix,random);
    return {...data,chapter:[1,0,3,2,1][mode]};
  }
  const digits=[1,2,3,4,5,6,7,8,9];
  function weights(tier,mix){
    const [a,b,c]=mix(digits), [u,v,w]=mix(['Pearl','Coin','Ring']);
    const [k,m,n]=mix([[1,1,1],[1,1,1],[1,1,2],[1,2,3],[2,3,4]][tier-1]);
    const x=a+k*b,y=b+m*c,z=c+n*a;
    const term=(k,v)=>k===1?v:k+' × '+v;
    const clues=[u+' + '+term(k,v)+' = '+x,v+' + '+term(m,w)+' = '+y,w+' + '+term(n,u)+' = '+z];
    const explain=tier<=2 ?
      'All three sums together count each weight twice. Half their total is '+(a+b+c)+'. Subtract the second pair to get '+u+' = '+a+', then use the first two pairs to get '+v+' = '+b+' and '+w+' = '+c+'.' :
      'Multiply the last equation by '+m+' and subtract it from the second. This gives '+v+' = '+(y-m*z)+' + '+term(m*n,u)+'. Substitute that in the first to get '+term(1+k*m*n,u)+' = '+(a*(1+k*m*n))+'. So '+u+' is '+a+', '+v+' is '+b+' and '+w+' is '+c+'.';
    if(tier===1) clues[2]=u+' = '+a;
    return {type:'lock',name:'The Goldsmith’s Scales',answer:''+a+b+c,
      story:'Each object weighs one digit. Enter the weights in order, '+u+', '+v+', then '+w+'.',
      clue:clues,
      hints:tier===1?['Start with the known weight on the last line.','Subtract '+a+' from '+x+' to find '+v+'. Use the second line for '+w+'.']:
        tier===2?['Count how often each object appears across the three pairs.','Halve the sum of all three totals. Subtract a pair to find the missing weight.']:
        ['Express '+w+' in terms of '+u+'. Use that to replace '+w+' on the second line.','The second and third lines give '+v+' = '+(y-m*z)+' + '+term(m*n,u)+'. Now use line one.'],
      why:(tier===1?'The last line gives '+u+' = '+a+'. The first line leaves '+b+' for '+v+', then the second leaves '+c+' for '+w+'.':explain)+' Enter '+a+b+c+'.'};
  }
  const cells=Array.from({length:25},(_,i)=>'ABCDE'[i%5]+(1+Math.floor(i/5)));
  const distance=(a,b)=>Math.abs(a.charCodeAt(0)-b.charCodeAt(0))+Math.abs(a[1]-b[1]);
  function chart(tier,mix,random){
    const [target,...anchors]=mix(cells);
    const rules=[];
    const add=(label,fn)=>{
      const expected=fn(target);
      rules.push({label:label(expected),test:x=>fn(x)===expected});
    };
    if(tier===1){
      add(v=>'Search column '+v+'.',s=>s[0]);
      add(v=>'Search row '+(6-v)+' from the bottom.',s=>+s[1]);
    }else{
      for(const a of anchors){
        const b=anchors[(anchors.indexOf(a)+1)%anchors.length];
        if(tier===5 || (tier===4&&random(2)===0)){
          add(v=>a+' and '+b+' total '+v+' steps.',s=>distance(s,a)+distance(s,b));
        }
        if(tier>=3 && distance(a,target)!==distance(b,target)){
          const [near,far]=distance(a,target)<distance(b,target)?[a,b]:[b,a];
          add(v=>near+' is '+v+' closer than '+far+'.',s=>distance(s,far)-distance(s,near));
        }
        if(tier<=3) add(v=>a+' is '+v+(v===1?' step':' steps')+' away.',s=>distance(s,a));
      }
      // Axis clues resolve any symmetry left by the distance comparisons.
      add(v=>'Row '+v+' is correct.',s=>s[1]);
      add(v=>'Column '+v+' is correct.',s=>s[0]);
    }
    let pool=cells, last;
    const clue=[];
    while(pool.length>1){
      const choices=rules.map(r=>({...r,keep:pool.filter(r.test)})).filter(r=>r.keep.length<pool.length);
      const choice=tier===1 ? choices[0] : choices.find(r=>r.keep.length>=2&&r.keep.length<=pool.length/2&&clue.length<2) ||
        choices.sort((a,b)=>a.keep.length-b.keep.length)[0];
      last=pool; pool=choice.keep;
      clue.push(choice.label);
    }
    const close=last.length<=8?'Before the final clue, the candidates are '+last.join(', ')+'.':'Check column '+target[0]+' first.';
    return {type:'map',name:'The Lost Buoy',answer:target,
      story:'Find the buoy. Count only horizontal and vertical steps.'+(clue.some(c=>c.includes('total'))?' A total adds both distances to the buoy.':''),
      clue,hints:['Count the change in column plus the change in row. For example, B2 to D3 takes three steps.',close],
      why:'The buoy is at '+target+'. '+clue.map(line=>{
        const coords=line.match(/[A-E][1-5]/g);
        return coords ? coords.map(a=>a+' is '+distance(a,target)+(distance(a,target)===1?' step away':' steps away')).join(' and ')+'.':line;
      }).join(' ')};
  }
  const lanternDistances=(i,j)=>Math.abs(i%3-j%3)+Math.abs(Math.floor(i/3)-Math.floor(j/3));
  function lanterns(tier,mix){
    const taps=mix(digits).slice(0,tier+1).sort((a,b)=>a-b);
    const setup=digits.map(i=>taps.reduce((lit,t)=>lit^Number(lanternDistances(t-1,i-1)<=1),1)).join('');
    const list=taps.join(', ');
    return {type:'lights',name:'The Lantern Room',answer:'111111111',setup,
      story:'Light all nine lanterns. Each press flips a lantern and its neighbours above, below, left and right.',
      clue:['Number the lanterns 1 to 9 from the top left, row by row. Can you solve it in '+taps.length+' presses?'],
      hints:['Pressing a lantern twice cancels out. Once you pick the top row, press directly below each dark lantern to fix it.', 'Reset first. The top row needs '+(taps[0]>3?'no presses.':'only '+taps.filter(i=>i<=3).join(', ')+'.')+' Work downward.'],
      why:'From the starting pattern, press '+list+'. Count how many times each lantern is affected. Dark lanterns need an odd number of flips and lit ones need an even number.'};
  }
  const allCodes=Array.from({length:1000},(_,i)=>String(i).padStart(3,'0')).filter(s=>new Set(s).size===3);
  function compare(guess,code) {
    let fixed=0,other=0;
    for(let i=0;i<3;i++){
      if(code[i]===guess[i]) fixed++;
      else if(code.includes(guess[i]))other++;
    }
    return [fixed,other];
  }
  function safe(tier,mix){
    const [answer,...tests]=mix(allCodes);
    let pool=allCodes, last;
    const clues=[];
    while(pool.length>1) {
      let choice;
      for(const test of tests) {
        const [fixed,other]=compare(test,answer);
        if(!clues.length && fixed!==[2,1,1,0,0][tier-1])continue;
        if(tier>=3&&fixed+other===3)continue;
        if(tier>=4&&fixed>1)continue;
        if(tier===5&&!other)continue;
        const keep=pool.filter(s=>{const [f,o]=compare(test,s);return fixed===f&&other===o});
        if(keep.length===pool.length)continue;
        if(!choice||keep.length<choice.keep.length)choice={test,fixed,other,keep};
        if(keep.length===1||clues.length<2&&keep.length<pool.length/(tier+1))break;
      }
      if(!choice) throw Error('No distinguishing test');
      last=pool;pool=choice.keep;
      clues.push(choice);
    }
    const hint=last.length<=8 ? 'All but the last test leave '+last.join(', ')+'. Compare them to the last line.':'The middle digit is '+answer[1]+'. Test the remaining positions against each line.';
    return {type:'lock',name:'The Captain’s Safe',answer,
      story:'Three different digits open the safe. Each test counts exact matches and correct digits in other positions. Zero can come first.',
      clue:clues.map(c=>c.test+'  '+c.fixed+' exact, '+c.other+' misplaced.'),
      hints:['Each matching digit counts once. A line with one exact and zero misplaced rules out the other two digits.',hint],
      why:'The combination is '+answer+'. '+clues.map(({test})=>{
        const match=test.split('').filter(c=>answer.includes(c));
        return test+' shares '+(match.length?match.map(c=>c+(test.indexOf(c)===answer.indexOf(c)?' (exact)':' (misplaced)')).join(' and '):'no digits')+'.';
      }).join(' ')};
  }
  function permutations(arr){
    if(!arr.length)return [[]];
    return arr.flatMap(v=>permutations(arr.filter(x=>x!==v)).map(a=>[v,...a]));
  }
  function flags(tier,mix){
    const order=mix(['Wave','Bell','Star','Moon','Anchor','Sun']).slice(0,[3,4,5,5,6][tier-1]);
    const n=order.length, rules=[];
    order.forEach((v,i)=>{
      if(tier===1 || tier===2 && i!==0&&i!==3)rules.push({line:v+' is in slot '+(i+1)+'.',test:a=>a[i]===v});
      for(let j=i+1;j<n;j++){
        const w=order[j],gap=j-i;
        const diff=a=>a.indexOf(w)-a.indexOf(v);
        rules.push({line:v+' comes before '+w+'.',test:a=>diff(a)>0});
        if(gap===1&&tier<4) rules.push({line:v+' is just before '+w+'.',test:a=>diff(a)===1});
        if(tier>2 && gap<n-1)rules.push({line:gap===1?v+' is next to '+w+'.':v+' and '+w+' are '+gap+' apart.',test:a=>Math.abs(diff(a))===gap});
        if(tier>=4&&gap>1){
          const mid=order[i+1];
          rules.push({line:mid+' is between '+v+' and '+w+'.',test:a=>(a.indexOf(v)-a.indexOf(mid))*(a.indexOf(w)-a.indexOf(mid))<0});
        }
      }
    });
    let pool=permutations(order), last;
    const candidates=mix(rules), picked=[];
    while(pool.length>1){
      const options=candidates.map(r=>({...r,keep:pool.filter(r.test)})).filter(r=>r.keep.length<pool.length);
      const choice=options.sort((a,b)=>a.keep.length-b.keep.length)[0];
      last=pool;pool=choice.keep;picked.push(choice);
    }
    const tiles=mix(order);
    if(tiles.join(' ')===order.join(' '))tiles.reverse();
    return {type:'order',name:'The Signal Flags',answer:order.join(' '),tiles,
      story:'Restore the flags from left to right.'+(tier>2?' Two slots apart means one flag in between.':''),
      clue:picked.map(x=>x.line),
      hints:['Number the slots from the left. Try the most restrictive placement first.',
        'The first flag is '+order[0]+'. '+(last.length===2?'Use the last rule to break the tie.':'The last flag is '+order[n-1]+'.')],
      why:'The order is '+order.join(', ')+'. '+picked.map((x,i)=>'Clue '+(i+1)+' leaves '+x.keep.length+(x.keep.length===1?' order.':' orders.')).join(' ')};
  }
  return {dateKey,validDate,ordinal,level,update,record,start,generate};
})();
if(typeof module!=='undefined')module.exports=Daily;
