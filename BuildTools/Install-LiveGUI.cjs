'use strict';
const fs=require('fs'),p=require('path'),source='D:\\Juver2010\\Source',runtime='D:\\Juver2010\\jv2026';
// Canonical bot layout, synchronized with the x64 quick-slot UI.
let defs=[
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_WINDOW\"><WINDOW_POS X=\"0\" Y=\"0\" W=\"600\" H=\"336\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_WINDOW_REGION\"><WINDOW_POS X=\"4\" Y=\"22\" W=\"592\" H=\"310\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_WINDOW_REGION_TEXTURE\">\r\n\t\t<WINDOW_POS X=\"0\" Y=\"0\" W=\"8\" H=\"55\" />\r\n\t\t<TEXTURE SizeX=\"256\" SizeY=\"128\">gui_attend_record.dds</TEXTURE>\r\n\t\t<TEXTURE_POS X=\"214\" Y=\"0\" W=\"8\" H=\"55\" />\r\n\t</CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_WINDOW_SETTING\"><WINDOW_POS X=\"5\" Y=\"23\" W=\"590\" H=\"308\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_SCAN_RANGE_STATIC\"><WINDOW_POS X=\"12\" Y=\"35\" W=\"90\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_SCAN_RANGE_PROGRESS_DUMMY\">\r\n\t\t<WINDOW_POS X=\"110\" Y=\"42\" W=\"195\" H=\"15\" />\r\n\t</CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_SCAN_RANGE_PROGRESS\">\r\n\t\t<WINDOW_POS X=\"110\" Y=\"47\" W=\"195\" H=\"5\" />\r\n\t\t<TEXTURE SizeX=\"512\" SizeY=\"512\">Interface_Main.dds</TEXTURE>\r\n\t\t<TEXTURE_POS X=\"240\" Y=\"340\" W=\"195\" H=\"5\" />\r\n\t</CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_SCAN_RANGE_PROGRESS_OVERIMAGE\">\r\n\t\t<WINDOW_POS X=\"0\" Y=\"0\" W=\"195\" H=\"5\" />\r\n\t\t<TEXTURE SizeX=\"512\" SizeY=\"512\">Interface_Main.dds</TEXTURE>\r\n\t\t<TEXTURE_POS X=\"240\" Y=\"346\" W=\"195\" H=\"5\" />\r\n\t</CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_SCAN_RANGE_LINE\"><WINDOW_POS X=\"320\" Y=\"33\" W=\"75\" H=\"22\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_SCAN_RANGE_VALUE\"><WINDOW_POS X=\"322\" Y=\"35\" W=\"71\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_BUTTON_APPLY\"><WINDOW_POS X=\"250\" Y=\"304\" W=\"100\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_BUTTON_CLOSE\"><WINDOW_POS X=\"400\" Y=\"304\" W=\"100\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_BUTTON_TOGGLE\"><WINDOW_POS X=\"100\" Y=\"304\" W=\"100\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_FOLLOW_LEADER\"><WINDOW_POS X=\"12\" Y=\"130\" W=\"282\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_AUTO_RECAST\"><WINDOW_POS X=\"306\" Y=\"130\" W=\"282\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PET_FOOD\"><WINDOW_POS X=\"12\" Y=\"175\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_BUFF_CARD\"><WINDOW_POS X=\"12\" Y=\"198\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_QUOTA_TEXT\"><WINDOW_POS X=\"12\" Y=\"224\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_STATUS_TEXT\"><WINDOW_POS X=\"12\" Y=\"276\" W=\"576\" H=\"20\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_HEADING_ATTACK\"><WINDOW_POS X=\"12\" Y=\"63\" W=\"128\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PASSIVE_INFO\"><WINDOW_POS X=\"12\" Y=\"88\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_HEADING_PARTY\"><WINDOW_POS X=\"12\" Y=\"109\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_HEADING_ITEMS\"><WINDOW_POS X=\"12\" Y=\"153\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_TIME_CARD_INFO\"><WINDOW_POS X=\"12\" Y=\"255\" W=\"576\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_F1\"><WINDOW_POS X=\"162\" Y=\"63\" W=\"54\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_F2\"><WINDOW_POS X=\"252\" Y=\"63\" W=\"54\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_F3\"><WINDOW_POS X=\"342\" Y=\"63\" W=\"54\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_F4\"><WINDOW_POS X=\"432\" Y=\"63\" W=\"54\" H=\"18\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_TIME_BAR\"><WINDOW_POS X=\"12\" Y=\"246\" W=\"576\" H=\"5\" /><TEXTURE SizeX=\"512\" SizeY=\"512\">Interface_Main.dds</TEXTURE><TEXTURE_POS X=\"240\" Y=\"340\" W=\"195\" H=\"5\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_TIME_FILL\"><WINDOW_POS X=\"0\" Y=\"0\" W=\"576\" H=\"5\" /><TEXTURE SizeX=\"512\" SizeY=\"512\">Interface_Main.dds</TEXTURE><TEXTURE_POS X=\"240\" Y=\"346\" W=\"195\" H=\"5\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_CHECK_F1\"><WINDOW_POS X=\"144\" Y=\"65\" W=\"14\" H=\"14\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_CHECK_F2\"><WINDOW_POS X=\"234\" Y=\"65\" W=\"14\" H=\"14\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_CHECK_F3\"><WINDOW_POS X=\"324\" Y=\"65\" W=\"14\" H=\"14\" /></CONTROL>",
  "<CONTROL Local=\"Common\" Id=\"AUTO_PILOT_PAGE_CHECK_F4\"><WINDOW_POS X=\"414\" Y=\"65\" W=\"14\" H=\"14\" /></CONTROL>"
];
const all=defs.slice();for(const name of ['uiitemshop_live.xml','uilivesystems.xml']){const file=p.join(source,'=Document','GUI',name);if(!fs.existsSync(file)){console.log('Pending GUI fragment '+name);continue;}all.push(...(fs.readFileSync(file,'utf8').match(/<CONTROL\b[\s\S]*?<\/CONTROL>/g)||[]));}
const target=p.join(runtime,'data','gui','uiinnercfg06.xml'),backup=p.join(source,'_Backup','LiveSystems-20261101','RuntimeGUI','uiinnercfg06.xml');
let bytes=fs.readFileSync(target),text=bytes.toString('utf8');fs.mkdirSync(p.dirname(backup),{recursive:true});if(!fs.existsSync(backup))fs.writeFileSync(backup,bytes);
for(const control of all){const id=control.match(/Id="([^"]+)"/)[1],escaped=id.replace(/[.*+?^${}()|[\]\\]/g,'\\$&'),pattern=new RegExp('<CONTROL\\b[^>]*\\bId="'+escaped+'"[\\s\\S]*?<\\/CONTROL>','g');if(pattern.test(text))text=text.replace(pattern,control);else text=text.replace('</INTERFACE>',control+'\r\n</INTERFACE>');}
fs.writeFileSync(target,text,'utf8');
fs.mkdirSync(p.join(source,'BuildTools','LiveSystems'),{recursive:true});fs.writeFileSync(p.join(source,'BuildTools','LiveSystems','uiautobot_live.xml'),'<?xml version="1.0" encoding="UTF-8"?>\n<INTERFACE>\n'+defs.join('\n')+'\n</INTERFACE>\n');
console.log('Merged '+all.length+' feature controls into runtime GUI (UTF8).');
