"""crash.py <file.map> <crash report> : the functions behind the addresses of our exe, most recent call first
The .map of each version is kept by its build ("map" in the run's artifacts)"""
import bisect, re, sys

def functions(text):
    base = int(re.search(r'Preferred load address is ([0-9A-Fa-f]+)', text)[1], 16)
    found = re.findall(r'^\s*[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}\s+(\S+)\s+([0-9A-Fa-f]{16})\s', text, re.M)
    return sorted((int(at, 16) - base, name) for name, at in found)

def explain(table, report):
    starts = [at for at, _ in table]
    def named(m):
        at = int(m[1], 16); i = bisect.bisect_right(starts, at) - 1
        return m[0] + (f'  {table[i][1]} +0x{at - starts[i]:x}' if i >= 0 else '')
    return re.sub(r'(?i)(?<=\.exe)\+0x([0-9a-f]+)', named, report)

if __name__ == '__main__':
    t = functions(' Preferred load address is 0000000140000000\n 0001:00000000       ?a@@YAXXZ                  0000000140001000 f   x.obj\n 0001:00000040       ?b@@YAXXZ                  0000000140001040 f   x.obj\n')
    assert explain(t, 'VX.exe+0x1044\nntdll.dll+0x1044') == 'VX.exe+0x1044  ?b@@YAXXZ +0x4\nntdll.dll+0x1044'
    print(explain(functions(open(sys.argv[1], encoding='utf8', errors='replace').read()), open(sys.argv[2], encoding='utf8', errors='replace').read()))
