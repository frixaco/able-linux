set pagination off
set confirm off
set print thread-events off
handle SIGSEGV nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
break *__aw_user32_SetWindowPos
commands
silent
printf "POS %p %d %d %x from %p\n", $rcx, *(int*)($rsp+40), *(int*)($rsp+48), *(int*)($rsp+56), *(void**)$rsp
if *(int*)($rsp+48) == 656
x/25i *(void**)$rsp - 80
bt 13
quit
end
continue
end
break *__aw_user32_AdjustWindowRectExForDpi
break *__aw_user32_AdjustWindowRectEx
commands 2 3
silent
printf "ADJUST %d %d %d %d style=%x menu=%d ex=%x from %p\n", *(int*)$rcx, *(int*)($rcx+4), *(int*)($rcx+8), *(int*)($rcx+12), $rdx,$r8,$r9,*(void**)$rsp
continue
end
break *__aw_user32_GetSystemMetrics
break *__aw_user32_GetSystemMetricsForDpi
commands 4 5
silent
printf "METRIC %d from %p\n", $rcx, *(void**)$rsp
continue
end
break *__aw_user32_GetMenuBarInfo
commands
silent
printf "MENU %p %d %d size %d from %p\n", $rcx, $rdx, $r8, *(int*)$r9, *(void**)$rsp
continue
end
break *__aw_dwmapi_DwmGetCompositionTimingInfo
commands
silent
printf "DWM %p size %d from %p\n",$rcx,*(int*)$rdx, *(void**)$rsp
continue
end
break *__aw_msvcrt__wgetenv
commands
silent
printf "WENV from %p ", *(void**)$rsp
x/sh $rcx
continue
end
break *__aw_kernel32_FindFirstFileExW
commands
silent
printf "FIND from %p ", *(void**)$rsp
x/sh $rcx
continue
end
break *__aw_kernel32_GetFinalPathNameByHandleW
commands
silent
printf "FINAL %p size %d flags %x from %p\n", $rcx,$r8,$r9, *(void**)$rsp
continue
end
run
