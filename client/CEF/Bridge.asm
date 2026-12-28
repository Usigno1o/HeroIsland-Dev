.386
.model flat
.code
public _start
_start:
 jmp near ptr draw
 jmp near ptr events
 jmp near ptr pickCursor
pickCursor:
 ; 0 keeps the world cursor. Positive values encode a native cursor index plus one.
 push ecx
 call findPanel
 test eax,eax
 jz originalCursor
 push 0
 push 0
 push 20h
 call eax
 add esp,12
 test eax,eax
 jz originalCursor
 pop ecx
 dec eax
 ret
originalCursor:
 pop ecx
 mov eax,[ecx+8ch]
 ret
findPanel:
 push ebx
 call here
here:
 pop ebx
 sub ebx,here-_start
 mov eax,modName-_start
 add eax,ebx
 push eax
 call dword ptr [ebx+4a110h-49600h]
 test eax,eax
 jz missing
 mov edx,procName-_start
 add edx,ebx
 push edx
 push eax
 call dword ptr [ebx+4a038h-49600h]
missing:
 pop ebx
 ret
draw:
 call findPanel
 test eax,eax
 jz finish
 push 0
 push dword ptr [ebp+8]
 push 0fh
 call eax
 add esp,12
finish:
 mov esp,ebp
 pop ebp
 ret 4
events:
 call findPanel
 test eax,eax
 jz forward
 push dword ptr [ebp+10h]
 push dword ptr [ebp+0ch]
 push dword ptr [ebp+08h]
 call eax
 add esp,12
 test eax,eax
 jz forward
 xor eax,eax
 mov esp,ebp
 pop ebp
 ret 12
forward:
 cmp dword ptr [ebp+8],200h
 db 0e9h
 dd 22115h-49600h-($-_start)-4
modName db 'WebUI.dll',0
procName db 'SkyDispatch',0
end



