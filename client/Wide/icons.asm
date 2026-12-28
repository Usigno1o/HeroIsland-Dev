.386
.model flat
.code
; EAX = icon resolved by ID. Reposition before registering tooltip handlers.
layoutIcon:
 test eax,eax
 jnz found
 pop edx
 xor eax,eax
 jmp near ptr failed
found:
 push eax
 mov ecx,[ebp-10h]
 mov edx,ecx
 shr edx,3
 imul edx,edx,35
 add edx,2
 sub edx,[eax+28h]
 push edx
 and ecx,7
 imul ecx,ecx,24
 add ecx,184
 sub ecx,[eax+24h]
 push ecx
 mov ecx,eax
 mov edx,[eax]
 call dword ptr [edx+30h]
 pop eax
 mov ecx,[ebp-10h]
 mov edx,[ebp-48h]
 ret
failed:
 db 0e9h
 dd 0
end
