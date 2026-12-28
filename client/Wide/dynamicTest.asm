.386
.model flat
option casemap:none
EXTERN _dispatch:NEAR
EXTERN _ExitProcess@4:PROC
.data
vtable dd 3 dup(0),offset show,5 dup(0),offset layout
buffer dd 320 dup(0)
frame dd 64 dup(0)
shown dd 0
.code
layout:
 push ebp
 mov ebp,esp
 sub esp,80h
 call _dispatch
 mov esp,ebp
 pop ebp
 ret 4
show:
 push ebp
 mov ebp,esp
 sub esp,8
 call _dispatch+10
 mov shown,eax
 mov esp,ebp
 pop ebp
 ret 4
public _entry
_entry:
 lea ebp,frame+160
 lea ebx,buffer
 lea esi,[ebx+290h]
 mov dword ptr [ebx],offset vtable
 mov dword ptr [esi],offset vtable
 mov dword ptr [ebx+38h],401
 mov dword ptr [esi+38h],406
 mov dword ptr [ebx+108h],1
 mov dword ptr [esi+12ch],1
 lea edx,[esi+128h]
 mov [ebp-38h],edx
 mov dword ptr [ebx+28h],406
 mov dword ptr [ebx+30h],566
 lea eax,[ebx+24h]
 push eax
 mov ecx,ebx
 call layout
 cmp dword ptr [ebx+30h],602+DELTA
 jne fail
 mov edx,[ebp-38h]
 mov edi,100
again:
 call _dispatch+15
 cmp dword ptr [ebx+30h],566+DELTA
 jne fail
 cmp shown,1
 jne fail
 mov eax,edx
 call _dispatch+20
 cmp dword ptr [ebx+30h],602+DELTA
 jne fail
 cmp shown,0
 jne fail
 cmp dword ptr [ebx+28h],406+DELTA
 jne fail
 dec edi
 jnz again
 mov dword ptr [ebx+108h],0
 call _dispatch+15
 cmp shown,0
 jne fail
 lea eax,[ebx+24h]
 mov [ebp+8],eax
 mov ecx,ebx
 call _dispatch+5
 cmp dword ptr [ebx+30h],602+DELTA
 jne fail
 push 0
 call _ExitProcess@4
fail:
 push 1
 call _ExitProcess@4
end

