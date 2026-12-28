# short strips cost points: try many ways through the triangles and keep the best
import random,collections
def build(T,rnd,lim=4000):
    left=set(range(len(T)));ed=collections.defaultdict(list)
    for i,t in enumerate(T):
        for k in range(3):ed[(t[k],t[(k+1)%3])].append(i)
    def nxt(a,b,used):
        c=[i for i in ed.get((a,b),()) if i in left and i not in used]
        if not c:return None
        i=c[0] if len(c)==1 else rnd.choice(c);t=T[i];k=[(t[j],t[(j+1)%3]) for j in range(3)].index((a,b));return i,t[(k+2)%3]
    def grow(s,p,used):
        # s: the points so far, p: turn of the last triangle (0: as seen, 1: the other way round)
        while len(s)<lim:
            a,b=s[-2],s[-1];p^=1;r=nxt(a,b,used) if p==0 else nxt(b,a,used)
            if not r:break
            used.add(r[0]);s.append(r[1])
        return s
    def run(i,k,odd):
        t=T[i];s=[t[k],t[(k+1)%3],t[(k+2)%3]];used={i}
        if odd:s=[s[1],s[0],s[2]]
        s=grow(s,odd,used)
        # and backwards from the first triangle: every point in front turns the start round
        while len(s)<lim:
            a,b=s[0],s[1]                       # the triangle in front (x,a,b) is shown the other way round than the first one now
            o=odd^1;r=nxt(a,b,used) if o==0 else nxt(b,a,used)
            if not r:break
            used.add(r[0]);s.insert(0,r[1]);odd=o
        return s,used,odd
    def deg(i):
        t=T[i];return sum(any(j in left for j in ed.get((t[(k+1)%3],t[k]),())) for k in range(3))
    out=[]
    while left:
        m=min(deg(i) for i in left);c=[i for i in left if deg(i)==m];best=None
        for lo in (c if len(c)<3 else rnd.sample(c,3)):
            for odd in(0,1):
                for k in range(3):
                    s,u,o=run(lo,k,odd);v=len(u)-(0 if o else .5)+rnd.random()*.3
                    if best is None or v>best[0]:best=(v,s,u,o)
        out.append((best[1],best[3]));left-=best[2]
    return out
cost=lambda S:sum(len(s)+(0 if o else 1)+.5 for s,o in S)          # a strip that starts the wrong way gets its first point twice
def best(T,tries=24,seed=1):
    rnd=random.Random(seed);b=None
    for _ in range(tries if len(T)>2 else 2):
        S=build(T,rnd);c=cost(S)
        if b is None or c<b[0]:b=(c,S)
    return b[1]
def check(T,S):
    """every triangle once, same side"""
    n=lambda t:min((t[0],t[1],t[2]),(t[1],t[2],t[0]),(t[2],t[0],t[1]));A=collections.Counter(n(t) for t in T);B=collections.Counter()
    for s,o in S:
        for j in range(len(s)-2):
            x=(s[j],s[j+1],s[j+2]);x=x if (j+o)%2==0 else (x[1],x[0],x[2]);B[n(x)]+=1
    return A==B
