'use strict';
// Build a separate, native-reader-verified client. Never rewrites source assets.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),cp=require('child_process'),zlib=require('zlib');
const source='D:\\Juver2010\\Source',runtime='D:\\Juver2010\\jv2026';
const auditRoot=path.join(source,'_Build','x64','ClientRcc');
const helper=path.join(source,'_Build','x64','RccNativeTool','RccNativeTool.exe');
const sha=b=>crypto.createHash('sha256').update(b).digest('hex');
function json(file,value){fs.writeFileSync(file,JSON.stringify(value,null,2)+'\n',{flag:'w'});}
function under(child,parent){return path.resolve(child).toLowerCase().startsWith(path.resolve(parent).toLowerCase()+path.sep);}
function relative(value){if(typeof value!=='string'||!value||/[\x00\r\n\t:]/.test(value)||path.isAbsolute(value)||value.split(/[\\/]/).some(s=>s==='..'||s==='.'||!s))throw Error('Unsafe relative path');return value.replaceAll('/',path.sep).replaceAll('\\',path.sep);}
function target(root,rel){const file=path.join(root,relative(rel));if(!under(file,root))throw Error('Path outside intended root');return file;}
function regular(file){const st=fs.lstatSync(file);if(!st.isFile()||st.isSymbolicLink())throw Error('Expected a regular source file: '+file);return st;}
function safeDirectory(dir,parent){if(!under(dir,parent)||fs.realpathSync(path.dirname(dir)).toLowerCase()!==fs.realpathSync(parent).toLowerCase())throw Error('Stage/promotion must stay directly inside the intended runtime');if(fs.lstatSync(dir).isSymbolicLink())throw Error('Stage may not be a link');}
function reportLines(file){const text=fs.readFileSync(file,'utf8').trim();return text?text.split(/\r?\n/).map(JSON.parse):[];}
function native(mode,manifest,report,expected){const r=cp.spawnSync(helper,[mode,manifest,report],{encoding:'utf8',windowsHide:true,maxBuffer:1024*1024});if(r.error||r.status!==0)throw Error('Native '+mode+' failed: '+(r.error||r.stderr||r.stdout));const rows=reportLines(report);if(rows.length!==expected||rows.some(r=>r.status!=='ok'))throw Error('Native evidence coverage mismatch');process.stdout.write(r.stdout);return rows;}
function pe64(file){const fd=fs.openSync(file,'r');try{const b=Buffer.alloc(64);if(fs.readSync(fd,b,0,64,0)!==64||b.readUInt16LE(0)!==0x5a4d)throw Error('Invalid PE');const p=b.readUInt32LE(60),h=Buffer.alloc(6);if(fs.readSync(fd,h,0,6,p)!==6||h.readUInt32LE(0)!==0x4550||h.readUInt16LE(4)!==0x8664)throw Error('Non-AMD64 executable');}finally{fs.closeSync(fd);}}
function dos(date){const d=new Date(date);if(!Number.isFinite(d.valueOf()))throw Error('Invalid source timestamp');const year=Math.max(1980,Math.min(2107,d.getUTCFullYear()));return {time:(d.getUTCHours()<<11)|(d.getUTCMinutes()<<5)|(d.getUTCSeconds()>>1),date:((year-1980)<<9)|((d.getUTCMonth()+1)<<5)|d.getUTCDate()};}
function write(fd,b){if(fs.writeSync(fd,b)!==b.length)throw Error('Short ZIP write');}
function zipStored(file,items){
 if(items.length>=65535)throw Error('Native RCC member-count limit');
 const fd=fs.openSync(file,'wx'),directory=[];let offset=0;
 try{for(const item of items){const data=fs.readFileSync(item.wrapped),name=Buffer.from(item.ansiNameHex,'hex'),crc=zlib.crc32(data)>>>0,dt=dos(item.lastWriteUtc),local=Buffer.alloc(30),central=Buffer.alloc(46);
  if(!name.length||name.length>260||data.length>0xffffffff||offset+data.length+name.length+30>0xffffffff)throw Error('Native RCC ZIP32 limit');
  local.writeUInt32LE(0x04034b50);local.writeUInt16LE(20,4);local.writeUInt16LE(dt.time,10);local.writeUInt16LE(dt.date,12);local.writeUInt32LE(crc,14);local.writeUInt32LE(data.length,18);local.writeUInt32LE(data.length,22);local.writeUInt16LE(name.length,26);
  central.writeUInt32LE(0x02014b50);central.writeUInt16LE(20,4);central.writeUInt16LE(20,6);central.writeUInt16LE(dt.time,12);central.writeUInt16LE(dt.date,14);central.writeUInt32LE(crc,16);central.writeUInt32LE(data.length,20);central.writeUInt32LE(data.length,24);central.writeUInt16LE(name.length,28);central.writeUInt32LE(0x20,38);central.writeUInt32LE(offset,42);
  write(fd,local);write(fd,name);write(fd,data);directory.push(central,name);offset+=30+name.length+data.length;
 }
 const cd=Buffer.concat(directory),end=Buffer.alloc(22);if(offset+cd.length+22>0xffffffff)throw Error('Native RCC ZIP32 central-directory limit');end.writeUInt32LE(0x06054b50);end.writeUInt16LE(items.length,8);end.writeUInt16LE(items.length,10);end.writeUInt32LE(cd.length,12);end.writeUInt32LE(offset,16);write(fd,cd);write(fd,end);fs.fsyncSync(fd);
 }finally{fs.closeSync(fd);}
}
function pinnedSource(row){const file=target(runtime,row.source),st=regular(file);if(st.size!==row.bytes)throw Error('Source size changed since inventory: '+row.source);return {file,sha256:sha(fs.readFileSync(file)),bytes:st.size,lastWriteUtc:st.mtime.toISOString()};}
function stage(planFile){
 const plan=JSON.parse(fs.readFileSync(planFile,'utf8'));if(plan.schemaVersion!==1||path.resolve(plan.inputRoot)!==runtime||path.resolve(plan.outFinal)!==path.join(runtime,'client')||plan.groups.length!==10)throw Error('Unexpected client inventory');
 const id=crypto.randomUUID(),jobDir=path.join(auditRoot,'Build-'+id),stageRoot=path.join(runtime,'client._stage-'+id);fs.mkdirSync(jobDir,{recursive:true});fs.mkdirSync(stageRoot);safeDirectory(stageRoot,runtime);
 const job={schemaVersion:1,id,inputRoot:runtime,outFinal:plan.outFinal,stageRoot,jobDir,planFile,phase:'building',createdUtc:new Date().toISOString(),archives:[],direct:[],rootFiles:[]};
 const jobFile=path.join(jobDir,'job.json');json(jobFile,job);json(path.join(auditRoot,'latest-job.json'),{jobFile,stageRoot});console.log('CLIENT_STAGE '+stageRoot);
 for(const group of plan.groups){
  if(!/\.rcc$/i.test(group.archive)||!group.files.length)throw Error('Empty/invalid archive group');
  const work=path.join(jobDir,group.name);fs.mkdirSync(work);const temp=path.join(work,'wrapped');fs.mkdirSync(temp);
  const rows=group.files.map((r,i)=>({...r,...pinnedSource(r),wrapped:path.join(temp,String(i).padStart(6,'0')+'.bin')}));
  const names=path.join(work,'names.txt');fs.writeFileSync(names,rows.map(r=>r.member).join('\n')+'\n');const namesReport=native('--name-batch',names,path.join(work,'names.jsonl'),rows.length);
  const seen=new Set();for(let i=0;i<rows.length;i++){const n=namesReport[i];if(!n.roundTrip||n.member!==rows[i].member||n.codePage!==874)throw Error('Unexpected native filename encoding');const key=n.ansiNameHex.toLowerCase();if(seen.has(key))throw Error('Native byte-name collision');seen.add(key);rows[i].ansiNameHex=n.ansiNameHex;}
  const wrap=path.join(work,'wrap.tsv');fs.writeFileSync(wrap,rows.map(r=>[r.file,r.wrapped,r.sha256].join('\t')).join('\n')+'\n');
  const wrapProof=native('--wrap-batch',wrap,path.join(work,'wrap.jsonl'),rows.length);
  if(wrapProof.some((r,i)=>r.rawSourceSHA256!==rows[i].sha256||r.packedDecodedSHA256!==rows[i].sha256))throw Error('Native cipher proof mismatch');
  const archive=target(stageRoot,group.archive);fs.mkdirSync(path.dirname(archive),{recursive:true});zipStored(archive,rows);
  const verify=path.join(work,'verify.tsv');fs.writeFileSync(verify,rows.map(r=>[archive,r.member,r.file,r.sha256].join('\t')).join('\n')+'\n');
  const proofFile=path.join(work,'verify.jsonl'),proof=native('--verify-batch',verify,proofFile,rows.length);
  if(proof.some((r,i)=>r.rawSourceSHA256!==rows[i].sha256||r.packedDecodedSHA256!==rows[i].sha256))throw Error('Native archive proof mismatch');
  job.archives.push({file:group.archive,entries:rows.length,bytes:fs.statSync(archive).size,sha256:sha(fs.readFileSync(archive)),nativeProof:proofFile,members:rows.map(r=>({source:r.source,member:r.member,bytes:r.bytes,sha256:r.sha256}))});
  // Delete only this job's individually named encrypted staging files after proof.
  for(const r of rows){if(!under(r.wrapped,temp))throw Error('Unsafe owned temporary path');fs.unlinkSync(r.wrapped);}fs.rmdirSync(temp);
  json(jobFile,job);console.log('ARCHIVE_PASS '+group.archive+' '+rows.length);
 }
 let copied=0,bytes=0,lastProgress=Date.now();
 for(const row of plan.directFiles){const pin=pinnedSource(row),dest=target(stageRoot,row.dest);fs.mkdirSync(path.dirname(dest),{recursive:true});fs.copyFileSync(pin.file,dest,fs.constants.COPYFILE_EXCL);fs.utimesSync(dest,new Date(pin.lastWriteUtc),new Date(pin.lastWriteUtc));if(sha(fs.readFileSync(dest))!==pin.sha256||sha(fs.readFileSync(pin.file))!==pin.sha256)throw Error('Direct asset snapshot mismatch: '+row.source);job.direct.push({file:row.dest,source:row.source,bytes:pin.bytes,sha256:pin.sha256});copied++;bytes+=pin.bytes;if(Date.now()-lastProgress>15000){console.log('DIRECT_PROGRESS '+copied+'/'+plan.directFiles.length+' '+bytes);lastProgress=Date.now();}}
 const binaries=['GameClient.exe','Launcher.exe','BugTrap.dll','D3DX9_43.dll','D3DCompiler_43.dll','VirtualizerSDK64.dll'];
 for(const name of [...binaries,'param.ini','option.ini','cVer.bin']){const from=path.join(runtime,name),to=path.join(stageRoot,name);regular(from);if(binaries.includes(name))pe64(from);fs.copyFileSync(from,to,fs.constants.COPYFILE_EXCL);const hash=sha(fs.readFileSync(from));if(hash!==sha(fs.readFileSync(to)))throw Error('Client binary/config copy mismatch');job.rootFiles.push({file:name,bytes:fs.statSync(to).size,sha256:hash});}
 job.phase='assets-verified-awaiting-native-parsers-and-launcher';job.completedAssetsUtc=new Date().toISOString();json(jobFile,job);console.log('ASSETS_PASS '+job.archives.length+' archives '+copied+' direct files '+bytes+' bytes; '+jobFile);
}
function finalize(jobFile){
 const job=JSON.parse(fs.readFileSync(jobFile,'utf8'));if(job.schemaVersion!==1||job.phase!=='assets-verified-awaiting-native-parsers-and-launcher'||job.inputRoot!==runtime)throw Error('Unverified/foreign client job');safeDirectory(job.stageRoot,runtime);
 const gateFile=path.join(job.jobDir,'native-consumer-gate.json'),gate=JSON.parse(fs.readFileSync(gateFile,'utf8'));if(gate.result!=='PASS'||gate.stageRoot!==job.stageRoot||gate.noLooseFallback!==true)throw Error('Required native consumer gate missing');
 const launchFile=path.join(job.jobDir,'launcher-proof.json'),launch=JSON.parse(fs.readFileSync(launchFile,'utf8'));if(launch.result!=='PASS'||launch.stageRoot!==job.stageRoot||launch.useRcc!==true||launch.launchTokenMatches!==true||launch.patchDisabled!==true)throw Error('Required native launcher proof missing');
 for(const row of [...job.direct,...job.archives,...job.rootFiles]){const actual=target(job.stageRoot,row.file);if(fs.statSync(actual).size!==row.bytes||sha(fs.readFileSync(actual))!==row.sha256)throw Error('Verified client file changed: '+row.file);}
 const launchIni=path.join(job.stageRoot,'rlauncher.ini');regular(launchIni);if(sha(fs.readFileSync(launchIni))!==launch.sha256)throw Error('Launcher configuration proof mismatch');
 const guide='ชุด Client x64 แบบ RCC พร้อมใช้\r\n\r\nเปิด Launcher.exe เพื่อเริ่มเกม ระบบส่ง use_rcc ให้อัตโนมัติ\r\nRCC 10 ชุดสร้างใหม่จากไฟล์ล่าสุดและเข้ารหัสด้วยคีย์ปัจจุบัน\r\nโมเดล Texture โลก WLD และ GUI ที่อ่านตรงยังอยู่เป็นไฟล์ตามรูปแบบที่ตัวเกมรองรับ\r\nไม่มี CFG เซิร์ฟเวอร์ ฐานข้อมูล รหัส GM เครื่องมือแก้ไข log หรือ backup ในชุดนี้\r\nใช้คู่กับ Server x64 ชุดคีย์เดียวกัน ตั้งปลายทางเซิร์ฟเวอร์ใน param.ini ตามระบบเดิม\r\nLauncher ปิดการดาวน์โหลด patch ไว้จนกว่าจะตั้ง patch server จริง\r\nห้ามลบไฟล์ที่เหลือนอก RCC เพราะตัวเกมยังอ่านไฟล์เหล่านั้นโดยตรง\r\nใช้ RCC ในชุด Client ใหม่นี้ร่วมกัน ห้ามนำ RCC เก่าจากต้นฉบับมาปน\r\nรายงานระบุข้อมูลเดิมที่ยังผิดรูปแบบหรือขาดไฟล์ ชุดนี้คงข้อมูลเหล่านั้นตามต้นฉบับ\r\nดู RCC-REPORT.json สำหรับผลตรวจและข้อมูลเดิมที่มีข้อจำกัด\r\n';
 fs.writeFileSync(path.join(job.stageRoot,'README-CLIENT-RCC.txt'),guide,'utf8');
 const summary={result:'PASS',generatedUtc:new Date().toISOString(),architecture:'AMD64',keySetId:'8d22dffd-9166-4cc3-8de6-e7a46ac5aae3',archives:job.archives.map(({members,nativeProof,...r})=>r),encryptedEntries:job.archives.reduce((n,r)=>n+r.entries,0),directAssets:job.direct.length,directBytes:job.direct.reduce((n,r)=>n+r.bytes,0),nativeConsumers:gate.summary,knownOriginalDataIssues:gate.knownOriginalDataIssues||[],noServerCredentials:true,launcherUseRcc:true,liveLoginTested:false};
 fs.writeFileSync(path.join(job.stageRoot,'RCC-REPORT.json'),JSON.stringify(summary,null,2)+'\n');
 const list=[];function walk(dir){for(const item of fs.readdirSync(dir,{withFileTypes:true})){const file=path.join(dir,item.name);if(item.isSymbolicLink())throw Error('Link in client');if(item.isDirectory())walk(file);else if(!['package-manifest.json','SHA256SUMS.txt','_RCC-READY.json'].includes(item.name)){const rel=path.relative(job.stageRoot,file);if(/(^|[\\/])(cfg|server|logs|bug|operatorbackups|_private)([\\/]|$)/i.test(rel)||/GMCommandPass|\.private\.|\.scfg$|\.pdb$|\.dmp$|\.rar$|\.bak$/i.test(rel))throw Error('Private/operator file in client: '+rel);list.push({file:rel,bytes:fs.statSync(file).size,sha256:sha(fs.readFileSync(file))});}}}
 walk(job.stageRoot);list.sort((a,b)=>a.file<b.file?-1:a.file>b.file?1:0);json(path.join(job.stageRoot,'package-manifest.json'),list);fs.writeFileSync(path.join(job.stageRoot,'SHA256SUMS.txt'),list.map(r=>r.sha256+'  '+r.file).join('\r\n')+'\r\n');
 json(path.join(job.stageRoot,'_RCC-READY.json'),{schemaVersion:1,result:'PASS',generatedUtc:summary.generatedUtc,files:list.length,manifestSHA256:sha(fs.readFileSync(path.join(job.stageRoot,'package-manifest.json')))});
 const final=job.outFinal;if(path.resolve(final)!==path.join(runtime,'client'))throw Error('Wrong promotion destination');
 if(fs.existsSync(final)){safeDirectory(final,runtime);if(fs.readdirSync(final).length)throw Error('Existing nonempty client will not be overwritten');fs.rmdirSync(final);}
 safeDirectory(job.stageRoot,runtime);if(fs.realpathSync(path.dirname(final)).toLowerCase()!==fs.realpathSync(runtime).toLowerCase())throw Error('Final target escaped runtime');fs.renameSync(job.stageRoot,final);
 job.phase='published';job.publishedRoot=final;job.publishedUtc=new Date().toISOString();job.finalReport=summary;json(jobFile,job);console.log('CLIENT_READY '+final+'; '+list.length+' verified files; '+summary.encryptedEntries+' encrypted RCC entries');
}
try{const mode=process.argv[2];if(mode==='--stage')stage(process.argv[3]||path.join(auditRoot,'asset-plan.json'));else if(mode==='--finalize')finalize(process.argv[3]);else throw Error('Use --stage [asset-plan.json] or --finalize job.json');}catch(error){console.error('FAILED: '+error.stack);process.exitCode=1;}
