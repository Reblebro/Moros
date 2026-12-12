#include "moros_prefs.h"
static const unsigned char magic[8]={'M','O','R','O','P','F','0','1'};
static uint64_t get(const unsigned char*p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;i++)v|=(uint64_t)p[i]<<(8*i);return v;}
static void put(unsigned char*p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(v>>(8*i));}
static uint32_t crc(const unsigned char*p,unsigned n){
    uint32_t c=~0u;for(unsigned i=0;i<n;i++){c^=p[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;
}
static int valid(const moros_preferences*p){return p&&p->density<=1&&p->columns<=4&&p->art<=1&&p->expansive<=1&&p->palette<8&&p->finish<=1&&p->type<=1;}
static int decode(const unsigned char*p,moros_preferences*out,uint64_t*g){
    unsigned nonzero=0;for(unsigned i=0;i<MOROS_PREF_BLOCK;i++)nonzero|=p[i];if(!nonzero)return 0;
    for(unsigned i=0;i<8;i++)if(p[i]!=magic[i])return -1;
    if(get(p+508,4)!=crc(p,508))return -1;
    for(unsigned i=23;i<508;i++)if(p[i])return -1;
    uint64_t gen=get(p+8,8);moros_preferences v={p[16],p[17],p[18],p[19],p[20],p[21],p[22]};
    if(!gen||!valid(&v))return -1;
    *out=v;*g=gen;return 1;
}
static int scan(const moros_pref_io*io,moros_preferences*out,uint64_t*g,unsigned*slot){
    if(!io||!io->read||!out||!g)return -1;
    unsigned char block[MOROS_PREF_BLOCK];moros_preferences a,b;uint64_t ga=0,gb=0;
    if(!io->read(io->ctx,0,block))return -1;
    int va=decode(block,&a,&ga);
    if(!io->read(io->ctx,1,block))return -1;
    int vb=decode(block,&b,&gb);
    if(va!=1&&vb!=1){if(va||vb)return -1;*g=0;*slot=1;return 0;}
    if(va==1&&vb==1&&ga==gb)return -1;
    *slot=va==1&&(vb!=1||ga>gb)?0u:1u;
    *out=*slot?b:a;*g=*slot?gb:ga;return 1;
}
int moros_prefs_load(const moros_pref_io*io,moros_preferences*out,uint64_t*g){
    unsigned slot;return scan(io,out,g,&slot);
}
int moros_prefs_save(const moros_pref_io*io,const moros_preferences*p,uint64_t*g){
    if(!valid(p)||!io||!io->write||!io->flush)return -1;
    moros_preferences prior;uint64_t gen=0;unsigned slot;
    if(scan(io,&prior,&gen,&slot)<0||gen==UINT64_MAX)return -1;
    unsigned char block[MOROS_PREF_BLOCK],check[MOROS_PREF_BLOCK];
    for(unsigned i=0;i<MOROS_PREF_BLOCK;i++)block[i]=0;
    for(unsigned i=0;i<8;i++)block[i]=magic[i];
    put(block+8,gen+1,8);block[16]=(unsigned char)p->density;block[17]=(unsigned char)p->columns;
    block[18]=(unsigned char)p->art;block[19]=(unsigned char)p->expansive;block[20]=(unsigned char)p->palette;block[21]=(unsigned char)p->finish;block[22]=(unsigned char)p->type;put(block+508,crc(block,508),4);
    unsigned target=slot^1u;
    if(!io->write(io->ctx,target,block)||!io->flush(io->ctx)||!io->read(io->ctx,target,check))return -1;
    for(unsigned i=0;i<MOROS_PREF_BLOCK;i++)if(block[i]!=check[i])return -1;
    if(g)*g=gen+1;
    return 1;
}
