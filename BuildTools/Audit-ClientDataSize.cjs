'use strict';
// Read-only runtime audit. All output stays under Source/_Build; never removes assets.
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const client='D:\\Juver2010\\jv2026\\client';
const data=path.join(client,'data');
const out='D:\\Juver2010\\Source\\_Build\\x64\\ClientDataAudit-20261102';
const evidence='D:\\Juver2010\\Source\\_Build\\x64\\TextureAudit-20261102';
const nativePairs='D:\\Juver2010\\Source\\_Build\\x64\\ClientDataAudit\\NativeMeshPairAudit\\pairs.jsonl';
const readJson=p=>JSON.parse(fs.readFileSync(p,'utf8').replace(/^\uFEFF/,''));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const inside=(p,r)=>path.resolve(p).toLowerCase().startsWith(path.resolve(r).toLowerCase()+path.sep);
const rel=p=>path.relative(client,p);
const bytes=rows=>rows.reduce((s,r)=>s+r.bytes,0);
const files=[];
function walk(dir){for(const entry of fs.readdirSync(dir,{withFileTypes:true})){
 const file=path.join(dir,entry.name);if(!inside(file,data))throw Error('Escaped data root');
 if(entry.isSymbolicLink())throw Error('Link in data root');
 if(entry.isDirectory())walk(file);else if(entry.isFile())files.push({file:rel(file),bytes:fs.statSync(file).size});
}}
walk(data);
const manifest=readJson(path.join(client,'package-manifest.json'));
const expected=new Map(manifest.map(r=>[r.file.toLowerCase(),r]));
const present=new Map(files.map(r=>[r.file.toLowerCase(),r]));
const missing=manifest.filter(r=>r.file.toLowerCase().startsWith('data\\')&&!present.has(r.file.toLowerCase()));
const sizeChanged=files.filter(r=>expected.has(r.file.toLowerCase())&&expected.get(r.file.toLowerCase()).bytes!==r.bytes);
const unexpected=files.filter(r=>!expected.has(r.file.toLowerCase()));
function group(rows,fn){const m=new Map();for(const row of rows){const k=fn(row);if(!m.has(k))m.set(k,{name:k,files:0,bytes:0});const g=m.get(k);g.files++;g.bytes+=row.bytes;}return [...m.values()].sort((a,b)=>b.bytes-a.bytes);}
const candidates=[],retainedReview=[],candidateMissing=[];
const maps=readJson(path.join(evidence,'map-candidate-summary.json'));
for(const row of maps.strongCandidates.items){
 const file=path.join(data,'map',row.file),main=file.replace(/\.wld[0125]$/i,'.wld');
 if(!fs.existsSync(file)){candidateMissing.push(rel(file));continue;}
 const e=expected.get(rel(file).toLowerCase());
 if(fs.existsSync(main)||!e||e.bytes!==fs.statSync(file).size||sha(file)!==e.sha256){retainedReview.push({file:rel(file),reason:'orphan proof changed'});continue;}
 candidates.push({file:rel(file),bytes:e.bytes,sha256:e.sha256,category:'orphan-world-sidecar',keepFile:'',reason:'No matching main .wld; native world loader opens main before sidecars; no active/lobby world reference.'});
}
const pairs=fs.readFileSync(nativePairs,'utf8').trim().split(/\r?\n/).filter(Boolean).map(s=>JSON.parse(s));
for(const row of pairs){
 if(!inside(row.plain,data))throw Error('Foreign native mesh evidence');
 if(row.status!=='redundant-plain-candidate'){
  if(row.status==='keep-review')retainedReview.push({...row,plain:rel(row.plain),selectedEncrypted:rel(row.selectedEncrypted)});
  continue;
 }
 if(!inside(row.selectedEncrypted,data)||!row.nativeDecode||!row.byteEqual||!row.nativeD3DXParse||row.plainSHA256!==row.decodedSHA256)throw Error('Incomplete native mesh proof');
 if(!fs.existsSync(row.plain)){candidateMissing.push(rel(row.plain));continue;}
 if(!fs.existsSync(row.selectedEncrypted)||sha(row.plain)!==row.plainSHA256||sha(row.selectedEncrypted)!==row.encryptedSHA256){retainedReview.push({file:rel(row.plain),reason:'native mesh snapshot changed'});continue;}
 candidates.push({file:rel(row.plain),bytes:row.plainBytes,sha256:row.plainSHA256,category:'native-identical-plain-mesh',keepFile:rel(row.selectedEncrypted),reason:'Actual CMemoryXFile decode equals .x byte-for-byte and native D3DX parser passes; production loader prefers .mxf.'});
}
const archiveChecks=files.filter(r=>/\.rcc$/i.test(r.file)).map(r=>({file:r.file,bytes:r.bytes,sha256:sha(path.join(client,r.file))}));
for(const row of archiveChecks){const e=expected.get(row.file.toLowerCase());row.matchesPublishedManifest=!!e&&e.bytes===row.bytes&&e.sha256===row.sha256;}
const report={generatedUtc:new Date().toISOString(),scope:data,operation:'READ-ONLY; no runtime or master asset writes',snapshot:{files:files.length,bytes:bytes(files),folders:group(files,r=>r.file.split('\\')[1]),extensions:group(files,r=>path.extname(r.file).toLowerCase())},publishedManifest:{expectedDataFiles:manifest.filter(r=>r.file.toLowerCase().startsWith('data\\')).length,missingFiles:missing.length,missingBytes:bytes(missing),missingFolders:group(missing,r=>r.file.split('\\').slice(0,3).join('\\')),sizeChanged,unexpected},rcc:archiveChecks,candidates:{files:candidates.length,bytes:bytes(candidates),byCategory:group(candidates,r=>r.category),items:candidates},retainedReview,candidateAlreadyRemoved:candidateMissing,worlds:{activeLevelCount:137,activeUniqueWorlds:74,lobby:maps.actualLobbyMaps,weakCandidateFamilies:maps.notReferencedCurrentActiveLevelsOrLobby,qualification:'Inactive/unreferenced worlds are not classified as safe deletion; future/event content may need them.'},evidence:{map:path.join(evidence,'map-candidate-summary.json'),nativeMesh:nativePairs,duplicates:path.join(evidence,'data-duplicate-content.json')},limitations:['No GPU rendering or live-login playtest.','A filename with duplicate bytes may remain a required alias.','Current package manifest still describes the original full package; it was not rewritten by this audit.','Model candidates require retaining their verified .mxf counterparts; do not delete all .x files.']};
fs.mkdirSync(out,{recursive:true});
fs.writeFileSync(path.join(out,'audit.json'),JSON.stringify(report,null,2)+'\n');
const csvCell=v=>'"'+String(v??'').replaceAll('"','""')+'"';
const cols=['file','bytes','category','keepFile','sha256','reason'];
fs.writeFileSync(path.join(out,'removable-candidates.csv'),'\uFEFF'+[cols,...candidates.map(r=>cols.map(k=>r[k]))].map(row=>row.map(csvCell).join(',')).join('\r\n')+'\r\n');
const gb=n=>(n/1e9).toFixed(3)+' GB';
const lines=['ผลตรวจขนาด Client data — 2026-11-02',data,'','ตรวจอย่างเดียว ไม่ได้ลบหรือแก้ไฟล์เกม',`ขนาดปัจจุบัน ${gb(report.snapshot.bytes)} (${files.length.toLocaleString('en-US')} ไฟล์)`,`ไฟล์ที่ขาดเทียบชุดเดิม ${gb(bytes(missing))} (${missing.length} ไฟล์): ผู้ใช้ยืนยันว่าลบเอง`,'','โฟลเดอร์ที่ใช้พื้นที่มาก',...report.snapshot.folders.map(r=>`${r.name}: ${gb(r.bytes)} / ${r.files} ไฟล์`),'',`RCC ${archiveChecks.length} ชุด รวม ${gb(bytes(archiveChecks))}; ${archiveChecks.every(r=>r.matchesPublishedManifest)?'SHA-256 ตรงชุดที่เผยแพร่ครบ':'พบการเปลี่ยนแปลง ดู audit.json'}`,'','รายการที่ตัดจาก Client ชุดปัจจุบันได้ตามหลักฐานซอร์สและผลตรวจ native',...report.candidates.byCategory.map(r=>`${r.name}: ${r.files} ไฟล์ / ${gb(r.bytes)}`),`รวม ${gb(bytes(candidates))}; ดูรายชื่อครบใน removable-candidates.csv`,'คงไฟล์ .mxf ในคอลัมน์ keepFile ไว้ครบ ห้ามลบ .x ทั้งหมด',`มีคู่โมเดลอีก ${retainedReview.filter(r=>r.status==='keep-review').length} คู่ที่ผลตรวจไม่ครบ/ข้อมูลต่างกัน จัดให้เก็บไว้ก่อน`,'แผนที่ที่ไม่มีในรายชื่อเปิดใช้งานยังอาจเป็นกิจกรรมหรือเนื้อหาอนาคต จึงไม่รวมเป็นรายการลบ','ไม่แก้ package-manifest.json/SHA256SUMS.txt เดิมระหว่างตรวจ','ไม่ได้ทดสอบเรนเดอร์ GPU หรือล็อกอินจริง','','รายละเอียด/หลักฐาน: audit.json'];
fs.writeFileSync(path.join(out,'ผลตรวจ-data.txt'),lines.join('\r\n')+'\r\n');
console.log(JSON.stringify({reportDirectory:out,currentFiles:files.length,currentBytes:bytes(files),missingFiles:missing.length,missingBytes:bytes(missing),candidateFiles:candidates.length,candidateBytes:bytes(candidates),categories:report.candidates.byCategory,rccHashesAllMatch:archiveChecks.every(r=>r.matchesPublishedManifest)}));
