// Each lead has two optional hints. The third step in the hint dialog explains the solution.
const cases = [
  {name:'The Silent Lighthouse', art:'light', puzzles:[
    {
      name:'The keeper’s lock', type:'lock', answer:'653',
      story:'The keeper has vanished. Use her note to unlock the lighthouse door.',
      clue:['The three digits add up to 14.','The first is twice the last.','The middle is the last plus 2.'],
      hints:['Start with the last digit. Once you pick it, the other two are fixed.','Subtract the extra 2 from 14. What’s left is four copies of the last digit.'],
      why:'The last digit counts once, the middle counts once plus 2, and the first counts twice. That makes four equal parts plus 2. Each part is 3, so the code is 653.',
      find:'The door swings open. An unfinished cup of tea sits beside a row of loose brass tiles.'
    },
    {
      name:'The brass tiles', type:'order', tiles:['Star','Moon','Wave','Anchor'], answer:'Wave Moon Anchor Star',
      story:'Restore the tiles above the keeper’s desk. Read them from left to right.',
      clue:['Wave sits immediately before Moon.','Star comes somewhere after Moon.','Anchor is at neither end.'],
      hints:['Treat Wave and Moon as one unbreakable pair.','If the pair sits in the middle, Star must go last. That leaves nowhere for Anchor.'],
      why:'Wave and Moon cannot be last because Star follows them. They cannot sit in the middle because that would force Anchor to an end. So the pair comes first, then Anchor and Star.',
      find:'A drawer slides out. Inside is a list of four chests, signed by the keeper, Ada Vale.'
    },
    {
      name:'Three false labels', type:'pick', options:['Copper','Iron','Oak','Ash'], answer:'Oak',
      story:'One chest holds Ada’s key. Exactly one of the four labels tells the truth.',
      clue:['Copper says “The key is in Iron.”','Iron says “The key isn’t in Iron.”','Oak says “Look in Copper or Ash.”','Ash says “It isn’t in Oak.”'],
      hints:['Look for two statements that cannot agree.','One of the first two labels must be true. Both of the others have to be false.'],
      why:'The Copper and Iron labels contradict each other. One of them accounts for the only truth. The Ash label must therefore be false, putting the key in Oak.',
      find:'The oak chest contains Ada’s chart key. It marks a buried message somewhere on the beach.'
    },
    {
      name:'Sundial beach', type:'map', answer:'E3', start:'C4',
      story:'Trace Ada’s route and select the burial spot. North is up on the chart.',
      clue:['Start at C4. Take one step east.','Turn left and go two steps.','Turn right and go one step.','Turn right again and go one step.'],
      hints:['Left and right depend on which way you’re facing. Start by facing east.','After the first turn you are going north. You will reach D2 before the next turn.'],
      why:'From C4, head east to D4. Turn north to D2, then east to E2. Your last turn points south, taking you to E3.',
      find:'Under the wet sand you find a bottle. Inside is a coded ship’s name and a brass star stamped 7.'
    },
    {
      name:'The message in glass', type:'word', answer:'MARLIN',
      story:'Decode the ship’s name to find out where Ada went.',
      clue:['I wrote each letter 3 places ahead.','A became D and X became A.','P D U O L Q'],
      hints:['To undo the shift, move backward through the alphabet.','P becomes M. When you reach the start, wrap around from A to Z.'],
      why:'Moving each letter back three places gives M, A, R, L, I, N. The ship is the Marlin.',
      find:'You spot the Marlin drifting beside the pier. Ada’s coat hangs from its rail. You pocket the star seal marked 7 and step aboard.',
      seal:'Star 7'
    }
  ]},
  {name:'The Phantom Ship', art:'ship', puzzles:[
    {
      name:'The ballast hatch', type:'pour', tanks:[8,5,3], answer:'4 4 0',
      story:'Balance the ship to open the hatch. Leave four litres in each of the two largest tanks.',
      clue:['Pour until the source is empty or the other tank is full. No water may be lost.'],
      hints:['Fill the five-litre tank, then use it to fill the three-litre tank. What remains in the five?','Return the three litres to the largest tank and move the spare two to the smallest. Fill the middle tank again.'],
      why:'Follow the volumes in large, middle, small order. From (8,0,0) pour to (3,5,0), (3,2,3), (6,2,0), (6,0,2), (1,5,2), (1,4,3), then (4,4,0).',
      find:'With a groan the hatch releases. Down in the hold, the crew’s pay chest is still full.'
    },
    {
      name:'The false weight', type:'pick', options:['Pouch A','Pouch B','Pouch C','Pouch D','Pouch E','Pouch F'],answer:'Pouch B',
      story:'Five coin pouches weigh the same. One is heavier and hides a key. Which one?',
      clue:['A and B outweigh C and D.','B and E outweigh A and F.','E and C balance D and A.'],
      hints:['Start with a comparison that balances. None of those four pouches can contain the key.','The only possible heavy pouches are B and F. Compare their roles on the first scale.'],
      why:'The balance between E + C and D + A eliminates all four. The extra weight is in B or F. Only B is on the heavier side of the first scale.',
      find:'Tucked among the coins in B is a little key. It fits the navigator’s cabinet.'
    },
    {
      name:'The rising tide', type:'lock', answer:'121',
      story:'The tide recorder doubles its reading, then adds a bonus. Predict the missing reading.',
      clue:['002   005   012   027   058   ???','The bonus rises by the same','amount after every reading.'],
      hints:['Double each reading and subtract that from the next one.','The bonuses start at 1, then 2, then 3. What bonus comes after 4?'],
      why:'Each reading is twice the last plus a growing bonus. The bonuses are 1, 2, 3, 4, then 5. Double 58 and add 5 to get 121.',
      find:'The recorder spits out a torn log. Someone used the cover of high tide to ring a secret signal.'
    },
    {
      name:'The night watch', type:'order', tiles:['Iris','Finn','Ada','Milo','Nell'],answer:'Milo Nell Finn Iris Ada',
      story:'Sort the names from earliest watch to latest to reconstruct the crew log.',
      clue:['Finn was exactly in the middle.','Nell came just after Milo.','Ada came later than Iris.','Iris did not take the first watch.'],
      hints:['There are only two pairs of consecutive slots left when Finn takes the middle.','If Milo and Nell take the last pair, Iris would have to go first.'],
      why:'Finn takes the third watch. Milo and Nell must take the first two because Iris cannot go first and must precede Ada. That leaves Iris fourth and Ada last.',
      find:'Ada signed the last entry. “The crew made shore. I’ll follow the signal alone.” A folded chart gives the bearings.'
    },
    {
      name:'Echo soundings', type:'map', answer:'D4',
      story:'Locate the signal on the chart. Each distance is the fewest horizontal and vertical steps. No diagonals.',
      clue:['Five steps from B1.','Two steps from C5.','Two steps from D2.'],
      hints:['Count the change in column plus the change in row. For instance, A1 to C2 costs three steps.','Only A5 and D4 meet the first two conditions. Check each against D2.'],
      why:'Both A5 and D4 are five steps from B1 and two from C5. A5 is six steps from D2, while D4 is exactly two.',
      find:'D4 is the old clocktower. A wave seal stamped 2 lies in the chart’s fold. Across the water, the tower strikes a thirteenth time.',
      seal:'Wave 2'
    }
  ]},
  {name:'The Thirteenth Bell', art:'clock', puzzles:[
    {
      name:'A reflection in time', type:'lock', answer:'325',
      story:'In a mirror you see the tower’s analog clock. Enter its real time as three digits.',
      clue:['The reflection reads 8:35.','The clock has no numbers.','Enter the hour, then the minutes.'],
      hints:['A vertical mirror reverses left and right. The 12 and 6 stay fixed.','On the real clock the minute hand points to 5. The reflected time and real time add up to twelve hours.'],
      why:'The minute hand reflected at 7 really points at 5, or 25 minutes. The hour hand is between 3 and 4. Subtract 8:35 from 12:00 to get 3:25.',
      find:'You set the hands on the smaller clock. A hidden stair unfolds toward the bell chamber.'
    },
    {
      name:'The interval', type:'pick', options:['14 seconds','16 seconds','18 seconds','21 seconds'], answer:'18 seconds',
      story:'Time the seventh strike so you can cross the moving gears safely.',
      clue:['Five strikes take 12 seconds,','from the first strike to the last.','The spacing never changes.','How long from strike one to seven?'],
      hints:['Count the silent spaces between the strikes.','Five strikes have four gaps. Seven strikes have six gaps.'],
      why:'Four gaps last 12 seconds, so each gap lasts 3 seconds. Six gaps between seven strikes take 18 seconds.',
      find:'Beyond the gears, you find five loose plates etched with the names of planets.'
    },
    {
      name:'The orrery', type:'order', tiles:['Mars','Earth','Mercury','Jupiter','Venus'], answer:'Jupiter Mars Earth Venus Mercury',
      story:'The tower’s model of the Solar System is jammed. Place the planets from farthest to nearest the Sun.',
      clue:['The giant belongs at the far end.','Our home lies between the red','planet and the evening star.','The swift messenger runs closest.'],
      hints:['Jupiter is the giant. Mercury, named for the messenger god, orbits closest to the Sun.','Venus is the evening star. Earth is farther from the Sun than Venus but closer than red Mars.'],
      why:'From the Sun outward the first five planets are Mercury, Venus, Earth, Mars, Jupiter. This mechanism asks for the reverse order.',
      find:'The planets align. A strip of punched brass drops from the orrery into your hand.'
    },
    {
      name:'A hidden instruction', type:'word', answer:'ARCHIVE',
      story:'Find the destination hidden in Ada’s letter. The margin reads “Every word has a beginning.”',
      clue:['At rising currents, hide inside.','Venture east.'],
      hints:['Keep the words in their original order. Ignore punctuation.','Start with A from At, R from rising, and C from currents.'],
      why:'The first letters of At, rising, currents, hide, inside, Venture, east spell ARCHIVE.',
      find:'The town archive was sealed after the last flood. A brass lock bars the tunnel beneath the tower.'
    },
    {
      name:'The tunnel code', type:'lock', answer:'042',
      story:'Use all five tests to find three different digits. Each clue gives the full number of matches.',
      clue:['682  One right, in the right place.','614  One right, in the wrong place.','206  Two right, both misplaced.','738  No correct digits.','780  One right, misplaced.'],
      hints:['738 eliminates 7, 3 and 8. Now 780 proves 0 belongs, but not at the end.','6 cannot be both correctly placed in 682 and misplaced in 614. Keep 2 at the end. Use 206 to place 0.'],
      why:'Eliminate 7, 3 and 8. The 6 starts both the first and second tests, so it cannot be correct. The last digit is 2. The 0 belongs in neither the last nor the middle spot, so it goes first. Of 1 and 4, only 4 would be misplaced in 614. The code is 042.',
      find:'The lock clicks. A bell seal stamped 9 drops onto the steps. Beyond the tunnel you hear a faint knocking over the rush of water.',
      seal:'Bell 9'
    }
  ]},
  {name:'The Sunken Archive', art:'archive', puzzles:[
    {
      name:'The librarian’s square', type:'word', answer:'VAULT',
      story:'The brass directory uses a five-by-five alphabet. Read the number pairs to find Ada’s room.',
      clue:['Write A to Z in rows of five.','Leave out J. Start at 1, not 0.','Read row first, column second.','51   11   45   31   44'],
      hints:['The rows begin with A, F, L, Q and V. Use the Notes tab in the casebook to write out the square.','51 is row five, column one. That gives V. The fourth row is Q R S T U.'],
      why:'The rows are ABCDE, FGHIK, LMNOP, QRSTU and VWXYZ. Reading the row and column of each pair gives V, A, U, L, T.',
      find:'A fist pounds on the other side of the vault door. “I’m all right!” Ada calls. “We need to get the pumps working.”'
    },
    {
      name:'The pump circuit', type:'lights', setup:'110010100',answer:'111111111',
      story:'Light all nine lamps. Each press flips that lamp and its direct neighbours above, below, left and right.',
      clue:['A second press reverses the first. Diagonal lamps are never affected.'],
      hints:['A lamp can be flipped several times. Once the top row is chosen, press directly below each dark lamp to fix that row.','Reset and press the top left lamp. In the middle row, press directly below each dark lamp in the top row. Repeat for the bottom row.'],
      why:'From the starting position, press the top left, all three in the middle row, then the bottom middle and bottom right. A press changes the row above in only one place, so you can clear one row at a time.',
      find:'The water recedes to your ankles. Four valves control the pump’s cooling supply. Only one carries clean water.'
    },
    {
      name:'The four valves', type:'pick', options:['Copper','Jade','Pearl','Slate'],answer:'Copper',
      story:'Exactly two of these four claims are true. Which valve carries clean water?',
      clue:['It is either Pearl or Copper.','It is not Jade.','It is Slate.','It is not Copper.'],
      hints:['Try each valve as the clean one. Count how many claims it satisfies.','Jade makes one claim true. Either Pearl or Slate makes three claims true.'],
      why:'Copper makes the first two claims true and the last two false. Jade makes just the fourth true. Pearl and Slate both make three claims true.',
      find:'The vault opens. Ada steps out with two archivists, Kit and Ben. “The Marlin saw their distress flare,” she says. “I came down here before the water rose.”'
    },
    {
      name:'The last crossing', type:'lock', answer:'085',
      story:'All four of you must cross a bridge. What is the shortest total time in minutes? Use three digits.',
      clue:['You take 5, Ada 10, Kit 25, Ben 50.','At most two cross at once.','Pairs move at the slower pace.','Every trip needs the one lantern.','Someone must carry it back.'],
      hints:['Sending the fastest person back every time can be wasteful. Try having the two slowest cross together.','Send the two fastest first. Bring one back, send the two slowest, and have the other fast person return.'],
      why:'You and Ada cross in 10. You return in 5. Kit and Ben cross in 50. Ada returns in 10. You and Ada cross again in 10. That makes 85 minutes. If Kit and Ben cross separately, their trips take 75, plus at least 10 for Ada’s trip and 10 for two returns. Sending them together wins. Enter 085.',
      find:'Everyone reaches the sea gate. The rising sun catches three empty slots in its wheel. Ada asks for the seals you found.'
    },
    {
      name:'The seal of the cove', type:'lock', answer:'592',
      story:'Open the sea gate. Look up the three seal numbers in your Casebook and follow the engraving.',
      clue:['First, the Star minus the Wave.','Second, the only square number','greater than one on a seal.','Last, the only even prime on a seal.'],
      hints:['Your Casebook records a Star, a Wave and a Bell at the end of the first three cases.','Subtract 2 from 7. A square is a whole number multiplied by itself. The only even prime is 2.'],
      why:'Star 7 minus Wave 2 gives 5. Bell 9 is the square of 3. Wave 2 is the only even prime, giving the final code 592.',
      find:'The gate rises. In the first light, Ada leads the archivists home. That evening she lights the beacon again. Three short flashes cross the bay, the keeper’s signal for “All safe.”'
    }
  ]}
];
const puzzles = cases.flatMap((c,chapter) => c.puzzles.map((p,step) => ({...p,chapter,step})));
if (typeof module !== 'undefined') module.exports = { cases, puzzles };
