// Local playtest only. The recorder is appended in memory, never packed with the game.
import {appendFileSync, mkdirSync, mkdtempSync, openSync, readFileSync} from 'node:fs';
import {createServer} from 'node:http';
import {fileURLToPath} from 'node:url';

const recorder=readFileSync(new URL('recorder.js',import.meta.url),'utf8');
const demo=new URL('build/The-Wrong-Island.html',import.meta.url);
const folder=fileURLToPath(new URL('../../../../output/playwright/',import.meta.url));
mkdirSync(folder,{recursive:true});
const path=mkdtempSync(folder+'wrong-island-')+'/events.ndjson';
const log=openSync(path,'wx',0o600);
const start=performance.now();
let remaining=2*1024*1024;

function validEvent(event) {
  const {action,view,control,at,end,result,feedback}=event;
  const point=p=>Array.isArray(p) && p.length===2 && p.every(n=>Number.isInteger(n) && n>=0 && n<480);
  return ['tap','drag','activate','cancel'].includes(action)
    && [view,control,result,feedback].every(v=>typeof v==='string' && v.length<=160)
    && (action==='activate' ? at===undefined : point(at))
    && (action==='drag' ? point(end) : end===undefined);
}

async function capture(req) {
  const length=Number(req.headers['content-length']);
  if (!length || length>1024 || req.headers['content-type']!=='application/json') return 400;
  try {
    let body='';
    req.setEncoding('utf8');
    for await (const chunk of req) body+=chunk;
    const event=JSON.parse(body);
    if (!validEvent(event)) return 400;
    const {view,action,control,at,end,result,feedback}=event;
    const ms=Math.round(performance.now()-start);
    const line=JSON.stringify({ms,view,action,control,at,end,result,feedback})+'\n';
    const size=Buffer.byteLength(line);
    if (size>remaining) return 507;
    appendFileSync(log,line);
    remaining-=size;
    return 204;
  } catch (err) {
    return err instanceof SyntaxError || err instanceof TypeError ? 400 : 500;
  }
}

const server=createServer(async(req,res)=>{
  const host='127.0.0.1:'+server.address().port;
  res.setHeader('Cache-Control','no-store');
  if (req.headers.host!==host) return res.writeHead(403).end();
  if (req.method==='GET' && req.url==='/') {
    let html;
    try {
      html=readFileSync(demo,'utf8').replace('</body>',()=>'<script>'+recorder+'</script></body>');
    } catch {
      return res.writeHead(503).end('Build the game with node pack.mjs, then reload.');
    }
    res.setHeader('Content-Security-Policy',"default-src 'none'; img-src data:; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'");
    return res.writeHead(200,{'Content-Type':'text/html; charset=utf-8'}).end(html);
  }
  if (req.method!=='POST' || req.url!=='/event') return res.writeHead(404).end();
  if (req.headers.origin!=='http://'+host) return res.writeHead(403).end();
  res.writeHead(await capture(req)).end();
});
server.listen(Number(process.argv[2] || 0),'127.0.0.1',()=>{
  console.log('Playtest   http://127.0.0.1:'+server.address().port+'/');
  console.log('Local log  '+path);
  console.log('Close the tab to stop recording. Press Ctrl+C to stop the server.');
});
