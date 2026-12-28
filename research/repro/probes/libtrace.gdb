set pagination off
set print thread-events off
set confirm off
handle SIGSEGV SIGUSR1 SIGUSR2 SIGPIPE nostop noprint pass
set $owner=0
set $io=0
set $handle=0
break *__aw_kernel32_ConnectNamedPipe if $rdx > $rsp && $rdx < $rsp+65536
commands
silent
set $owner=$_thread
set $io=$rdx
set $handle=$rcx
printf "STACK IO owner %d handle=%p ov=%p sp=%p caller=%p event=%p\n",$_thread,$handle,$io,$rsp,*(void**)$rsp,*(void**)($io+24)
continue
end
break *aw_pipe_cancel
commands
silent
printf "CANCEL request thread=%d obj=%p ov=%p\n",$_thread,$rdi,$rsi
bt 3
continue
end
break *__aw_kernel32_ExitThread if $_thread == $owner
commands
silent
printf "EXIT owner %d sp=%p active ov=%p\n", $_thread,$rsp,$io
x/4ag $io
continue
end
break runtime/k32_pipe.c:308
commands
silent
printf "CANCEL source thread %d\n", $_thread
bt 5
continue
end
break *aw_crash_report
commands
silent
set $sp0=((ucontext_t*)$rdx)->uc_mcontext.gregs[15]
printf "FAULT thread %d pc=%p sp=%p\n", $_thread,((ucontext_t*)$rdx)->uc_mcontext.gregs[16],$sp0
x/34ag $sp0-48
bt 9
thread apply all bt 4
continue
end
break *aw_iocp_complete if $edx == 0xc0000120
commands
silent
printf "CANCEL thread %d handle=%p ov=%p sp=%p\n", $_thread,$rdi,$rsi,$rsp
x/4ag $rsi
bt 3
continue
end
run
thread apply all bt 6
