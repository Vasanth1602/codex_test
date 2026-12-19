const fs = require('node:fs');
const read = file => fs.readFileSync('dist/'+file,'utf8');
const data = file => {
  const mime = {woff2:'font/woff2',webp:'image/webp',svg:'image/svg+xml'}[file.split('.').pop()];
  return 'data:'+mime+';base64,'+fs.readFileSync('dist/'+file).toString('base64');
};
const fonts = fs.readdirSync('dist/assets/fonts').filter(f=>f.endsWith('LICENSE.txt') && ['dm-sans','eb-garamond','caveat','crimson-pro'].some(x=>f.startsWith(x)));
const css = (read('game.css')+'\n'+read('rooms.css')).replace(/url\((assets\/.+?)\)/g,(_,path)=>'url('+data(path)+')');
const html = read('index.html').replace(/  <link rel="preload".*\n/g,'')
  .replaceAll('assets/compass.svg',data('assets/compass.svg'))
  .replace(/<link rel="stylesheet" href="game\.css(?:\?[^"]*)?">/,()=>'<style>'+css+'</style>')
  .replace(/  <link rel="stylesheet" href="rooms\.css[^"]*">/, '')
  .replace(/  <script defer.*\n/g,'')
  .replace('</body>',()=>'<script>\n'+read('cases.js')+'\n'+read('daily.js')+'\n'+read('entrance.js')+'\n'+read('rooms.js')+'\n'+read('game.js')+'\n</script>\n<!--\n'+fonts.map(f=>read('assets/fonts/'+f)).join('\n')+'\n-->\n</body>');
fs.writeFileSync(process.argv[2]||'Cipher-Cove.html',html);
