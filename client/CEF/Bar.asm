.386
.model flat
option casemap:none
.code
; Common CProcessBarWnd::__ShowWnd, including CLUAProcessBarWnd.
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
end
