const fs = require('node:fs');
const read = file => fs.readFileSync('dist/'+file,'utf8');
const data = file => {
  const mime = {woff2:'font/woff2',webp:'image/webp',svg:'image/svg+xml'}[file.split('.').pop()];
  return 'data:'+mime+';base64,'+fs.readFileSync('dist/'+file).toString('base64');
};
const fonts = fs.readdirSync('dist/assets/fonts').filter(f=>f.endsWith('LICENSE.txt') && ['dm-sans','eb-garamond','caveat','crimson-pro'].some(x=>f.startsWith(x)));
// Use the same asset order as the hosted game so the two editions stay in sync.
const scripts=[];
const html = read('index.html')
  .replace(/  <link rel="preload".*\n/g,'')
  .replaceAll('assets/compass.svg',data('assets/compass.svg'))
  .replace(/<link rel="stylesheet" href="([\w.-]+\.css)(?:\?[^"]*)?">/g,(_,file)=>
    '<style>'+read(file).replace(/url\((assets\/.+?)\)/g,(_,path)=>'url('+data(path)+')')+'</style>')
  .replace(/  <script defer src="([\w.-]+\.js)(?:\?[^"]*)?"><\/script>\n/g,(_,file)=>{scripts.push(file);return ''})
  .replace('</body>',()=>scripts
    .map(file=>'<script>\n'+read(file)+'\n</script>').join('\n')+'\n<!--\n'+fonts.map(f=>read('assets/fonts/'+f)).join('\n')+'\n-->\n</body>');
fs.writeFileSync(process.argv[2]||'Cipher-Cove.html',html);
