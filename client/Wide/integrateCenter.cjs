const fs=require('fs'),assert=require('assert/strict')
for(const [name,w] of [['notebookFix.cjs',1280],['fix.cjs',1600]]){
 const old=fs.readFileSync(name,'utf8'),start=old.indexOf('const files=[]'),stop=old.indexOf('for(const [name,h]')
 assert(start>0&&stop>start)
 fs.writeFileSync(name+'.beforeCenter',old,{flag:'wx'})
 const next=old.replace('const files=[]',"const files=[]\nrequire('./center.cjs')("+w+",files)\ndelete hashes['ChatClient.dll']")
 fs.writeFileSync(name,next)
}
