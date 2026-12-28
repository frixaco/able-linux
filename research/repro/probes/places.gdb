set pagination off
handle SIGUSR1 SIGUSR2 SIGSEGV nostop noprint pass
python
import gdb
class Query(gdb.Breakpoint):
    def stop(self):
        print('query', self.location, *(str(gdb.parse_and_eval('$'+x)) for x in ('rsi','r14','rbx')),flush=True)
        if self.location=='*0x14033865b': print(gdb.execute('x/4wd $rsi',to_string=True),flush=True)
        return False
main = gdb.current_progspace().filename.endswith('/Live')
print(gdb.current_progspace().filename, main, flush=True)
for site in ([0x142f63a61,0x142f52c02,0x142f52daf,0x142f63bf6] if main else [0x1403384f1,0x140338590,0x1403276a4,0x14032788f,0x140338686,0x14033865b]):
    Query('*'+hex(site))
end
continue
