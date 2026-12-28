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


