#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
using namespace std;

// ---- small primes up to LIM via simple sieve ----
static vector<int> small_primes(int lim){
  vector<uint8_t> c(lim+1,0); vector<int> pr;
  for(int i=2;i<=lim;i++){ if(!c[i]){ pr.push_back(i); for(long long j=1LL*i*i;j<=lim;j+=i) c[j]=1;} }
  return pr;
}

// ---- prime VALUE iterator: yields p_1=2, p_2=3, ... via odd segmented sieve ----
struct PrimeIter {
  long long low, high, blk; vector<uint8_t> sieve; vector<int> base; 
  long long idx; bool started;
  long long cur;               // current odd block start (odd)
  vector<long long> buf; size_t bpos;
  PrimeIter(): started(false){ base=small_primes(2000000); blk=1<<22; buf.reserve(1<<18); }
  void fill(long long lo){      // sieve odds in [lo, lo+2*blk)
    long long hi=lo+2*blk;      // exclusive upper on odd count
    sieve.assign(blk,0);
    for(int p: base){ if(1LL*p*p>=hi) break; if(p==2) continue;
      long long start=( (lo + p -1)/p )*p; if(start<1LL*p*p) start=1LL*p*p;
      if(start%2==0) start+=p;            // keep odd
      for(long long m=start;m<hi;m+=2LL*p) sieve[(m-lo)/2]=1;
    }
    buf.clear();
    for(long long i=0;i<blk;i++){ long long v=lo+2*i; if(!sieve[i]) buf.push_back(v); }
    bpos=0; cur=hi;
  }
  long long next(){
    if(!started){ started=true; idx=1; return 2; } // p_1
    while(true){
      if(bpos<buf.size()) return buf[bpos++];
      long long lo = (cur==0? 3 : cur); if(!started_odds()) lo=3;
      fill(lo);
    }
  }
  bool started_odds(){ static bool s=false; if(!s){ s=true; return false;} return true; }
};

// simpler: rewrite PrimeIter cleanly
struct PIter {
  vector<int> base; long long blk; vector<long long> buf; size_t bpos; long long nextlo; bool gave2;
  PIter(){ base=small_primes(2000000); blk=1<<22; bpos=0; nextlo=3; gave2=false; buf.clear(); }
  void fill(){
    long long lo=nextlo; long long hi=lo+2*blk; // odds lo,lo+2,...
    vector<uint8_t> s(blk,0);
    for(int p: base){ if(p==2) continue; long long pp=1LL*p*p; if(pp>=hi) break;
      long long start=((lo+p-1)/p)*p; if(start<pp) start=pp; if((start&1)==0) start+=p;
      for(long long m=start;m<hi;m+=2LL*p){ long long i=(m-lo)/2; if(i<blk) s[i]=1; }
    }
    buf.clear();
    for(long long i=0;i<blk;i++) if(!s[i]) buf.push_back(lo+2*i);
    bpos=0; nextlo=hi;
  }
  long long next(){
    if(!gave2){ gave2=true; return 2; }
    while(bpos>=buf.size()) fill();
    return buf[bpos++];
  }
};

// ---- mu segmented over index [1..N] ----
struct MuIter {
  vector<int> base; long long blk, lo, N; vector<int8_t> mu; vector<uint64_t> cur; long long pos; 
  MuIter(long long N_):N(N_){ base=small_primes(400000); blk=1<<22; lo=1; pos=0; fillblk(); }
  void fillblk(){
    long long hi=min(N, lo+blk-1); long long len=hi-lo+1;
    mu.assign(len,1); cur.assign(len,0);
    for(long long i=0;i<len;i++) cur[i]=(uint64_t)(lo+i);
    for(int p: base){ long long pp=1LL*p*p; if(pp>hi) break;
      long long start=((lo+p-1)/p)*p;
      for(long long m=start;m<=hi;m+=p){ long long i=m-lo; mu[i]=-mu[i]; cur[i]/=p; }
      long long start2=((lo+pp-1)/pp)*pp;
      for(long long m=start2;m<=hi;m+=pp){ long long i=m-lo; mu[i]=0; }
    }
    for(long long i=0;i<len;i++){ if(mu[i]!=0 && cur[i]>1) mu[i]=-mu[i]; }
    if(lo==1) mu[0]=1; // mu(1)=1
    pos=0;
  }
  int next(){
    if(pos>= (long long)mu.size()){ lo+=blk; fillblk(); }
    return mu[pos++];
  }
};

int main(int argc,char**argv){
  long long N = argc>1? atoll(argv[1]) : 100000000LL;
  long long report = argc>2? atoll(argv[2]) : N;
  PIter P; MuIter Mu(N);
  long long S=0, M=0, prev=0; __int128 E=0; long double D=0;
  long long dec=10;
  printf("%14s %16s %20s %20s %16s\n","N","p_N","S(N)","B(N)=D","M(N)");
  for(long long n=1;n<=N;n++){
    long long p=P.next(); int m=Mu.next();
    if(n>=2){ long double lp=logl((long double)prev); D += (long double)M * ((long double)(p-prev)-lp); }
    S += (long long)m*p; M += m; if(m) E+=(__int128)p*p; prev=p;
    if(n==dec){ 
      long double A=(long double)prev*(long double)M - D; // A = S + D  (since S=A-D... check sign)
      // S=A-B, B=D  => A=S+D
      printf("%14lld %16lld %20lld %20.0Lf %16lld  RE=%.7Lf  B/sqrtE=%.3Le\n",
             n,prev,S,D,M, S/sqrtl((long double)E), (long double)(D<0?-D:D)/sqrtl((long double)E));
      dec*=10;
    }
  }
  return 0;
}
