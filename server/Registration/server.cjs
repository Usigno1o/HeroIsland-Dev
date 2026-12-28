'use strict';
const http = require('node:http');
const {createHash,randomBytes} = require('node:crypto');
const {execFile} = require('node:child_process');
const path = require('node:path');
const fs = require('node:fs');
function account(data, check=false) {
  const {name,password}=data||{};
  if(typeof name!=='string'||typeof password!=='string'||!/^[a-z][a-z0-9]{3,15}$/.test(name)||
     name.startsWith('yxdplayerbot')||!/^[a-zA-Z0-9]{8,16}$/.test(password))return Promise.resolve('invalid');
  // Original LoginLinkSink wire compatibility. Never log the input or the digest.
  const digest=createHash('sha1').update(password,'ascii').digest('hex');
  return new Promise(resolve=>{
    const child=execFile(process.env.ISLAND_PWSH||'pwsh.exe',
      ['-NoProfile','-NonInteractive','-File',path.join(__dirname,'account.ps1'),...(check?['-Check']:[])],
      {windowsHide:true,timeout:12000,cwd:__dirname},(err,out,stderr)=>{
        if(check&&err)console.error(stderr.slice(0,180));
        resolve(err?'offline':out.trim());
      });
    child.stdin.on('error',()=>{});
    child.stdin.end(JSON.stringify({name,digest})+'\n');
  });
}
function service(register=account){
  let busy=false, attempts=[];
  return http.createServer({requestTimeout:5000,headersTimeout:4000,maxHeaderSize:4096},async(req,res)=>{
    function reply(code){
      res.writeHead(code,{'Cache-Control':'no-store','Connection':'close'});
      res.end();
    }
    if(req.headers.host!=='127.0.0.1:14203'||req.headers.origin||req.method!=='POST'||req.url!=='/register'||
       req.headers['content-type']!=='application/json'||req.headers['x-island']!=='launcher')return reply(403);
    if(!(Number(req.headers['content-length'])<=512))return reply(413);
    attempts=attempts.filter(t=>Date.now()-t<60000);
    if(busy||attempts.length>=8)return reply(429);
    attempts.push(Date.now());
    let data;
    try{
      let body='';
      for await (const chunk of req)body+=chunk.toString('latin1');
      data=JSON.parse(body);
    }catch{return reply(400);}
    if(busy)return reply(429);
    busy=true;
    try{
      const result=await register(data);
      reply(({created:201,taken:409,invalid:400})[result]||503);
    }catch{reply(503);}finally{busy=false;}
  });
}
module.exports={service,account};
if(require.main===module){
  const status=path.join(__dirname,'status.txt');
  const db=path.join(__dirname,'../../build/TestDatabaseStatus.txt');
  const read=()=>{try{return fs.readFileSync(db,'utf8').trim();}catch{return '';}};
  const initial=read();
  function report(s){fs.writeFileSync(status,s);console.log(s);}
  if(process.argv.includes('--check')){
    account({name:'qa'+randomBytes(6).toString('hex'),password:randomBytes(8).toString('hex')},true)
      .then(r=>{console.log(r);process.exitCode=r==='checked'?0:1;});
  }else{
    if(!/^READY PID=\d+$/.test(initial))throw Error('Test SQL is not ready');
    const server=service();
    server.listen(14203,'127.0.0.1',()=>report('READY '+process.pid));
    const timer=setInterval(()=>{
      if(read()!==initial||fs.existsSync(path.join(__dirname,'stop.flag'))){
        clearInterval(timer);server.close(()=>report('STOPPED'));
      }
    },2000);
  }
}
