import struct,glob,os,collections
def parse(f):
    b=open(f,'rb').read();u=lambda o:struct.unpack('<I',b[o:o+4])[0]
    assert b[:4]==b'RIFF' and b[8:12]==b'AVI '
    p=12;A=[];V=[];order='';info={}
    L=b.index(b'strh');info['v']=struct.unpack('<4s4sIHHIIIIIIII',b[L+8:L+8+48])
    L2=b.index(b'strh',L+4) if b.find(b'strh',L+4,4096)>0 else 0
    if L2:info['a']=struct.unpack('<4s4sIHHIIIIIIII',b[L2+8:L2+8+48])
    p=12
    while b[p:p+4]!=b'LIST' or b[p+8:p+12]!=b'movi':p+=8+u(p+4)+(u(p+4)&1)
    p+=12
    while p+8<=len(b):
        t=b[p:p+4];n=u(p+4)
        if t==b'01wb':A.append(b[p+8:p+8+n]);order+='a'
        elif t in(b'00dc',b'00db'):V.append((p+8,n));order+='v'
        elif t==b'JUNK':order+='j'
        elif t==b'idx1':break
        elif t==b'LIST':p+=12;order+='L';continue
        else:order+='?';print(f,'unknown',t,hex(p),n);break
        p+=8+n+(n&1)
    return info,A,V,order
if __name__=='__main__':
    for f in sorted(glob.glob('@ROOT@/vid/in/*')):
        i,A,V,o=parse(f);c=collections.Counter(len(x) for x in A)
        print(os.path.basename(f),'video',len(V),'strh len',i['v'][9],'rate',i['v'][7],i['v'][6],'audio',len(A),sum(map(len,A)),'strh',i.get('a',(0,)*13)[9],'sizes',c.most_common(4),'order',o[:12],o[-6:],A[0][:16].hex() if A else '')
