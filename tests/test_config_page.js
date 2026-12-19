'use strict';
const assert=require('assert'),vm=require('vm'),api=require('../src/pkjs/index'),page=require('../src/pkjs/config_page');
const elements={},documents=[],imports=[],downloads=[];
function element(){return {textContent:'',value:'',files:[],checked:false,hidden:false,dataset:{},children:[],appendChild(x){this.children.push(x);},focus(){},select(){}};}
function el(id){return elements[id]||(elements[id]=element());}
let next=1;
const context={console,Promise,Uint8Array,Error,JSON,Object,Array,String,confirm:()=>true,
 atob:s=>Buffer.from(s,'base64').toString('binary'),btoa:s=>Buffer.from(s,'binary').toString('base64'),
 Blob:function(parts,options){this.parts=parts;this.options=options;},URL:{createObjectURL(blob){downloads.push(blob);return 'blob:test';},revokeObjectURL(){}},
 document:{getElementById:el,createElement:element,body:{classList:{add(){},remove(){}}},execCommand(){}},
 Pebble:{sendMessage(channel,data){assert.strictEqual(channel,'pkjs');if(data.action==='list')return Promise.resolve({result:documents.map(x=>Object.assign({},x))});if(data.action==='export'){const f=documents.find(x=>x.id===data.id);return Promise.resolve({result:Object.assign({},f)});}if(data.action==='import'){const f=api.validFile(data.file);imports.push(f);let old=documents.find(x=>x.path===f.path);if(old&&!f.overwrite)return Promise.resolve({error:'Exists'});if(old)Object.assign(old,f,{rev:old.rev+1});else documents.push(Object.assign({},f,{id:next++,rev:1,length:f.content.length,data:f.kind===3?api.encode64(f.content):undefined}));return Promise.resolve({result:{}});}throw Error('Unexpected action');}},
 FileReader:function(){this.readAsText=f=>{this.result=f.text;this.onload();};this.readAsArrayBuffer=f=>{this.result=f.bytes.buffer;this.onload();};}
};context.window=context;
const script=page.html().match(/<script>([\s\S]*)<\/script>/)[1];vm.runInNewContext(script,context);
async function settle(){for(let i=0;i<15;i++)await new Promise(resolve=>setImmediate(resolve));}
async function choose(name,text,bytes){el('choose').files=[{name,size:bytes?bytes.length:text.length,text,bytes}];el('import').onclick();await settle();}
(async()=>{
 await settle();
 await choose('old.json',JSON.stringify({format:'pebble-macintosh-backup',version:1,files:[{name:'old.txt',content:'legacy'}]}));
 assert.strictEqual(imports[0].path,'old.txt');
 const pixels=String.fromCharCode(160).repeat(3072);
 await choose('new.json',JSON.stringify({format:'pebble-macintosh-backup',version:2,files:[{path:'Art/one.paint',kind:3,flags:1,data:api.encode64(pixels)},{path:'Art',kind:2}]}));
 assert.deepStrictEqual(imports.slice(1).map(x=>x.path),['Art','Art/one.paint']);assert.strictEqual(imports[2].content,pixels);assert.strictEqual(imports[2].flags,1);
 const before=imports.length;await choose('old.txt','changed');assert.strictEqual(imports.length,before);assert(/already exists/.test(el('status').textContent));
 el('overwrite').checked=true;await choose('old.txt','changed');assert(imports[imports.length-1].overwrite);
 el('backup').onclick();await settle();const backup=JSON.parse(downloads[downloads.length-1].parts[0]);assert.strictEqual(backup.version,2);assert.strictEqual(backup.files.find(f=>f.kind===3).data,api.encode64(pixels));assert(backup.files.some(f=>f.path==='Art'&&f.kind===2));
 const bytes=new Uint8Array(3080);bytes.set([80,77,80,84,1,96,64,4]);bytes.fill(0x21,8);el('destination').value='Art';await choose('two.paint','',bytes);assert.strictEqual(imports[imports.length-1].path,'Art/two.paint');assert.strictEqual(imports[imports.length-1].content,String.fromCharCode(0x21).repeat(3072));
 const count=imports.length;bytes[0]=0;await choose('bad.paint','',bytes);assert.strictEqual(imports.length,count);assert(/PMPT/.test(el('status').textContent));
 console.log('Offline page v1/v2 backups, folder ordering, explicit overwrite and PMPT import tests passed.');
})().catch(e=>{console.error(e);process.exitCode=1;});
