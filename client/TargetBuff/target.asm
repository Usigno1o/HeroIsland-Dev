.386
.model flat
option casemap:none
.code
lookup:
 mov eax,[ebp-14h]
 cmp eax,8
 jae extra
 add eax,9
 push eax
 mov ecx,[ebp-50h]
 mov edx,[ecx]
 call dword ptr [edx+1ch]
 test eax,eax
 jz failed
 cmp dword ptr [ebp-14h],0
 jne done
 mov edx,[ebp-50h]
 mov ecx,[edx+30h]
 sub ecx,[edx+28h]
 mov [edx+190h],ecx
done:
 ret
extra:
 ; Reuse the eight original StateBitmap templates. Preserve child 17 (boss).
 and eax,7
 add eax,9
 push eax
 mov ecx,[ebp+10h]
 mov edx,[ecx]
 call dword ptr [edx+30h]
 test eax,eax
 jz failed
 mov edx,[ebp-14h]
 add edx,100
 push edx
 push eax
 push dword ptr [ebp-50h]
 push dword ptr [ebp+8]
 db 0e8h
 dd 11111111h
 mov ecx,eax
 db 0e8h
 dd 22222222h
 test eax,eax
 jz failed
 push eax
 mov ecx,[ebp-14h]
 shr ecx,3
 imul ecx,24
 push ecx
 push 0
 mov ecx,eax
 mov edx,[ecx]
 call dword ptr [edx+30h]
 pop eax
 ret
failed:
 add esp,4
 xor eax,eax
 db 0e9h
 dd 33333333h
; UpdateState after population, immediately before clearing unused slots
sizeRows:
 mov ecx,[ebp-0ch]
 mov [ebp-8],ecx
 mov eax,[ebp-14h]
 mov edx,[eax+28h]
 add edx,[eax+190h]
 test ecx,ecx
 jz applySize
 dec ecx
 shr ecx,3
 imul ecx,24
 add edx,ecx
applySize:
 mov [eax+30h],edx
 ret
end
