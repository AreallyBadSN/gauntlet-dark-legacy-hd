import re,sys
def R(n):return {l.split()[0]:(int(re.search(r"'poses': (\d+)",l)[1]),)+tuple(int(x) for x in re.search(r"'tri': \((\d+), (\d+)\)",l).groups()) for l in open('@ROOT@/mon/%s.log'%n) if "'tri'" in l}
A,B=R(sys.argv[1]),R(sys.argv[2]);K=[k for k in A if k in B]
print(len(K),'files in both:',*(round(sum(X[k][0]*X[k][2] for k in K)/sum(X[k][0] for k in K)) for X in(A,B)),'original',round(sum(A[k][0]*A[k][1] for k in K)/sum(A[k][0] for k in K)))
print(sorted(((round(B[k][2]/A[k][2],2),k,A[k][1:],B[k][2]) for k in K))[:16])
