import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
const read = path => readFileSync(new URL(path,import.meta.url),'utf8');
const css=read('north.css').replace(/url\(([^()]+\.webp)\)/g,(_,path)=>
  'url(data:image/webp;base64,'+readFileSync(new URL(path,import.meta.url)).toString('base64')+')');
const page=read('index.html').replace('<link rel="stylesheet" href="north.css">',()=>'<style>'+css+'</style>')
  .replace(/<script src="([\w./-]+)"><\/script>/g,(_,path)=>'<script>'+read(path)+'</script>');
mkdirSync(new URL('build/',import.meta.url),{recursive:true});
const dest=new URL('build/The-Captains-First-Trip.html',import.meta.url);
writeFileSync(dest,page);
console.log(fileURLToPath(dest));
