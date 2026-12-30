"""The activation routine with every constant masked (K = immediate value)."""
import re,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import nedis
for off,n,t,note in nedis.listing(sys.argv[1],2,0x1f0,0x57e):
    t=t.replace('WORD PTR ','w').replace('BYTE PTR ','b').replace('DWORD PTR ','d').replace('0x','')
    if not re.match(r'(j\w+|call|enter|mov ax,0|mov dx,0|add sp|shl)',t) and not re.search(r'push 8[89a][0-9a-f]{2}$',t):
        t=re.sub(r',(-?[0-9a-f]+)$',lambda m:',K' if not re.match(r'(ax|bx|cx|dx|al|bl|cl|dl)$',m[1]) else m[0],t)
        t=re.sub(r'^push (-?[0-9a-f]+)$',lambda m:'push '+(m[1] if m[1] in('0','121','15f') else 'K'),t)
        t=re.sub(r'(imul \w+,\w+),.*',r'\1,K',t)
    print(f'{off:04x} {t}'+(f' ;{note}' if note else ''))
