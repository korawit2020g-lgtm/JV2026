'use strict';
// Refresh metadata only. Assets are never written, moved or deleted here.
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const [client,holding,operation]=process.argv.slice(2);
if(path.resolve(client)!=='D:\\Juver2010\\jv2026\\client'||!['moved-x','restored-x'].includes(operation)||!path.resolve(holding).toLowerCase().startsWith('d:\\juver2010\\client-x-hold\\'))throw Error('Unapproved metadata scope');
const read=p=>JSON.parse(fs.readFileSync(p,'utf8').replace(/^\uFEFF/,''));
const hash=p=>{const h=crypto.createHash('sha256'),fd=fs.openSync(p,'r'),buf=Buffer.allocUnsafe(4*1024*1024);try{let n;while((n=fs.readSync(fd,buf,0,buf.length,null))>0)h.update(buf.subarray(0,n));}finally{fs.closeSync(fd);}return h.digest('hex');};
const atomic=(name,value)=>{const file=path.join(client,name),temp=file+'.tmp-'+crypto.randomUUID();fs.writeFileSync(temp,value,{flag:'wx'});fs.renameSync(temp,file);};
const rows=[],excludedLocalArchives=[];let directAssets=0,directBytes=0;const report=read(path.join(client,'RCC-REPORT.json'));
function walk(dir){for(const ent of fs.readdirSync(dir,{withFileTypes:true})){const file=path.join(dir,ent.name);if(ent.isSymbolicLink())throw Error('Client contains link');if(ent.isDirectory())walk(file);else if(ent.isFile()){const rel=path.relative(client,file);if(['package-manifest.json','SHA256SUMS.txt','_RCC-READY.json'].includes(rel))continue;if(/\.tmp-[0-9a-f-]+$/i.test(rel))throw Error('Unfinished metadata file');const bytes=fs.statSync(file).size;if(/^[^\\]+\.(rar|zip|7z)$/i.test(rel)){excludedLocalArchives.push({file:rel,bytes});continue;}rows.push({file:rel,bytes,sha256:hash(file)});if(/^(data|textures)\\/i.test(rel)&&!rel.toLowerCase().endsWith('.rcc')){directAssets++;directBytes+=bytes;}}}}
walk(client);
for(const archive of report.archives){const r=rows.find(r=>r.file.toLowerCase()===archive.file.toLowerCase());if(!r||r.bytes!==archive.bytes||r.sha256!==archive.sha256)throw Error('Verified RCC archive changed');}
const generatedUtc=new Date().toISOString();
report.directAssets=directAssets;report.directBytes=directBytes;
report.packagingRevision={generatedUtc,operation,holdingRoot:holding,originalNativeConsumerProofPreserved:true,excludedLocalArchives,liveLoginTested:false};
const reportText=JSON.stringify(report,null,2)+'\n';atomic('RCC-REPORT.json',reportText);
const rr=rows.find(r=>r.file==='RCC-REPORT.json');rr.bytes=Buffer.byteLength(reportText);rr.sha256=crypto.createHash('sha256').update(reportText).digest('hex');
rows.sort((a,b)=>a.file<b.file?-1:a.file>b.file?1:0);
const manifest=JSON.stringify(rows,null,2)+'\n';atomic('package-manifest.json',manifest);
atomic('SHA256SUMS.txt',rows.map(r=>r.sha256+'  '+r.file).join('\r\n')+'\r\n');
const ready={schemaVersion:1,result:'PASS',generatedUtc,files:rows.length,manifestSHA256:crypto.createHash('sha256').update(manifest).digest('hex'),packagingRevision:operation,excludedLocalArchives,liveLoginTested:false};
atomic('_RCC-READY.json',JSON.stringify(ready,null,2)+'\n');
fs.writeFileSync(path.join(holding,'metadata-'+operation+'-result.json'),JSON.stringify({result:'PASS',...ready,directAssets,directBytes,rccArchives:report.archives.length,rccHashesUnchanged:true},null,2)+'\n');
console.log(JSON.stringify({result:'PASS',files:rows.length,directAssets,directBytes,rccHashesUnchanged:true,operation}));
