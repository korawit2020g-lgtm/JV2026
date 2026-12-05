'use strict';
const fs=require('fs'),path=require('path');
const root='D:\\Juver2010\\Source',staged=process.argv[2];
if(!staged)throw new Error('Expected staged uiinnercfg06.xml');
const doc=fs.readFileSync(staged,'utf8');
const controls=(doc.match(/<CONTROL\b[\s\S]*?<\/CONTROL>/g)||[]).filter(x=>/\bId="AUTO_PILOT_/.test(x));
const ids=controls.map(x=>(x.match(/\bId="([^"]+)"/)||[])[1]);
if(controls.length<25||new Set(ids).size!==ids.length||ids.filter(x=>/^AUTO_PILOT_PAGE_CHECK_F[1-4]$/.test(x)).length!==4||ids.some(x=>/^AUTO_PILOT_SLOT_/.test(x)))throw new Error('Unexpected staged page controls');
const generator=path.join(root,'BuildTools','Install-LiveGUI.cjs'),old=fs.readFileSync(generator,'utf8');
const re=/let defs=\[[\s\S]*?\];\r?\n(?=const all=defs\.slice\(\);)/g;
if([...old.matchAll(re)].length!==1)throw new Error('Unexpected generator defs');
const next=old.replace(re,'let defs='+JSON.stringify(controls,null,2)+';\n');
// Generator suffix contains all shared non-bot code; it remains byte-for-byte.
if(old.slice(old.indexOf('const all=defs.slice();'))!==next.slice(next.indexOf('const all=defs.slice();')))throw new Error('Shared generator code changed');
fs.writeFileSync(generator,next,'utf8');
const out=path.join(root,'BuildTools','LiveSystems','uiautobot_live.xml');
fs.writeFileSync(out,'<?xml version="1.0" encoding="UTF-8"?>\n<INTERFACE>\n'+controls.join('\n')+'\n</INTERFACE>\n','utf8');
console.log(JSON.stringify({result:'PASS',controls:controls.length,template:out,generator}));
