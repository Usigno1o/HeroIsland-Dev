.386
.model flat
option casemap:none
ExitProcess proto stdcall :DWORD
.data
vt dd offset findIcon, 6 dup(0), offset findIcon, 4 dup(0), offset moveIcon
parentObj dd offset vt, 100 dup(0)
resVt dd 12 dup(0), offset findIcon
resObj dd offset resVt
icon dd offset vt
.code
bad:
 invoke ExitProcess,1
findIcon:
 mov eax,[ebp-14h]
 and eax,7
 add eax,9
 cmp eax,[esp+4]
 je @F
 invoke ExitProcess,18
@@:
 mov eax,offset icon
 ret 4
factory:
 ret
makeIcon:
 mov eax,[ebp-14h]
 add eax,100
 cmp eax,[esp+16]
 je @F
 invoke ExitProcess,27
@@:
 cmp dword ptr [esp+8],offset parentObj
 je @F
 invoke ExitProcess,29
@@:
 mov eax,offset icon
 ret 16
moveIcon:
 mov eax,[ebp-14h]
 shr eax,3
 imul eax,24
 cmp eax,[esp+8]
 je @F
 invoke ExitProcess,37
@@:
 cmp dword ptr [esp+4],0
 je @F
 invoke ExitProcess,39
@@:
 ret 8
public _entry
_entry:
 sub esp,128
 lea ebp,[esp+96]
 mov dword ptr [ebp-50h],offset parentObj
 mov dword ptr [ebp+10h],offset resObj
 mov dword ptr [parentObj+28h],10
 mov dword ptr [parentObj+30h],108
 mov dword ptr [ebp-14h],0
createloop:
 call lookup
 cmp eax,offset icon
 je @F
 invoke ExitProcess,53
@@:
 inc dword ptr [ebp-14h]
 cmp dword ptr [ebp-14h],32
 jb createloop
 mov dword ptr [ebp-14h],offset parentObj
 mov dword ptr [ebp-0ch],32
shrink:
 call sizeRows
 mov eax,[ebp-0ch]
 cmp eax,[ebp-8]
 je @F
 invoke ExitProcess,63
@@:
 add eax,7
 shr eax,3
 test eax,eax
 jz empty
 dec eax
empty:
 imul eax,24
 add eax,108
 cmp eax,[parentObj+30h]
 je @F
 invoke ExitProcess,73
@@:
 dec dword ptr [ebp-0ch]
 jns shrink
 invoke ExitProcess,0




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
 call factory
 mov ecx,eax
 call makeIcon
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
 jmp bad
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

