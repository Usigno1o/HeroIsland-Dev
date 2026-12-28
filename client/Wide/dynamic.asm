.386
.model flat
option casemap:none
.code
public _dispatch
_dispatch:
 jmp near ptr chat
 jmp near ptr systemtab
 jmp near ptr visible
 jmp near ptr beginMsg
 jmp near ptr endMsg
chat:
 mov [ebp-7ch],ecx
 mov eax,[ebp+8]
 mov edx,602+DELTA
 cmp dword ptr [ecx+420h],0
 je place
 cmp dword ptr [ecx+3bch],0
 je place
 sub edx,36
 jmp place
systemtab:
 mov [ebp-7ch],ecx
 mov eax,[ebp+8]
 mov edx,602+DELTA
place:
 cmp dword ptr [eax+0ch],566
 jne anchored
 add dword ptr [eax+4],DELTA
anchored:
 mov [eax+0ch],edx
 ret
visible:
 mov [ebp-4],ecx
 xor eax,eax
 cmp dword ptr [ecx+190h],0
 je done
 cmp dword ptr [ecx+12ch],0
 je done
 mov eax,[ebp+8]
done:
 ret
beginMsg:
 mov dword ptr [edx+68h],1
 jmp update
endMsg:
 mov dword ptr [eax+68h],0
update:
 pushad
 mov esi,[ebp-38h]
 sub esi,128h
 lea edi,[esi-290h]
 cmp dword ptr [edi+108h],0
 je skip
 cmp dword ptr [edi+38h],401
 jne skip
 cmp dword ptr [esi+38h],406
 jne skip
 lea eax,[edi+24h]
 push eax
 mov ecx,edi
 mov eax,[ecx]
 call dword ptr [eax+24h]
 push 1
 mov ecx,esi
 mov edx,[ecx]
 call dword ptr [edx+0ch]
skip:
 popad
 ret
end
