/* s1ref.h - bit-exact reference of the integer-sum GF_STAGE1 RTL.
 * Inputs are the integer sums SI (sum I*M, Q1), SP (sum p), SIP (sum I*p, Q1),
 * SII (sum I*I*M, Q2), n (mask count). Outputs a, b in Q12. */
#ifndef S1REF_H
#define S1REF_H
#include <stdint.h>
#include <stdlib.h>
typedef __int128 s1_i128;
#define S1_TH_Q24  10911682LL
#define S1_K       20
static inline int s1_blen(s1_i128 x){ int b=0; while(x){ b++; x>>=1; } return b; }
static inline void s1ref(int64_t SI, int64_t SP, int64_t SIP, int64_t SII, int64_t n,
                         int64_t eps_q24, int FA, int DB, int64_t* a_q12, int64_t* b_q12){
  if(n==0) n=1;
  s1_i128 nn=n*n;
  s1_i128 nu=2*((s1_i128)n*SIP-(s1_i128)SI*SP);
  s1_i128 dv=(s1_i128)n*SII-(s1_i128)SI*SI;
  s1_i128 th=(S1_TH_Q24*nn+(1<<21))>>22;
  s1_i128 ep=((s1_i128)eps_q24*nn)>>22;
  s1_i128 d=((dv<th)?th:dv)+ep;
  int bl=s1_blen(d), sh=(bl>DB)?bl-DB:0;
  s1_i128 half=sh?((s1_i128)1<<(sh-1)):0;
  s1_i128 d6=(d+half)>>sh;
  s1_i128 mag=(nu<0)?-nu:nu; mag=(mag+half)>>sh;
  s1_i128 nu6=(nu<0)?-mag:mag;
  /* DIV_FIX: trunc(|nu|<<FA / d) with sign, 0 on d==0 */
  s1_i128 q=0;
  if(d6){ s1_i128 m=((nu6<0)?-nu6:nu6)<<FA; q=m/d6; if(nu6<0) q=-q; }
  { const char* e1=getenv("GF_A1"); if(e1&&atoi(e1)) q=(s1_i128)1<<FA; }
  s1_i128 r=((((s1_i128)1)<<S1_K)+n/2)/n;
  s1_i128 bn=((s1_i128)SP<<(FA+1))-q*SI;
  s1_i128 bp=(bn*r)*((s1_i128)1<<(11-FA));
  s1_i128 b=bp+((s1_i128)1<<(S1_K-1));
  b = (b>=0) ? (b>>S1_K) : -((-b + ((s1_i128)1<<S1_K) - 1)>>S1_K); /* floor */
  { extern void ltrk(int,const char*,long long);
    ltrk(10,"SI",SI); ltrk(11,"SP",SP); ltrk(12,"SIP",SIP); ltrk(13,"SII",SII); ltrk(14,"U",(long long)nu); ltrk(15,"D",(long long)d);
    ltrk(16,"Dprime",(long long)d6); ltrk(17,"q",(long long)q); ltrk(18,"bnum",(long long)bn); ltrk(19,"b",(long long)b); ltrk(20,"Vminus_T",(long long)(dv-th)); }
  *a_q12=(int64_t)(q*((s1_i128)1<<(12-FA)));
  *b_q12=(int64_t)b;
}
#endif
