import subprocess,json,os,sys,struct,numpy as np
from avi import parse
W,H=1280,960;FS=W*H*3//2;SL=H//32;RING=0x80000
UP='@ROOT@/vid/up/out/';IN='@ROOT@/vid/in/'
SRC={os.path.splitext(f)[0]:IN+f for f in os.listdir(IN)}
OPT='-c:v mpeg1video -bf 0 -g 45 -idct simple -me_range 124 -mbd rd -trellis 2 -cmp satd -subcmp satd -slices 30 -threads 1'.split()
def sequence(n):
    """list of pictures to code (index of the upscaled picture or -1 = black) and, per film frame, 1 = new picture 0 = repeat"""
    mp=json.load(open(UP+n+'.json'));seq=[];fresh=[];last=None
    for k in mp:
        fresh.append(int(k!=last))
        if k!=last:seq.append(k);last=k
    return seq,fresh
def encode(n,q=3,rate=14000,buf=3500,out=None,extra=()):
    seq,fresh=sequence(n);out=out or f'@WORK@/hd_{n}.m1v'
    r=subprocess.Popen(['ffmpeg','-v','error','-i',UP+n+'.mkv','-f','rawvideo','-pix_fmt','yuvj420p','-'],stdout=subprocess.PIPE,bufsize=FS)
    w=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','yuv420p','-s',f'{W}x{H}','-r','30','-i','-']+OPT+['-qscale:v',str(q),'-maxrate',f'{rate}k','-bufsize',f'{buf}k']+list(extra)+['-pix_fmt','yuv420p','-f','mpeg1video',out],stdin=subprocess.PIPE)
    black=bytes(W*H)+b'\x80'*(W*H//2);i=0
    for k in seq:
        if k<0:w.stdin.write(black);continue
        assert k==i;b=r.stdout.read(FS);assert len(b)==FS;w.stdin.write(b);i+=1
    w.stdin.close();r.stdout.close();r.wait();assert w.wait()==0
    return seq,fresh,out
def pictures(f):
    """split an MPEG-1 stream into payloads for the player"""
    b=open(f,'rb').read();P=[];i=b.find(b'\0\0\1');cur=None
    while i>=0:
        j=b.find(b'\0\0\1',i+3);c=b[i+3];d=b[i+4:j if j>=0 else len(b)]
        if c==0xB3:assert d[7]&3==0,'own matrices';assert (d[0]<<4|d[1]>>4,(d[1]&15)<<8|d[2])==(W,H)
        elif c==0:
            t=d[1]>>3&7;fc=0
            if t==2:
                x=int.from_bytes((d+bytes(6))[:6],'big');full=x>>18&1;fc=x>>15&7;assert not full and fc
            else:assert t==1
            cur=(t,max(fc-1,0),[]);P.append(cur)
        elif 1<=c<=0xAF:assert c==2*len(cur[2])+1,'slice order';cur[2].append(d)
        i=j
    o=[]
    for t,f_,s in P:
        assert len(s)==SL,len(s);e=4+4*SL;T=b'';D=b''
        for x in s:D+=x+bytes(4);T+=struct.pack('>I',e+len(D))
        o.append(bytes([t,f_,0,0])+T+D)
    return o
if __name__=='__main__':
    n=sys.argv[1]
    for q in sys.argv[2:]:
        seq,fr,m=encode(n,q);p=pictures(m);z=[len(x) for x in p]
        print(n,'q',q,'coded',len(p),'of',len(fr),'average',sum(z)//len(z),'biggest',max(z),'I/P',sum(x[0]==1 for x in p),sum(x[0]==2 for x in p),'MB/s in time',round(sum(z)/len(fr)*30/1e6,2),flush=True)
        import struct
        with open('@WORK@/hd_pics.bin','wb') as f:
            for x in p:f.write(struct.pack('<I',len(x))+x)
        subprocess.run(f'ffmpeg -v error -y -idct simple -i {m} -f rawvideo -pix_fmt yuv420p @WORK@/hd_dec.yuv; ./chk @WORK@/hd_pics.bin @WORK@/hd_dec.yuv',shell=True)
