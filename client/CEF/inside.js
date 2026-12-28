document.head.insertAdjacentHTML('beforeend','<style>body{padding:0;display:block;background:#102345;overflow:hidden}main{width:100%;height:618px;display:flex;flex-direction:column;border-radius:12px}header{padding:14px 18px}h1{font-size:26px;margin:6px 0}section{flex:1;min-height:0;display:flex;flex-direction:column;padding:12px 12px 0}#list{display:grid;grid-template-columns:1fr;flex:1;min-height:0;height:auto}nav{flex:none;margin:7px 0}nav button{padding:7px 10px}footer{padding:12px 15px}article button:first-child{padding:10px 14px}</style>')
const back=document.createElement('button');
back.id='back';back.textContent='×';
document.querySelector('header').append(back);
document.head.insertAdjacentHTML('beforeend','<style>body{cursor:default}button,a[href]{cursor:pointer}input[type=search]{cursor:text}button:disabled,[aria-disabled=true]{cursor:not-allowed}</style>');
const field=document.getElementById('q');
field.onfocus=()=>CefSharp.PostMessage('focus');
field.onblur=()=>CefSharp.PostMessage('blur');
document.getElementById('list').addEventListener('click',e=>{if(e.target.closest('article'))CefSharp.PostMessage('picked')});
requestAnimationFrame(()=>requestAnimationFrame(()=>CefSharp.PostMessage('ready')));

