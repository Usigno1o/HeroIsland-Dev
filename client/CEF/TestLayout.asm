.386
.model flat
option casemap:none
extern _ExitProcess@4:proc
.data
tbl dd offset getWnd,11 dup(0),offset moveWnd
wnd dd offset tbl,8 dup(0),312,243,462,464,0,150
.code
getWnd:
 mov eax,offset wnd
 ret 4
moveWnd:
 mov eax,[esp+4]
 mov edx,[esp+8]
 add [ecx+24h],eax
 add [ecx+28h],edx
 add [ecx+2ch],eax
 add [ecx+30h],edx
 ret 8
public _entry
_entry:
 mov ebp,esp
 sub esp,12
 mov dword ptr [ebp-8],offset wnd
 mov dword ptr [ebp-4],150
 mov ecx,150
 call createPanel
 cmp [wnd+24h],565
 jne fail
 cmp [wnd+28h],289
 jne fail
 mov [wnd+24h],420
 mov [wnd+28h],588
 mov ecx,offset wnd
 call showBar
 call verify
 mov [wnd+24h],410
 mov [wnd+28h],360
 mov ecx,offset wnd
 call showBar
 call verify
 mov ecx,offset wnd
 call showBar
 call verify
 push 0
 call _ExitProcess@4
verify:
 cmp [wnd+24h],553
 jne fail
 cmp [wnd+28h],411
 jne fail
 ret
fail:
 push 1
 call _ExitProcess@4

createPanel:
 push ecx
 mov ecx,[ebp-8]
 mov eax,[ecx]
 call dword ptr [eax]
 test eax,eax
 jz finish
 mov edx,[ebp-4]
 cmp [eax+38h],edx
 jne finish
 ; Keep portrait, dynamic tooltips and temporary menus in their own positions.
 cmp edx,89
 jne checkPK
 mov dword ptr [eax+24h],182
 mov dword ptr [eax+28h],0
 mov dword ptr [eax+2ch],378
 mov dword ptr [eax+30h],108
 jmp finish
checkPK:
 cmp edx,67
 jne otherPanel
 mov edx,150
 sub edx,[eax+24h]
 mov ecx,79
 sub ecx,[eax+28h]
 push ecx
 jmp shift
otherPanel:
 cmp edx,150
 jne notSettings
 ; Center the actual Esc rectangle once, including all child buttons.
 mov edx,1280
 sub edx,[eax+24h]
 sub edx,[eax+2ch]
 sar edx,1
 mov ecx,800
 sub ecx,[eax+28h]
 sub ecx,[eax+30h]
 sar ecx,1
 push ecx
 jmp shift
notSettings:
 cmp edx,55
 je finish
 cmp edx,77
 je finish
 cmp edx,54
 je finish
 cmp edx,53
 je finish
 mov ecx,[eax+2ch]
 sub ecx,[eax+24h]
 jle finish
 mov ecx,[eax+30h]
 sub ecx,[eax+28h]
 jle finish
 cmp edx,52
 je bottomLeft
 cmp edx,401
 je bottomLeft
 cmp edx,56
 je bottomCenter
 cmp edx,58
 je bottomCenter
 cmp edx,72
 je topRight
 cmp edx,61
 je topCenter
 ; Window or panel centre, doubled to avoid rounding.
 mov ecx,[eax+24h]
 add ecx,[eax+2ch]
 mov edx,140
 cmp ecx,400
 jg rightTest
 xor edx,edx
rightTest:
 cmp ecx,1600
 jl vertical
 mov edx,280
vertical:
 mov ecx,[eax+28h]
 add ecx,[eax+30h]
 cmp ecx,320
 jl topEdge
 cmp ecx,1080
 jg bottomEdge
 push 50
 jmp shift
topCenter:
 mov edx,140
 jmp topEdge
topRight:
 mov edx,280
topEdge:
 push 0
 jmp shift
bottomLeft:
 xor edx,edx
 jmp bottomEdge
bottomCenter:
 mov edx,140
bottomEdge:
 push 100
shift:
 push edx
 mov ecx,eax
 mov edx,[eax]
 call dword ptr [edx+30h]
finish:
 ret

showBar:
 push ebp
 mov ebp,esp
 sub esp,20h
 mov [ebp-4],ecx
 mov edx,411
 sub edx,[ecx+28h]
 push edx
 mov edx,553
 sub edx,[ecx+24h]
 push edx
 mov eax,[ecx]
 call dword ptr [eax+30h]
 mov ecx,[ebp-4]
 jmp near ptr resumeBar
resumeBar:

 mov esp,ebp
 pop ebp
 ret
end

