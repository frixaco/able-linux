set pagination off
set print thread-events off
handle SIGSEGV nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
break *__aw_kernel32_CreateProcessA
commands
silent
printf "CREATE from %p (%p/%p) cb %d\n", *(void **)$rsp, $rcx, $rdx, **(int **)($rsp+72)
if $rcx
x/s $rcx
end
if $rdx
x/s $rdx
end
continue
end
break *__aw_kernel32_CreateNamedPipeA
commands
silent
printf "PIPE %s\n", $rcx
continue
end
break *__aw_kernel32_GetVolumeNameForVolumeMountPointW
commands
silent
printf "MOUNT %p ", *(void **)$rsp
x/sh $rcx
continue
end
break *0x1431f8f20
commands
silent
printf "LOOKUP %p vtable %p\n",$rcx,$rax
set $f=*(void**)($rax+0x760)
x/30i $f
continue
end
break *0x1431f8f26
commands
silent
printf "RESULT\n"
x/5gx $rax
quit
end
run
