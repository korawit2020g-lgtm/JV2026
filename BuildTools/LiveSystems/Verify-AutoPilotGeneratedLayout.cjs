'use strict';
const fs=require('fs'), path=require('path'), vm=require('vm');
const root='D:\\Juver2010\\Source';
const generator=fs.readFileSync(path.join(root,'BuildTools','Install-LiveGUI.cjs'),'utf8');
const separator='const all=defs.slice();';
if(generator.split(separator).length!==2) throw new Error('Unexpected generator format');
const sandbox={require}; vm.runInNewContext(generator.split(separator)[0]+'\nthis.generated=defs;',sandbox,{timeout:1000});
const controls=sandbox.generated, staged=fs.readFileSync(process.argv[2],'utf8');
function node(text,id) {
  const escaped=id.replace(/[.*+?^${}()|[\]\\]/g,'\\$&');
  const matches=[...text.matchAll(new RegExp('<CONTROL\\b[^>]*\\bId="'+escaped+'"[\\s\\S]*?<\\/CONTROL>','g'))];
  if(matches.length!==1) throw new Error(`Expected one ${id}, got ${matches.length}`);
  return matches[0][0];
}
function position(text){const m=text.match(/<WINDOW_POS\s+X="(\d+)"\s+Y="(\d+)"\s+W="(\d+)"\s+H="(\d+)"\s*\/>/);if(!m)throw new Error('Invalid WINDOW_POS');return m.slice(1).join(',');}
for(const control of controls){
  const id=control.match(/Id="([^"]+)"/)[1], stagedControl=node(staged,id);
  if(position(control)!==position(stagedControl)) throw new Error('Position mismatch '+id);
  if(id==='AUTO_PILOT_SCAN_RANGE_PROGRESS'){
    for(const tag of ['TEXTURE','TEXTURE_POS']){
      const pattern=new RegExp('<'+tag+'\\b[^>]*(?:\\/>|>[\\s\\S]*?<\\/'+tag+'>)');
      if((control.match(pattern)||[])[0] !== (stagedControl.match(pattern)||[])[0])throw new Error('Texture mismatch '+id);
    }
  }
}
const fragment=fs.readFileSync(path.join(root,'=Document','GUI','uilivesystems.xml'),'utf8');
for(const id of ['LIVE_BAR_BOT','LIVE_BAR_HUNT','LIVE_BAR_AFK','LIVE_BAR_SHOP','LIVE_BAR_GM'])
  if(position(node(fragment,id))!==position(node(staged,id))) throw new Error('Bar position mismatch '+id);
if(process.argv.includes('--write-template'))
  fs.writeFileSync(path.join(root,'BuildTools','LiveSystems','uiautobot_live.xml'),'<?xml version="1.0" encoding="UTF-8"?>\n<INTERFACE>\n'+controls.join('\n')+'\n</INTERFACE>\n','utf8');
console.log(JSON.stringify({result:'PASS',controls:controls.length,barControls:5,templateWritten:process.argv.includes('--write-template')}));
