'use strict';
const fs=require('fs'),p=require('path'),root='D:\\Juver2010\\Source';
function change(rel,fn){const file=p.join(root,rel),bytes=fs.readFileSync(file),t=bytes.toString('latin1'),u=fn(t);if(t===u)return;const saved=p.join(root,'_Backup','Crash3-20261101',rel);fs.mkdirSync(p.dirname(saved),{recursive:true});if(!fs.existsSync(saved))fs.writeFileSync(saved,bytes,{flag:'wx'});fs.writeFileSync(file,Buffer.from(u,'latin1'));}
function once(t,a,b){if(t.split(a).length!==2)throw Error('Expected one anchor: '+a.slice(0,100));return t.replace(a,b.replace(/\r?\n/g,'\r\n'));}
change('Lib_Client\\G-Logic\\GLItem.h',t=>{
 if(t.includes('// Unregistered transfers must never refer to a live ground slot.'))return t;
 return once(t,'\tCItemDrop(void)\r\n\t\t: fAge(0.0f)','\tCItemDrop(void)\n\t\t: sDrop()\n\t\t, fAge(0.0f)').replace('\t\t, bMobGen(FALSE)\r\n\t  {\r\n\t  }','\t\t, bMobGen(FALSE)\r\n\t  {\r\n\t\t// Unregistered transfers must never refer to a live ground slot.\r\n\t\tdwGlobID=DWORD(-1);\r\n\t\tdwCeID=DWORD(-1);\r\n\t\tsMapID=NATIVEID_NULL();\r\n\t  }');
});
change('Lib_Client\\G-Logic\\GLLandMan.h',t=>{
 if(t.includes('ConsumeGroundItem'))return t;
 const match=t.match(/\tBOOL\s+DropOutItem\s*\(\s*DWORD dwGlobID\s*\);/);if(!match)throw Error('DropOutItem declaration');
 return once(t,match[0],match[0]+'\n\tBOOL ConsumeGroundItem(PITEMDROP item);');
});
change('Lib_Client\\G-Logic\\GLLandMan.cpp',t=>{
 if(t.includes('BOOL GLLandMan::ConsumeGroundItem'))return t;
 t=once(t,'BOOL GLLandMan::DropOutItem ( DWORD dwGlobID )\r\n{',`BOOL GLLandMan::ConsumeGroundItem(PITEMDROP item)
{
    if(!item || item->sMapID!=m_sMapID || GetItem(item->dwGlobID)!=item)return FALSE;
    return DropOutItem(item->dwGlobID);
}

BOOL GLLandMan::DropOutItem ( DWORD dwGlobID )
{
    if(dwGlobID>=MAXITEM)return FALSE;`);
 return t;
});
change('Lib_Client\\G-Logic\\GLCharInvenMsg.cpp',t=>{
 if(t.includes('// Keep the original payload alive through the pickup log.'))return t;
 const old='m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );',count=t.split(old).length-1;if(count!==11)throw Error('Expected11 inventory ground-removal sites, got '+count);
 t=t.split(old).join('if(m_pLandMan)m_pLandMan->ConsumeGroundItem(pItemDrop);');
 const start=t.indexOf('HRESULT GLChar::InsertToInvenEx ( PITEMDROP pItemDrop )'),end=t.indexOf('HRESULT GLChar::',start+10);if(start<0||end<0)throw Error('Extended insertion scope');
 let code=t.slice(start,end),calls=0;
 code=code.replace(/if\(m_pLandMan\)m_pLandMan->ConsumeGroundItem\(pItemDrop\);/g,match=>++calls===1?match:'// Keep the original payload alive through the pickup log.');
 if(calls!==3)throw Error('Expected3 extended insertion consume branches');
 const at=code.lastIndexOf('\treturn S_OK;');if(at<0)throw Error('Extended insertion final return');
 code=code.slice(0,at)+'\tif(m_pLandMan)m_pLandMan->ConsumeGroundItem(pItemDrop);\r\n'+code.slice(at);
 return t.slice(0,start)+code+t.slice(end);
});
console.log('Fixed CItemDrop initialization, ground ownership, release bounds and post-release logging.');
