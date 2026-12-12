const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const html = fs.readFileSync('web/index.html','utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
new vm.Script(script); // Syntax check of complete browser script.
const code = html.split('/* BEGIN PC LOGGER */')[1].split('/* END PC LOGGER */')[0];
const PcLog = vm.runInNewContext(code+'\nPcLog',{TextEncoder});
const {post,masks}=JSON.parse(script.match(/const bundledDB=(.*);\n/)[1]);
assert.equal(post,fs.readFileSync('database/postcodes.csv','utf8'));
assert.equal(masks,fs.readFileSync('database/errormasks.csv','utf8'));
(async()=>{
 let data=new Uint8Array(), exists=false, fail=false;
 const file={async createWritable(){let draft=Array.from(data);return {async write({position,data}){for(let i=0;i<data.length;i++)draft[position+i]=data[i]},async truncate(n){draft.length=n},async close(){if(fail)throw Error('disk full');data=Uint8Array.from(draft)},async abort(){}}}};
 const dir={async getFileHandle(n,opt){if(!exists&&!opt?.create){const e=Error('missing');e.name='NotFoundError';throw e;}exists=true;return file;}};
 const log=new PcLog('capture.txt',dir);
 log.append('SMC: 0xe089\r\n');assert(await log.flush());
 const offset=log.offset;
 fail=true;log.append('aviso: conexão\r\n');assert.equal(await log.flush(),false);assert.equal(log.offset,offset);assert(log.pending.length);
 fail=false;log.error='';assert(await log.finish());
 assert.equal(new TextDecoder().decode(data),'SMC: 0xe089\r\naviso: conexão\r\n');
 const offline=new PcLog('offline.txt');offline.append('CPU: 0x12\n');assert.equal(await offline.flush(),false);assert.equal(offline.pending.length,1);
 console.log('Web syntax, bundled DB and PC log: OK');
})().catch(e=>{console.error(e);process.exitCode=1;});
