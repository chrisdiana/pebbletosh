/* node tests/test_config.js */
'use strict';
var assert=require('assert'), api=require('../src/pkjs/index'), page=require('../src/pkjs/config_page');
assert.strictEqual(api.crc32('123456789'),0xcbf43926);
api.validFile({name:'hello.js',content:'print(1);\n'});
api.validFile({path:'Work/hello.js',content:''});
api.validFile({path:'Work',kind:2});
var pixels=String.fromCharCode(160).repeat(3072);
assert.strictEqual(api.decode64(api.encode64(pixels)),pixels);
api.validFile({path:'Art/p.paint',kind:3,data:api.encode64(pixels)});
assert.throws(function(){api.validFile({path:'p.paint',kind:3,content:String.fromCharCode(255).repeat(3072)});});
assert.throws(function(){api.validPath('a/../x.txt');});
api.validFile({name:'<a> & \"quote\".js',content:''});
['/hi.txt','a\\hi.txt','.txt','UPPER.JS','x.exe','xxxxxxxxxxxxxxxxxxxxxxxx.txt'].forEach(function(name){assert.throws(function(){api.validFile({name:name,content:''});});});
assert.throws(function(){api.validFile({name:'x.txt',content:'é'});});
assert.throws(function(){api.validFile({name:'x.txt',content:'x'.repeat(2049)});});
var html=page.html();assert(html.indexOf('Pebble.sendMessage')>=0);assert(html.indexOf('Blob')>=0);assert(html.indexOf('textarea')>=0);assert(!/<script[^>]+src=/.test(html));
new Function(html.match(/<script>([\s\S]*)<\/script>/)[1]);
var contents='abc'.repeat(180), stored='', trace=[], bridge, corrupt=false, fail=false, conflict=false;
var pebble={sendAppMessage:function(d,ok,no){trace.push(d);if(fail)return no();ok();var r={100:d[100],101:d[101],102:0};switch(d[100]) {
 case 1:if(d[108])r[102]=1;else Object.assign(r,{103:1,104:2,105:'test.txt',106:contents.length});break;
 case 2:if(conflict){r[102]=7;break;}Object.assign(r,{103:1,104:2,105:'test.txt',106:contents.length,107:api.crc32(contents)+(corrupt?1:0),108:d[108],109:contents.slice(d[108],d[108]+192)});break;
 case 3:stored='';break;
 case 4:assert.strictEqual(d[108],stored.length);assert(d[109].length<=192);stored+=Array.isArray(d[109])?String.fromCharCode.apply(null,d[109]):d[109];break;
 case 5:break;
 }setImmediate(function(){bridge.receive({payload:r});});}};
bridge=api.createBridge(pebble);
function call(data){return new Promise(function(resolve){bridge.handle(data,resolve);});}
(async function(){
 var r=await call({action:'list'});assert.strictEqual(r.result[0].name,'test.txt');
 r=await call({action:'export',id:1,rev:2});assert.strictEqual(r.result.content,contents);
 r=await call({action:'import',file:{name:'new.js',content:contents}});assert(!r.error);assert.strictEqual(stored,contents);
 r=await call({action:'import',file:{path:'Art/p.paint',kind:3,data:api.encode64(pixels)}});assert(!r.error);assert.strictEqual(stored,pixels);
 assert(trace.some(function(d){return d[100]===3&&d[111]===3&&d[105]==='Art/p.paint';}));
 assert(trace.some(function(d){return d[100]===3&&d[107]===api.crc32(contents)&&d[110]===0;}));
 r=await call({action:'import',file:{name:'test.txt',content:'',id:1,rev:2,overwrite:true}});assert(!r.error);assert.strictEqual(stored,'');
 assert(trace.some(function(d){return d[100]===3&&d[110]===1&&d[104]===2;}));
 corrupt=true;r=await call({action:'export',id:1,rev:2});assert(/checksum/.test(r.error));corrupt=false;
 conflict=true;r=await call({action:'export',id:1,rev:2});assert(/rejected/.test(r.error));conflict=false;
 fail=true;r=await call({action:'list'});assert(/reach/.test(r.error));fail=false;
 var timeout,slow=api.createBridge({sendAppMessage:function(){}},{set:function(fn){timeout=fn;return 1;},clear:function(){}}),reply;
 slow.handle({action:'list'},function(r){reply=r;});slow.receive({payload:{100:1,101:999,102:0}});assert(!reply);timeout();assert(/timed out/.test(reply.error));
 console.log('config tests passed');
})().catch(function(e){console.error(e);process.exitCode=1;});
