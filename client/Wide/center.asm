.386
.model flat
option casemap:none
.code
public _layout
_layout:
 jmp near ptr popup
 jmp near ptr mapTitle
 jmp near ptr middle
 jmp near ptr above
 jmp near ptr floating
 jmp near ptr below
 jmp near ptr scroll
popup:
 ; Return dx and dy in EAX/ECX for the stock recursive MoveWindow.
 mov edx,[ebp-4]
 mov eax,WW
 sub eax,[edx+24h]
 sub eax,[edx+2ch]
 sar eax,1
 mov ecx,HH
 sub ecx,[edx+28h]
 sub ecx,[edx+30h]
 sar ecx,1
 ret
mapTitle:
 mov ecx,[ebp-4]
 mov eax,WW
 sub eax,[ecx+24h]
 sub eax,[ecx+2ch]
 sar eax,1
 add [ecx+24h],eax
 add [ecx+2ch],eax
 mov eax,214
 sub eax,[ecx+28h]
 sub eax,[ecx+30h]
 sar eax,1
 add [ecx+28h],eax
 add [ecx+30h],eax
 ret
middle:
 mov edx,(HH-700)/2
 jmp hint
above:
 mov edx,20
 jmp hint
floating:
 mov edx,(HH-700)/2
 jmp hint
below:
 mov edx,HH-700
hint:
 add [eax+4],edx
 add [eax+0ch],edx
 mov edx,WW
 sub edx,[eax]
 sub edx,[eax+8]
 sar edx,1
 add [eax],edx
 add [eax+8],edx
 mov edx,[eax]
 mov [ebp-1ch],edx
 ret
scroll:
 ; Only the stock right-hand templates. Do not move hidden and full-width windows.
 cmp dword ptr [ecx],650
 jne guide
 cmp dword ptr [ecx+8],930
 je rightEdge
 ret
guide:
 cmp dword ptr [ecx],600
 jne tall
 cmp dword ptr [ecx+8],935
 je rightEdge
 cmp dword ptr [ecx+8],930
 jne unchanged
 cmp dword ptr [ecx+0ch],650
 jne rightEdge
 add dword ptr [ecx+4],HH-710
 add dword ptr [ecx+0ch],HH-710
 jmp rightEdge
tall:
 cmp dword ptr [ecx],590
 jne unchanged
 cmp dword ptr [ecx+8],920
 jne unchanged
rightEdge:
 add dword ptr [ecx],WW-1000
 add dword ptr [ecx+8],WW-1000
unchanged:
 ret
end
