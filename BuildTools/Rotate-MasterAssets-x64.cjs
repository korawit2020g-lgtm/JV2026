'use strict';
// Offline, in-place key migration. Default is metadata-only preview.
// No client/server, network request, SQL, service or GUI is started here.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),zlib=require('zlib'),cp=require('child_process');
const SOURCE=path.resolve(__dirname,'..'), AUDIT=path.join(SOURCE,'_Build','x64','KeyRotation');
const MASTER='D:\\Juver2010\\jv2026', KEYSET='8d22dffd-9166-4cc3-8de6-e7a46ac5aae3', MAX_STAGE=256*1024*1024, MAX_CHUNK_FILES=2048;
const options={mode:'preview',limit:12,allRcc:false};
for(let i=2;i<process.argv.length;i++){
 const a=process.argv[i];
 if(a==='--preview')options.mode='preview';else if(a==='--stage-preview')options.mode='stage-preview';else if(a==='--apply')options.mode='apply';
 else if(a==='--all-rcc')options.allRcc=true;else if(a==='--limit')options.limit=Number(process.argv[++i]);
 else if(a==='--deployment-manifest')options.deployment=path.resolve(process.argv[++i]);
 else if(a==='--binary-manifest')options.binaryManifest=path.resolve(process.argv[++i]);
 else if(a==='--report-root')options.reportRoot=path.resolve(process.argv[++i]);
 else throw Error('Unknown argument: '+a);
}
function requireThat(ok,message){if(!ok)throw Error(message);}
function equalPath(a,b){return path.resolve(a).toLowerCase()===path.resolve(b).toLowerCase();}
function within(child,parent){const r=path.relative(parent,child);return r!==''&&!r.startsWith('..'+path.sep)&&r!=='..'&&!path.isAbsolute(r);}
function noLinks(target){let current=path.resolve(target);while(true){if(fs.existsSync(current))requireThat(!fs.lstatSync(current).isSymbolicLink(),'Reparse/link path is forbidden: '+current);const parent=path.dirname(current);if(parent===current)break;current=parent;}}
function relativeTarget(relative){requireThat(typeof relative==='string'&&relative.length>0&&!/[\t\r\n:]/.test(relative),'Invalid relative asset path');const normalized=relative.replaceAll('\\','/');requireThat(!normalized.startsWith('/')&&!normalized.split('/').some(p=>!p||p==='.'||p==='..'),'Unsafe relative asset path');const target=path.resolve(MASTER,...normalized.split('/'));requireThat(within(target,MASTER),'Asset escaped master root');noLinks(target);return target;}
function inRuntime(relative){const p=relative.replaceAll('\\','/').toLowerCase();if(p==='param.ini'||p==='option.ini')return true;return (p.startsWith('data/')||p.startsWith('textures/'))&&!/(^|\/)(?:operatorbackups|logs|bug|cache|rangaming)(\/|$)/i.test(p)&&!/(?:\.rar|\.xlsx?|\.exe|\.dll|\.pdb|\.zip|\.7z)$/i.test(p);}
function json(file){return JSON.parse(fs.readFileSync(file,'utf8'));}
function jsonl(file){return fs.readFileSync(file,'utf8').trimEnd().split('\n').filter(Boolean).map(JSON.parse);}
function saveJson(file,value){fs.writeFileSync(file,JSON.stringify(value,null,2)+'\n',{flag:'wx'});}
function hashBytes(bytes){return crypto.createHash('sha256').update(bytes).digest('hex');}
function sha(file){const h=crypto.createHash('sha256'),fd=fs.openSync(file,'r'),b=Buffer.alloc(1024*1024);try{let n;while((n=fs.readSync(fd,b,0,b.length,null)))h.update(b.subarray(0,n));}finally{fs.closeSync(fd);}return h.digest('hex');}
function writeAll(fd,value){const b=Buffer.isBuffer(value)?value:Buffer.from(value,'utf8');let offset=0;while(offset<b.length){const n=fs.writeSync(fd,b,offset,b.length-offset);requireThat(n>0,'Short/zero filesystem write');offset+=n;}}
function durableAppend(file,value){const fd=fs.openSync(file,'a');try{writeAll(fd,JSON.stringify(value)+'\n');fs.fsyncSync(fd);}finally{fs.closeSync(fd);}}
function readJournal(file,repair,reportDir){
 if(!fs.existsSync(file))return [];const bytes=fs.readFileSync(file),rows=[];let offset=0;
 function parse(buffer){const text=buffer.toString('utf8');requireThat(Buffer.from(text,'utf8').equals(buffer),'Journal contains invalid UTF-8');return JSON.parse(text);}
 while(offset<bytes.length){const end=bytes.indexOf(10,offset);if(end<0)break;const line=bytes.subarray(offset,end);if(line.length){try{rows.push(parse(line));}catch(error){throw Error('Journal complete/interior record is corrupt; manual review required');}}offset=end+1;}
 if(offset<bytes.length){const tail=bytes.subarray(offset);let record,valid=false;try{record=parse(tail);valid=true;}catch(error){}
  if(valid){rows.push(record);if(repair){const fd=fs.openSync(file,'a');try{writeAll(fd,'\n');fs.fsyncSync(fd);}finally{fs.closeSync(fd);}}}
  else if(repair){requireThat(reportDir&&fs.statSync(reportDir).isDirectory(),'Journal recovery report directory missing');const saved=path.join(reportDir,'journal-incomplete-tail-'+crypto.randomUUID()+'.private.bin');fs.writeFileSync(saved,tail,{flag:'wx'});flushFile(saved);const fd=fs.openSync(file,'r+');try{fs.ftruncateSync(fd,offset);fs.fsyncSync(fd);}finally{fs.closeSync(fd);}saveJson(path.join(reportDir,'journal-tail-recovery.json'),{discardedOnlyUnterminatedTail:true,quarantineFile:saved,quarantinedBytes:tail.length,retainedJournalBytes:offset});}
 }
 return rows;
}
function flushFile(file){const fd=fs.openSync(file,'r+');try{fs.fsyncSync(fd);}finally{fs.closeSync(fd);}}
function header(file,bytes=132){const fd=fs.openSync(file,'r'),b=Buffer.alloc(bytes);let n;try{n=fs.readSync(fd,b,0,b.length,0);}finally{fs.closeSync(fd);}return b.subarray(0,n);}
function latestBinary(){const names=fs.readdirSync(path.join(AUDIT,'Binary')).filter(n=>/^master-binary-classify-preserve-\d{8}-\d{6}\.tsv$/.test(n)).sort();requireThat(names.length>0,'No complete source-proven binary classification');return path.join(AUDIT,'Binary',names.at(-1));}
function plan(){
 const rows=jsonl(path.join(AUDIT,'master-files-refined.jsonl')),allow=json(path.join(AUDIT,'serial-source-allowlist.json')),allowed=new Set([...allow.allowedSourceTypes,...allow.allowedOpaqueTypes]);
 const nonstandard=json(path.join(AUDIT,'serial-source-nonstandard-allowlist.json')),nonstandardMap=new Map(nonstandard.entries.map(e=>[e.path.toLowerCase(),e]));
 const texts=json(path.join(AUDIT,'Text','master-text-inventory.private.json')).files,textMap=new Map(texts.map(r=>[r.path.toLowerCase(),r]));
 const binaryFile=options.binaryManifest||latestBinary(),binaryRows=fs.readFileSync(binaryFile,'utf8').trim().split(/\r?\n/).map(l=>l.split('\t')),binaryMap=new Map();
 const binaryProof=fs.readFileSync(binaryFile.replace(/\.tsv$/,'.report.tsv'),'utf8').trim().split(/\r?\n/);
 requireThat(binaryProof.length===binaryRows.length&&binaryProof.every((l,i)=>l.startsWith((i+1)+'\tOK\t')),'Binary classification has missing/failed proofs');
 for(const r of binaryRows){requireThat(r.length===3,'Invalid binary classification TSV');const rel=path.relative(MASTER,r[1]).replaceAll('\\','/');requireThat(within(r[1],MASTER),'Binary classification is not for this master');requireThat(!binaryMap.has(rel.toLowerCase()),'Duplicate binary classification');binaryMap.set(rel.toLowerCase(),r[0]);}
 const loose=[],rcc=[],seen=new Set(),kept={files:0,bytes:0,byHeader:{}};
 for(const row of rows){
  if(!inRuntime(row.path))continue;const p=row.path.toLowerCase();relativeTarget(row.path);let family=null,hint=null,metadata={headerPrefixSHA256:row.headerPrefixSHA256};
  if(row.serialHeader){requireThat(allowed.has(row.serialHeader.fileType),'Unreviewed serial type: '+row.serialHeader.fileType);family='serial';metadata={...metadata,legacyHeaderBytes:132,fileType:row.serialHeader.fileType,fileId:row.serialHeader.fileId,baselineOpaque:allow.allowedOpaqueTypes.includes(row.serialHeader.fileType)};}
  else if(nonstandardMap.has(p)){const known=nonstandardMap.get(p);requireThat(known.bytes===row.bytes&&known.legacyHeaderSha256===row.headerPrefixSHA256,'Nonstandard source route inventory differs');family='serial-opaque';metadata={...metadata,legacyHeaderBytes:132,sourceRoute:known.sourceRoute,sourceConsumerAnchors:known.sourceConsumerAnchors,baselineOpaque:true,underlyingNativeParseClaim:false,fileId:known.fileId,headerType:known.headerType};}
  else if(binaryMap.has(p)){family='binary';hint=binaryMap.get(p);metadata={...metadata,legacyHeaderBytes:12,binaryHeader:row.binaryContainer||null,baselineOpaque:hint.endsWith('-preserve')};}
  else if(textMap.has(p)){const t=textMap.get(p);family='text';hint=t.family||'normal';metadata={...metadata,legacyHeaderBytes:4,oldWireVersion:t.oldWireVersion,baselineOpaque:t.status!=='validated',sourceBaselineSha256:t.sourceSha256};}
  else if(row.extension==='.rcc'){rcc.push({path:row.path,bytes:row.bytes,family:'rcc',metadata:{headerPrefixSHA256:row.headerPrefixSHA256}});continue;}
  else if(row.extension==='.xml'&&row.headerFamily!=='Plaintext-structured-candidate'){family='xml';metadata.legacyHeaderBytes=0;}
  if(family){requireThat(!seen.has(p),'Duplicate migration plan path');seen.add(p);loose.push({path:row.path,bytes:row.bytes,family,hint,metadata});}
  else{kept.files++;kept.bytes+=row.bytes;kept.byHeader[row.headerFamily]=(kept.byHeader[row.headerFamily]||0)+1;}
 }
 const expectedBinary=rows.filter(r=>inRuntime(r.path)&&['.mxf','.mtf'].includes(r.extension)).length;
 requireThat(loose.filter(r=>r.family==='binary').length===expectedBinary,'An MXF/MTF asset lacks a source-proven conversion family');
 requireThat(loose.filter(r=>r.family==='text').length===texts.filter(t=>inRuntime(t.path)).length,'Text inventory coverage mismatch');
 const families={};for(const r of loose){const f=families[r.family]||(families[r.family]={files:0,bytes:0,explicitOpaque:0});f.files++;f.bytes+=r.bytes;if(r.metadata.baselineOpaque)f.explicitOpaque++;}
 const archiveProof=json(path.join(AUDIT,'rcc-canonical-classification.json'));requireThat(archiveProof.failures.length===0,'Archive baseline has read/CRC failures');requireThat(rcc.length===archiveProof.archives.length,'Archive coverage mismatch');
 return {formatVersion:1,keySetId:KEYSET,runtimeRoot:MASTER,binaryClassification:binaryFile,loose,rcc,summary:{looseFiles:loose.length,families,rccFiles:rcc.length,rccEntries:archiveProof.entries,rccExpandedBytes:archiveProof.archives.reduce((s,r)=>s+r.bytes,0),untouchedPlainOrUnclassified:kept,maxLooseBytes:Math.max(...loose.map(r=>r.bytes)),stagingLimitBytes:MAX_STAGE,legacyPatchList:'cFileList.bin excluded: unencrypted legacy CAB fixed-record baseline; no matching source consumer'}};
}
const workers={serial:path.join(AUDIT,'EnvelopeWorker','RotateEnvelopeAssets.exe'),'serial-opaque':path.join(AUDIT,'EnvelopeWorker','RotateEnvelopeAssets.exe'),xml:path.join(AUDIT,'EnvelopeWorker','RotateEnvelopeAssets.exe'),'rcc-entry':path.join(AUDIT,'EnvelopeWorker','RotateEnvelopeAssets.exe'),binary:path.join(AUDIT,'Binary','RotateBinaryAssets.exe'),text:path.join(AUDIT,'Text','TextKeyMigration.exe')};
function workerBatch(entries,dir,prefix){
 const proofs=new Map();
 for(const family of ['serial','serial-opaque','xml','rcc-entry','binary','text']){
  const selected=entries.filter(e=>e.family===family);if(!selected.length)continue;
  noLinks(workers[family]);requireThat(fs.existsSync(workers[family]),'Missing native worker: '+family);
  const input=path.join(dir,prefix+'-'+family+'.tsv'),report=path.join(dir,prefix+'-'+family+(family==='text'?'.report.json':'.report.tsv'));
  const lines=selected.map(e=>family==='text'?[e.source,e.destination,e.hint||'normal']:[family==='binary'?(e.hint||'auto'):family,e.source,e.destination]);
  requireThat(lines.every(a=>a.every(s=>!/[\t\r\n]/.test(s))),'TSV path contains a control separator');fs.writeFileSync(input,lines.map(r=>r.join('\t')).join('\n')+'\n',{flag:'wx'});
  const result=cp.spawnSync(workers[family],[family==='text'?'batch':'--batch',input,report],{windowsHide:true,encoding:'utf8',timeout:300000,maxBuffer:1024*1024});
  fs.writeFileSync(path.join(dir,prefix+'-'+family+'.worker.log'),(result.stdout||'')+(result.stderr||''),{flag:'wx'});
  requireThat(!result.error&&result.status===0,'Native '+family+' conversion failed; see private worker report');
  if(family==='text'){
   const data=json(report);requireThat(data.failed===0&&data.files.length===selected.length,'Text report row count/failure mismatch');
   data.files.forEach((r,i)=>{const e=selected[i];requireThat(r.status==='converted-and-byte-verified'&&r.legacyCipherRecoveryVerified===true&&equalPath(r.source,e.source)&&equalPath(r.destination,e.destination),'Text native proof missing/wrong path');requireThat(sha(e.source)===r.sourceSha256&&sha(e.destination)===r.targetSha256,'Text proof SHA mismatch');proofs.set(e.destination,{worker:'text',details:r});});
  }else{
   const rows=fs.readFileSync(report,'utf8').trim().split(/\r?\n/);requireThat(rows.length===selected.length,'Native proof row count mismatch');
   rows.forEach((r,i)=>{const fields=r.split('\t');requireThat(fields[0]===String(i+1)&&fields[1]==='OK','Native worker rejected a staged output');proofs.set(selected[i].destination,{worker:family,details:fields.slice(2).join('\t')});});
  }
 }
 requireThat(proofs.size===entries.length,'Native proof coverage mismatch');return proofs;
}
function deploymentGate(){
 requireThat(options.deployment,'--apply requires the final deployment manifest');const d=json(options.deployment);
 requireThat(d.keySetId===KEYSET&&equalPath(d.runtimeRoot,MASTER)&&Array.isArray(d.binaries)&&d.binaries.filter(r=>/\.exe$/i.test(r.relativePath)).length===39&&d.binaries.filter(r=>/\.dll$/i.test(r.relativePath)).length===4,'Deployment manifest is not the complete39-application/4-DLL new-key build');
 const expected=json(path.join(AUDIT,'expected-deployment-applications.json')).names.map(n=>n.toLowerCase()),names=d.binaries.map(r=>path.basename(r.relativePath).toLowerCase());
 requireThat(expected.length===39&&new Set(names).size===43&&expected.every(n=>names.includes(n))&&['bugtrap.dll','d3dcompiler_43.dll','d3dx9_43.dll','virtualizersdk64.dll'].every(n=>names.includes(n)),'Deployment manifest omits/duplicates an expected project application or required DLL');
 const seen=new Set();for(const row of d.binaries){const file=relativeTarget(row.relativePath);requireThat(/\.(?:exe|dll)$/i.test(row.relativePath)&&!seen.has(file.toLowerCase()),'Invalid/duplicate deployed image');seen.add(file.toLowerCase());requireThat(sha(file)===row.sha256,'Deployed image SHA mismatch');const b=header(file,4096);requireThat(b.length>=64&&b.readUInt16LE(0)===0x5a4d,'Deployed image is not PE');const pe=b.readUInt32LE(60);requireThat(pe+6<=b.length&&b.readUInt32LE(pe)===0x4550&&b.readUInt16LE(pe+4)===0x8664,'Deployed image is not AMD64');}
 return {manifest:options.deployment,sha256:sha(options.deployment),binaries:d.binaries.length};
}
const CRC_TABLE=new Uint32Array(256);for(let n=0;n<256;n++){let c=n;for(let k=0;k<8;k++)c=c&1?0xedb88320^(c>>>1):c>>>1;CRC_TABLE[n]=c>>>0;}
function crc32(b){let c=0xffffffff;for(const v of b)c=CRC_TABLE[(c^v)&255]^(c>>>8);return (c^0xffffffff)>>>0;}
function readZip(bytes){
 let end=-1;for(let i=bytes.length-22;i>=Math.max(0,bytes.length-65557);i--)if(bytes.readUInt32LE(i)===0x06054b50&&i+22+bytes.readUInt16LE(i+20)===bytes.length){end=i;break;}
 requireThat(end>=0,'ZIP end record missing');requireThat(bytes.readUInt16LE(end+4)===0&&bytes.readUInt16LE(end+6)===0,'Multivolume ZIP unsupported');const count=bytes.readUInt16LE(end+10),start=bytes.readUInt32LE(end+16),size=bytes.readUInt32LE(end+12);requireThat(count!==65535&&start+size===end,'ZIP64/trailing central records unsupported');requireThat(bytes.readUInt16LE(end+8)===count,'ZIP entry counts disagree');
 const entries=[];let at=start;
 for(let i=0;i<count;i++){
  requireThat(at+46<=end&&bytes.readUInt32LE(at)===0x02014b50,'ZIP central record missing');const nameLength=bytes.readUInt16LE(at+28),extraLength=bytes.readUInt16LE(at+30),commentLength=bytes.readUInt16LE(at+32),recordEnd=at+46+nameLength+extraLength+commentLength;
  requireThat(recordEnd<=end,'Truncated ZIP central metadata');const e={index:i,central:Buffer.from(bytes.subarray(at,recordEnd)),name:Buffer.from(bytes.subarray(at+46,at+46+nameLength)),flags:bytes.readUInt16LE(at+8),method:bytes.readUInt16LE(at+10),crc:bytes.readUInt32LE(at+16),compressed:bytes.readUInt32LE(at+20),expanded:bytes.readUInt32LE(at+24),local:bytes.readUInt32LE(at+42)};
  requireThat(!(e.flags&1)&&[0,8].includes(e.method)&&e.expanded<MAX_STAGE,'Unsupported/encrypted/oversize ZIP entry');requireThat(e.local+30<=start&&bytes.readUInt32LE(e.local)===0x04034b50,'ZIP local header missing');const begin=e.local+30+bytes.readUInt16LE(e.local+26)+bytes.readUInt16LE(e.local+28);requireThat(begin+e.compressed<=start,'ZIP entry data overlaps directory');
  const compressed=bytes.subarray(begin,begin+e.compressed);e.bytes=e.method===0?Buffer.from(compressed):zlib.inflateRawSync(compressed,{maxOutputLength:MAX_STAGE});requireThat(e.bytes.length===e.expanded&&crc32(e.bytes)===e.crc,'ZIP entry CRC/length mismatch');entries.push(e);at=recordEnd;
 }
 requireThat(at===end,'Unexpected ZIP central payload');return {entries,comment:Buffer.from(bytes.subarray(end+22))};
}
function writeZip(file,original,converted){
 const fd=fs.openSync(file,'wx'),central=[];let offset=0;try{
  for(let i=0;i<original.entries.length;i++){
   const e=original.entries[i],bytes=fs.readFileSync(converted[i]),compressed=e.method===0?bytes:zlib.deflateRawSync(bytes),crc=crc32(bytes),flags=e.flags&~15;
   const local=Buffer.alloc(30);local.writeUInt32LE(0x04034b50,0);local.writeUInt16LE(20,4);local.writeUInt16LE(flags,6);local.writeUInt16LE(e.method,8);e.central.copy(local,10,12,16);local.writeUInt32LE(crc,14);local.writeUInt32LE(compressed.length,18);local.writeUInt32LE(bytes.length,22);local.writeUInt16LE(e.name.length,26);
   writeAll(fd,local);writeAll(fd,e.name);writeAll(fd,compressed);const c=Buffer.from(e.central);c.writeUInt16LE(flags,8);c.writeUInt32LE(crc,16);c.writeUInt32LE(compressed.length,20);c.writeUInt32LE(bytes.length,24);c.writeUInt32LE(offset,42);central.push(c);offset+=local.length+e.name.length+compressed.length;
  }
  const start=offset;for(const c of central){writeAll(fd,c);offset+=c.length;}const end=Buffer.alloc(22);end.writeUInt32LE(0x06054b50,0);end.writeUInt16LE(central.length,8);end.writeUInt16LE(central.length,10);end.writeUInt32LE(offset-start,12);end.writeUInt32LE(start,16);end.writeUInt16LE(original.comment.length,20);writeAll(fd,end);writeAll(fd,original.comment);fs.fsyncSync(fd);
 }finally{fs.closeSync(fd);}
 const verified=readZip(fs.readFileSync(file));requireThat(verified.entries.length===original.entries.length&&verified.comment.equals(original.comment),'New ZIP entry/comment count mismatch');
 for(let i=0;i<verified.entries.length;i++){const old=original.entries[i],newer=verified.entries[i];requireThat(newer.name.equals(old.name)&&newer.central.subarray(12,16).equals(old.central.subarray(12,16))&&!(newer.flags&1)&&hashBytes(newer.bytes)===sha(converted[i]),'New ZIP entry name/time/encryption/hash proof failed');}
}
function serialType(b){if(b.length<132)return null;const zero=b.subarray(0,128).indexOf(0);if(zero<1)return null;for(let i=zero;i<128;i++)if(b[i])return null;return b.subarray(0,zero).toString('ascii');}
function migrateArchive(row,destination,dir){
 const original=readZip(fs.readFileSync(relativeTarget(row.path))),base=jsonl(path.join(AUDIT,'rcc-entries-canonical.jsonl')).filter(r=>r.archive.toLowerCase()===row.path.toLowerCase());requireThat(base.length===original.entries.length,'Archive baseline count mismatch');
 const conversions=[],outputs=[],entryProofs=[];
 for(let i=0;i<original.entries.length;i++){
  const e=original.entries[i],known=base[i];requireThat(known.index===i&&known.name===e.name.toString('latin1')&&hashBytes(e.bytes)===known.legacyEntrySHA256,'Original RCC entry differs from inventory');
  const stem=String(i).padStart(5,'0'),source=path.join(dir,'entry-'+stem+'.old'),target=path.join(dir,'entry-'+stem+'.new');fs.writeFileSync(source,e.bytes,{flag:'wx'});
  conversions.push({source,destination:target,family:'rcc-entry'});outputs.push(target);
  entryProofs.push({index:i,name:known.name,oldEntrySHA256:known.legacyEntrySHA256,family:'rcc-entry',baselineFamily:known.payloadFamily,originalRawPayloadPreserved:true,legacyAffineLayerUnchanged:true});
 }
 const native=workerBatch(conversions,dir,'rcc');for(let i=0;i<outputs.length;i++){entryProofs[i].newEntrySHA256=sha(outputs[i]);entryProofs[i].nativeProof=native.get(outputs[i])||null;}
 saveJson(path.join(dir,'entry-proofs.private.json'),entryProofs);writeZip(destination,original,outputs);
 requireThat(fs.readdirSync(dir).reduce((s,n)=>s+fs.statSync(path.join(dir,n)).size,0)<=MAX_STAGE,'Archive staged files exceeded256MiB');
 return {entries:original.entries.length,originalExpandedBytes:original.entries.reduce((s,e)=>s+e.expanded,0),convertedEntries:conversions.length,allOriginalRawBytesNativeRoundtripVerified:true,allZipCRCAndOutputHashesVerified:true,entryProofFile:path.join(dir,'entry-proofs.private.json')};
}
function checkedCleanup(dir,base){requireThat(within(dir,base)&&/^stage-[0-9a-f-]{36}$/i.test(path.basename(dir)),'Refusing cleanup outside exact owned stage');noLinks(dir);for(const entry of fs.readdirSync(dir,{withFileTypes:true})){const file=path.join(dir,entry.name);requireThat(!entry.isSymbolicLink()&&entry.isFile(),'Unexpected directory/link in owned flat stage');fs.unlinkSync(file);}fs.rmdirSync(dir);}
function main(){
 requireThat(Number.isInteger(options.limit)&&options.limit>0,'--limit must be positive');noLinks(MASTER);requireThat(fs.statSync(MASTER).isDirectory(),'Master root missing');
 const reportRoot=options.reportRoot||path.join(AUDIT,'Migration');requireThat(within(reportRoot,SOURCE)&&!within(reportRoot,MASTER),'Reports must be within Source, outside runtime');noLinks(reportRoot);fs.mkdirSync(reportRoot,{recursive:true});
 const p=plan(),stamp=new Date().toISOString().replace(/[:.]/g,'-'),reportDir=path.join(reportRoot,stamp+'-'+crypto.randomUUID());fs.mkdirSync(reportDir);saveJson(path.join(reportDir,'plan.private.json'),p);
 console.log(JSON.stringify({mode:options.mode,reportDirectory:reportDir,...p.summary}));if(options.mode==='preview')return;
 const apply=options.mode==='apply',gate=apply?deploymentGate():null;if(gate)saveJson(path.join(reportDir,'deployment-verified.json'),gate);
 const journal=path.join(reportRoot,'migration-journal.private.jsonl'),prior=readJournal(journal,apply,reportDir),resumed=new Map();for(const r of prior){requireThat(r&&typeof r.path==='string'&&typeof r.keySetId==='string'&&['prepared','committed','resume-verified'].includes(r.state)&&/^[a-f0-9]{64}$/.test(r.oldSHA256)&&/^[a-f0-9]{64}$/.test(r.newSHA256),'Journal record shape/hash is corrupt; manual review required');if(r.keySetId===KEYSET&&r.state==='prepared')resumed.set(r.path,r);}
 const stageBase=apply?MASTER:reportDir;const runRecords=[];let complete=0,resumeVerified=0;
 const representatives=[],representativeKeys=new Set();for(const row of p.loose){const key=row.family+'|'+row.hint+'|'+!!row.metadata.baselineOpaque+'|'+(row.metadata.sourceRoute||'');if(!representativeKeys.has(key)){representatives.push(row);representativeKeys.add(key);}}
 for(const row of p.loose)if(representatives.length<options.limit&&!representatives.includes(row))representatives.push(row);
 const selected=apply?p.loose:representatives.slice(0,Math.max(options.limit,representativeKeys.size));const archives=apply||options.allRcc?p.rcc:p.rcc.slice(0,1);
 function commit(row,staged,oldSHA,proof){
  const source=relativeTarget(row.path);requireThat(sha(source)===oldSHA,'Source changed during conversion; nothing replaced: '+row.path);const originalBytes=fs.statSync(source).size,originalHeaderBase64=header(source,Math.min(160,originalBytes)).toString('base64'),newSHA=sha(staged);flushFile(staged);const record={keySetId:KEYSET,path:row.path,family:row.family,metadata:row.metadata,originalBytes,originalHeaderBase64,oldSHA256:oldSHA,newSHA256:newSHA,newBytes:fs.statSync(staged).size,proof,state:'prepared',utc:new Date().toISOString()};
  if(apply){durableAppend(journal,record);fs.renameSync(staged,source);requireThat(sha(source)===newSHA,'Post-atomic replacement SHA mismatch');durableAppend(journal,{...record,state:'committed',utc:new Date().toISOString()});}
  else durableAppend(path.join(reportDir,'preview-proof.private.jsonl'),{...record,state:'preview-verified',stagedFile:staged});runRecords.push(record);complete++;if(complete%100===0)console.log('Verified '+complete+' files; current family '+row.family+'.');
 }
 for(let start=0;start<selected.length;){
  const chunk=[];let stagedBytes=0;while(start<selected.length){const row=selected[start],estimated=row.bytes+256;if(chunk.length&&(stagedBytes+estimated>MAX_STAGE||chunk.length>=MAX_CHUNK_FILES))break;requireThat(estimated<=MAX_STAGE,'Single asset exceeds staging budget');chunk.push(row);stagedBytes+=estimated;start++;}
  const dir=path.join(stageBase,'stage-'+crypto.randomUUID());fs.mkdirSync(dir);const entries=[];
  for(const row of chunk){const source=relativeTarget(row.path),oldSHA=sha(source),previous=resumed.get(row.path);if(apply&&previous&&oldSHA===previous.newSHA256){durableAppend(journal,{...previous,state:'resume-verified',utc:new Date().toISOString()});resumeVerified++;continue;}if(previous&&oldSHA!==previous.oldSHA256)requireThat(false,'Resume source matches neither old nor new hash: '+row.path);requireThat(fs.statSync(source).size===row.bytes,'Asset size differs from inventory');if(row.metadata.sourceBaselineSha256)requireThat(oldSHA===row.metadata.sourceBaselineSha256,'Text source differs from validated baseline');const prefixSHA=hashBytes(header(source,Math.min(160,row.bytes)));requireThat(prefixSHA===row.metadata.headerPrefixSHA256,'Asset header differs from inventory');entries.push({...row,source,destination:path.join(dir,String(entries.length).padStart(6,'0')+'.new'),oldSHA});}
  const proof=workerBatch(entries,dir,'loose');requireThat(entries.reduce((s,e)=>s+fs.statSync(e.destination).size,0)<=MAX_STAGE,'Worker output exceeded staging budget');for(const e of entries)commit(e,e.destination,e.oldSHA,proof.get(e.destination));
  if(apply)checkedCleanup(dir,stageBase);
 }
 for(const row of archives){
  const source=relativeTarget(row.path),oldSHA=sha(source),previous=resumed.get(row.path);if(apply&&previous&&oldSHA===previous.newSHA256){durableAppend(journal,{...previous,state:'resume-verified',utc:new Date().toISOString()});resumeVerified++;continue;}if(previous)requireThat(oldSHA===previous.oldSHA256,'Archive resume differs from both old/new hash');const dir=path.join(stageBase,'stage-'+crypto.randomUUID());fs.mkdirSync(dir);const staged=path.join(dir,'archive.new'),proof=migrateArchive(row,staged,dir);if(apply){const permanent=path.join(reportDir,'rcc-'+crypto.createHash('sha256').update(row.path).digest('hex').slice(0,12)+'.private.json');fs.copyFileSync(proof.entryProofFile,permanent);proof.entryProofFile=permanent;}commit(row,staged,oldSHA,proof);if(apply)checkedCleanup(dir,stageBase);
 }
 requireThat(complete+resumeVerified===selected.length+archives.length,'Completion coverage mismatch');saveJson(path.join(reportDir,'result.json'),{mode:options.mode,keySetId:KEYSET,expectedSelected:selected.length+archives.length,verified:complete,resumeVerified,committed:apply?complete:0,runtimeOriginalsModified:apply,utc:new Date().toISOString()});console.log('Completed '+complete+' '+(apply?'atomic replacements':'staged offline proofs; original files unchanged')+'; '+resumeVerified+' previous replacements hash-verified.');
}
module.exports={readJournal,durableAppend,readZip,writeZip};
if(require.main===module){try{main();}catch(error){console.error('Migration stopped: '+error.message);console.error('Uncommitted outputs remain in explicitly named stage directories for review; no further file is replaced.');process.exitCode=1;}}
