const fs=require('fs'),assert=require('assert/strict')
process.chdir(__dirname)
for(const [name,dy,next] of [['notebookFix',100,'34896610C487DB9AEC5CD9658B1BDD81A003FEAA20D64472E97A5D20A7BFFD82'],['fix',200,'F20FAC36933CC88C799BF1455BF6DB4C81DCA36718B310630D9E2E54F51EF7CA']]){
 const f=name+'.cjs',s=fs.readFileSync(f,'utf8'),line=s.split('\n').find(l=>l.includes("if(name==='ChatClient.dll'&&hash(live)"))
 assert(line)
 const replacement=" if(name==='ChatClient.dll'&&hash(live)==='"+next+"')continue\n"+line.replace(')continue',"){files.push({path,live,b:require('./strip.cjs')(Buffer.from(live),"+dy+")});continue}")
 fs.writeFileSync(f+'.beforeStrip',s,{flag:'wx'})
 fs.writeFileSync(f,s.replace(line,replacement))
}
const file='hud.cjs',s=fs.readFileSync(file,'utf8')
fs.writeFileSync(file+'.beforeStrip',s,{flag:'wx'})
fs.writeFileSync(file,s.replace('assert(hash(live)===sha||live.equals(b),path)',"const prior=live.equals(b);if(file==='ChatClient.dll')require('./strip.cjs')(b,dy);assert(hash(live)===sha||prior||live.equals(b),path)"))
