'use strict';
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const [guiPath,textPath,outDir]=process.argv.slice(2);
if(!guiPath||!textPath||!outDir)throw new Error('Usage: node Prepare-AutoPilotPageSelection.cjs <uiinnercfg06.xml> <gameextext.xml> <stage-dir>');
for(const input of [guiPath,textPath])if(path.resolve(input).toLowerCase().startsWith(path.resolve(outDir).toLowerCase()+path.sep))throw new Error('Output directory must be separate from input files');
const readUtf8=file=>new TextDecoder('utf-8',{fatal:true}).decode(fs.readFileSync(file));
let gui=readUtf8(guiPath),text=readUtf8(textPath);
const escape=s=>s.replace(/[.*+?^${}()|[\]\\]/g,'\\$&');
function locate(doc,id){const pattern=new RegExp('<CONTROL\\b(?=[^>]*\\bId="'+escape(id)+'\")[^>]*>[\\s\\S]*?<\\/CONTROL>','g'),found=[...doc.matchAll(pattern)];if(found.length!==1)throw new Error(`Expected one ${id}: ${found.length}`);return found[0][0];}
function resize(id,x,y,w,h){const old=locate(gui,id);const next=old.replace(/<WINDOW_POS\b[^>]*\/>/,`<WINDOW_POS X="${x}" Y="${y}" W="${w}" H="${h}" />`);if(next===old&&!old.includes(`X="${x}" Y="${y}" W="${w}" H="${h}"`))throw new Error('Position missing: '+id);gui=gui.replace(old,next);}
const layout={
 AUTO_PILOT_WINDOW:[0,0,600,336],AUTO_PILOT_WINDOW_REGION:[4,22,592,310],AUTO_PILOT_WINDOW_SETTING:[5,23,590,308],
 AUTO_PILOT_HEADING_ATTACK:[12,63,128,18],AUTO_PILOT_PASSIVE_INFO:[12,88,576,18],AUTO_PILOT_HEADING_PARTY:[12,109,576,18],
 AUTO_PILOT_FOLLOW_LEADER:[12,130,282,18],AUTO_PILOT_AUTO_RECAST:[306,130,282,18],AUTO_PILOT_HEADING_ITEMS:[12,153,576,18],
 AUTO_PILOT_PET_FOOD:[12,175,576,18],AUTO_PILOT_BUFF_CARD:[12,198,576,18],AUTO_PILOT_QUOTA_TEXT:[12,224,576,18],
 AUTO_PILOT_TIME_BAR:[12,246,576,5],AUTO_PILOT_TIME_CARD_INFO:[12,255,576,18],AUTO_PILOT_STATUS_TEXT:[12,276,576,20],
 AUTO_PILOT_BUTTON_TOGGLE:[100,304,100,18],AUTO_PILOT_BUTTON_APPLY:[250,304,100,18],AUTO_PILOT_BUTTON_CLOSE:[400,304,100,18]
};
for(const [id,rect] of Object.entries(layout))resize(id,...rect);
for(let i=0;i<4;i++)resize(`AUTO_PILOT_PAGE_F${i+1}`,162+i*90,63,54,18);
for(let i=0;i<10;i++)for(const part of ['CHECK','LABEL']){const id=`AUTO_PILOT_SLOT_${part}_${i}`;gui=gui.replace(locate(gui,id),'');}
for(let i=1;i<=4;i++)for(const part of ['ATTACK','SUPPORT']){const id=`AUTO_PILOT_${part}_SKILL_${i}`;gui=gui.replace(locate(gui,id),'');}
gui=gui.replace(locate(gui,'AUTO_PILOT_HEADING_BUFF'),'');
const checks=[];
for(let i=0;i<4;i++){
 const id=`AUTO_PILOT_PAGE_CHECK_F${i+1}`;if(gui.includes(`Id="${id}"`))throw new Error('Page checkbox already exists: '+id);
 checks.push(`<CONTROL Local="Common" Id="${id}"><WINDOW_POS X="${144+i*90}" Y="65" W="14" H="14" /></CONTROL>`);
}
if((gui.match(/<\/INTERFACE\s*>/g)||[]).length!==1)throw new Error('Unexpected GUI root');
const newline=gui.includes('\r\n')?'\r\n':'\n';gui=gui.replace(/<\/INTERFACE\s*>/,checks.join(newline)+newline+'</INTERFACE>');
function replaceSentence(id,value){const re=new RegExp('(<SENTENSE\\b(?=[^>]*\\bId="'+escape(id)+'\")[^>]*>[\\s\\S]*?<VALUE\\b[^>]*>)([\\s\\S]*?)(<\\/VALUE>)','g');const found=[...text.matchAll(re)];if(found.length!==1)throw new Error(`Expected one sentence ${id}: ${found.length}`);text=text.replace(re,(_,before,old,after)=>before+value+after);}
replaceSentence('TH_BOT_QUICK_TITLE','เลือกหน้าสกิล');
replaceSentence('TH_BOT_QUICK_HELP','ติ๊กหน้าที่ใช้ เปลี่ยนสกิลแล้วกดบันทึกใหม่');
fs.mkdirSync(outDir,{recursive:true});
const guiOut=path.join(outDir,'uiinnercfg06.xml'),textOut=path.join(outDir,'gameextext.xml');
if([guiPath,textPath].some(p=>[guiOut,textOut].some(o=>path.resolve(p).toLowerCase()===path.resolve(o).toLowerCase())))throw new Error('Refusing to overwrite input');
fs.writeFileSync(guiOut,gui,'utf8');fs.writeFileSync(textOut,text,'utf8');
const sha=file=>crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex');
console.log(JSON.stringify({result:'PASS',gui:guiOut,guiSha256:sha(guiOut),text:textOut,textSha256:sha(textOut),pageCheckboxes:4,skillRowsRemoved:10}));
