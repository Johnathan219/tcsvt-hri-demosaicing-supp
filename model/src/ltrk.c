#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#define NL 32
static const char* ln[NL]; static long long lmin[NL], lmax[NL]; static int used[NL], inited=0;
static void dump(void){ for(int i=0;i<NL;i++) if(used[i]) printf("LTRK %-12s min %lld max %lld\n", ln[i], lmin[i], lmax[i]); }
void ltrk(int id, const char* name, long long v){
  if(!inited){ atexit(dump); inited=1; }
  if(!used[id]){ used[id]=1; ln[id]=name; lmin[id]=v; lmax[id]=v; return; }
  if(v<lmin[id]) lmin[id]=v; if(v>lmax[id]) lmax[id]=v; }
