#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <vector>
int main(){
 int N=100000000, prime_limit=2040000000; const long double pi=acosl(-1.0L), c0=6/(pi*pi);
 std::vector<int8_t> mu(N+1); std::vector<uint8_t> comp(N+1); std::vector<int> primes; primes.reserve(N/12); mu[1]=1;
 for(int i=2;i<=N;i++){ if(!comp[i]){primes.push_back(i); mu[i]=-1;} for(int p:primes){long long v=1LL*i*p; if(v>N) break; comp[v]=1; if(i%p==0){mu[v]=0; break;} mu[v]=-mu[i];}}
 comp.clear(); comp.shrink_to_fit(); primes.clear(); primes.shrink_to_fit();
 int half=prime_limit/2+1; std::vector<bool> iscomp(half,false); int root=sqrt((double)prime_limit);
 for(int p=3;p<=root;p+=2) if(!iscomp[p/2]) for(long long x=1LL*p*p;x<=prime_limit;x+=2LL*p) iscomp[x/2]=true;
 long long S=0; __int128 Q=0,E=0; int cnt=0,prev=0;
 int decade_start=10, decade_end=99; long double minE=1e99,maxE=-1e99,minM=1e99,maxM=-1e99; int minEN=0,maxEN=0,minMN=0,maxMN=0;
 std::ofstream out("/mnt/data/mobius_prime_decade_extrema_empirical.csv"); out<<"range_start,range_end,min_N,min_R_empirical,max_N,max_R_empirical,min_R_model,max_R_model\n";
 auto proc=[&](int p){ if(cnt>=N) return; ++cnt; S+=(long long)mu[cnt]*p; Q+=(__int128)p*p; if(mu[cnt]) E+=(__int128)p*p; if(cnt>=10){ long double rE=S/sqrtl((long double)E); long double rM=S/sqrtl(c0*(long double)Q); if(rE<minE){minE=rE; minEN=cnt;} if(rE>maxE){maxE=rE; maxEN=cnt;} if(rM<minM){minM=rM; minMN=cnt;} if(rM>maxM){maxM=rM; maxMN=cnt;} if(cnt==decade_end || cnt==N){out<<decade_start<<","<<decade_end<<","<<minEN<<","<<std::setprecision(15)<<(double)minE<<","<<maxEN<<","<<(double)maxE<<","<<(double)minM<<","<<(double)maxM<<"\n"; if(cnt<N){decade_start*=10; long long e=10LL*decade_start-1; decade_end=std::min<long long>(N,e); minE=1e99; maxE=-1e99; minM=1e99; maxM=-1e99;}} }};
 proc(2); for(int x=3;x<=prime_limit && cnt<N;x+=2) if(!iscomp[x/2]) proc(x);
 std::cerr<<"done cnt="<<cnt<<"\n"; return 0;
}
