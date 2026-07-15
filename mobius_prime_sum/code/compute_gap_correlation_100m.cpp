#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

struct Acc {
    long long n=0;
    long double sx=0, sy=0, sxx=0, syy=0, sxy=0;
    void add(long double x, long double y){++n; sx+=x; sy+=y; sxx+=x*x; syy+=y*y; sxy+=x*y;}
    long double corr() const {
        long double vx=sxx-sx*sx/n;
        long double vy=syy-sy*sy/n;
        long double cv=sxy-sx*sy/n;
        if(vx<=0||vy<=0) return 0;
        return cv/sqrtl(vx*vy);
    }
};
int main(int argc,char** argv){
    int N = argc>1? std::stoi(argv[1]) : 100000000;
    int prime_limit = argc>2? std::stoi(argv[2]) : 2040000000;
    std::string out = argc>3? argv[3] : "/mnt/data/gap_mertens_correlation_100m.csv";
    std::vector<int8_t> mu(N+1,0); std::vector<int> primes; primes.reserve(N/10);
    std::vector<uint8_t> comp(N+1,0); mu[1]=1;
    std::vector<int32_t> M(N+1); M[0]=0; M[1]=1;
    for(int i=2;i<=N;i++){
      if(!comp[i]){primes.push_back(i); mu[i]=-1;}
      for(int p:primes){ long long v=1LL*i*p; if(v>N) break; comp[(int)v]=1; if(i%p==0){mu[(int)v]=0; break;} mu[(int)v]=-mu[i]; }
      M[i]=M[i-1]+mu[i];
    }
    comp.clear(); comp.shrink_to_fit(); mu.clear(); mu.shrink_to_fit(); primes.clear(); primes.shrink_to_fit();
    const int half=prime_limit/2+1; std::vector<bool> iscomp(half,false); int root=(int)std::sqrt((double)prime_limit);
    for(int p=3;p<=root;p+=2) if(!iscomp[p/2]) for(long long x=1LL*p*p;x<=prime_limit;x+=2LL*p) iscomp[(int)(x/2)]=true;
    std::vector<int32_t> gap(N+1); int count=0, prev=0;
    auto proc=[&](int p){ if(count>=N) return; ++count; gap[count]= (count==1)?p:p-prev; prev=p; };
    proc(2); for(int x=3;x<=prime_limit && count<N;x+=2) if(!iscomp[x/2]) proc(x);
    if(count<N){std::cerr<<"prime limit too small\n"; return 2;}
    int MN=M[N];
    Acc global, global_scaled;
    std::array<Acc,9> decade, suffix_decade;
    for(int j=1;j<=N;j++){
      long double x=gap[j];
      long double y=(long double)(MN - M[j-1]);
      long double ys=y/sqrtl((long double)(N-j+1));
      global.add(x,y); global_scaled.add(x,ys);
      int d=(int)floor(log10((long double)j)); if(d<0)d=0; if(d>8)d=8; decade[d].add(x,y);
      long long s=N-j+1; int sd=(int)floor(log10((long double)s)); if(sd<0)sd=0; if(sd>8)sd=8; suffix_decade[sd].add(x,y);
    }
    std::ofstream f(out); f<<std::setprecision(18);
    f<<"scope,range,count,corr_gap_suffix,corr_gap_suffix_scaled\n";
    f<<"global,1-"<<N<<","<<global.n<<","<<(double)global.corr()<<","<<(double)global_scaled.corr()<<"\n";
    for(int d=0; d<=8; ++d){
      long long a=1; for(int k=0;k<d;k++) a*=10; long long b=std::min<long long>(N, a*10-1);
      if(decade[d].n) f<<"index_decade,"<<a<<"-"<<b<<","<<decade[d].n<<","<<(double)decade[d].corr()<<",NA\n";
    }
    for(int d=0; d<=8; ++d){
      long long a=1; for(int k=0;k<d;k++) a*=10; long long b=std::min<long long>(N, a*10-1);
      if(suffix_decade[d].n) f<<"suffix_length_decade,"<<a<<"-"<<b<<","<<suffix_decade[d].n<<","<<(double)suffix_decade[d].corr()<<",NA\n";
    }
    std::cerr<<"done MN="<<MN<<" pN="<<prev<<" output="<<out<<"\n";
}
