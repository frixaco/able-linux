set pagination off
set print thread-events off
handle SIGSEGV nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
break *__aw_kernel32_GetTempPathW
commands
silent
printf "TMPDIR: length %u from %p\n", $rcx, *(void **)$rsp
continue
end
break *__aw_shell32_SHGetKnownFolderPath
commands
silent
printf "KNOWN: %08x flags %x from %p\n", *(unsigned *)$rcx, $rdx, *(void **)$rsp
continue
end
break *__aw_kernel32_GetDriveTypeW
commands
silent
printf "DRIVE from %p: ", *(void **)$rsp
if $rcx != 0
x/sh $rcx
else
printf "null\n"
end
continue
end
break *__aw_kernel32_GetDiskFreeSpaceExW
commands
silent
printf "SPACE from %p: ", *(void **)$rsp
if $rcx != 0
x/sh $rcx
else
printf "null\n"
end
continue
end
break *__aw_kernel32_GetEnvironmentVariableW
commands
silent
printf "ENV from %p: ", *(void **)$rsp
x/sh $rcx
continue
end
run
