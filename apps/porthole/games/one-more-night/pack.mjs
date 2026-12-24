import {readFileSync, writeFileSync, mkdirSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
const read = name => readFileSync(new URL(name, import.meta.url), 'utf8');
const css = read('style.css').replace(/url\((art\/[\w-]+\.webp)\)/g, (_, name) =>
  'url(data:image/webp;base64,' + readFileSync(new URL(name,import.meta.url)).toString('base64') + ')');
const html = read('index.html').replace('<link rel="stylesheet" href="style.css">', () => '<style>'+css+'</style>')
  .replace(/<script src="([\w.-]+)"><\/script>/g, (_,name) => '<script>'+read(name)+'</script>');
const folder = new URL('build/',import.meta.url);
mkdirSync(folder, {recursive:true});
const path = new URL('The-Wrong-Island.html',folder);
writeFileSync(path,html);
console.log(fileURLToPath(path));
