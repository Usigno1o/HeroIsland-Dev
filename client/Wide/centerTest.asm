.386
.model flat
option casemap:none
extern _layout:near
extern _ExitProcess@4:proc
.data
wnd dd 9 dup(0),340,130,640,265
titleBox dd 9 dup(0),250,135,750,285
msg dd 10,150,1010,225
guide dd 600,400,930,650
helper dd 650,200,930,460
hiddenWin dd 16384,10,16684,310
.code
public _entry
_entry:
 mov ebp,esp
 sub esp,64
 mov dword ptr [ebp-4],offset wnd
 call _layout
 cmp eax,WW/2-490
 jne fail
 cmp ecx,HH/2-198
 jne fail
 mov dword ptr [ebp-4],offset titleBox
 call _layout+5
 cmp dword ptr [titleBox+24h],WW/2-250
 jne fail
 cmp dword ptr [titleBox+28h],32
 jne fail
 mov eax,offset msg
 call _layout+15
 cmp dword ptr [ebp-1ch],WW/2-500
 jne fail
 cmp dword ptr [msg+4],170
 jne fail
 mov ecx,offset guide
 call _layout+30
 cmp dword ptr [guide+8],WW-70
 jne fail
 cmp dword ptr [guide+12],HH-60
 jne fail
 mov ecx,offset helper
 call _layout+30
 cmp dword ptr [helper+8],WW-70
 jne fail
 mov eax,[helper+12]
 cmp eax,[guide+4]
 jge fail
 mov ecx,offset hiddenWin
 call _layout+30
 cmp dword ptr [hiddenWin],16384
 jne fail
 push 0
 call _ExitProcess@4
fail:
 push 1
 call _ExitProcess@4
end
