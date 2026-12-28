set pagination off
set print thread-events off
handle SIGSEGV nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
break *__aw_kernel32_CreateProcessA
commands
silent
printf "CREATE from %p: %s cmd %s, cwd %s, cb %d\n", *(void **)$rsp, $rcx, $rdx, *(char **)($rsp+64), **(int **)($rsp+72)
continue
end
break *0x14478ec80
commands
silent
printf "TEMP %d: ", $eax
x/sh $rbp-96
continue
end
break *0x142ee1240
commands
silent
printf "MK from %p size %lu: ", *(void **)$rsp, *(long*)($rdx+16)
if *(long*)($rdx+24) > 7
x/sh *(void**)$rdx
else
x/sh $rdx
end
continue
end
break *0x142ee12b9
commands
silent
printf "FAILED caller %p\n", *(void **)($rsp+248)
x/6gx $r15
python
import struct
buf=gdb.selected_inferior().read_memory(int(gdb.parse_and_eval('$rsp')), 0x1400).tobytes()
print([(hex(i*8),hex(n)) for i,(n,) in enumerate(struct.iter_unpack('Q',buf)) if 0x140001000<=n<=0x145f78000][:36])
end
quit
end
run
