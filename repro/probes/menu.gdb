set pagination off
set confirm off
set print thread-events off
handle SIGSEGV nostop noprint pass
handle SIGUSR1 nostop noprint pass
handle SIGUSR2 nostop noprint pass
break *bar_layout if ((aw_menu *)$rdi)->n > 2
commands
silent
set $m = (aw_menu *)$rdi
printf "MENU %d items\n", $m->n
p $m->it[0]@3
disable 1
continue
end
break *__aw_user32_SetWindowPos if *(int*)($rsp+48)==648
commands
silent
set $w = (aw_win *)aw_win_from_hwnd((void*)$rcx)
p $w->client
p $w->rect
set $m = (aw_menu *)aw_menu_get($w->menu)
p $m->it[0]@3
quit
end
run
