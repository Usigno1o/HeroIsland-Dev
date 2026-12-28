; Entry replaces cmp [ecx],590 and returns its flags for the original jne.
.386
.model flat
.code
public _sky
_sky:
 cmp dword ptr [ecx],590
 jne done
 cmp dword ptr [ecx+4],110
 jne done
 cmp dword ptr [ecx+8],920
 jne done
 cmp dword ptr [ecx+12],625
 jne done
 pushad
 call base
base:
 pop ebx
 sub ebx,base-_sky
 push 0
 push 100000h
 push 3
 push 0
 push 0
 push 40000000h
 mov eax,pathName-_sky
 add eax,ebx
 push eax
 call dword ptr [ebx+4f018h-4eb5fh]
 cmp eax,-1
 je noReceiver
 push eax
 call dword ptr [ebx+4f010h-4eb5fh]
noReceiver:
 popad
done:
 cmp dword ptr [ecx],590
 ret
pathName db '\\.\pipe\IslandSkyScrollV1',0
end

