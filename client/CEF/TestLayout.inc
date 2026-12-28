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
