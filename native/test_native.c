#include "moros_native.h"
#include <assert.h>
#include <stdlib.h>
int main(void){
    const size_t n=100000;
    moros_game *g=calloc(n,sizeof(*g));assert(g);
    for(size_t i=0;i<n;i++){
        g[i].title=i%2?"Nebula":"Galaxy";
        g[i].source=MOROS_STEAM;g[i].installed=i%2;g[i].favorite=i%3==0;
    }
    size_t out[24],total=0;
    moros_query q={MOROS_INSTALLED,MOROS_STEAM,"NEBULA"};
    assert(moros_page(g,n,q,49990,out,24,&total)==10);
    assert(total==50000&&out[0]==99981&&out[9]==99999);
    assert(moros_page(g,n,q,0,0,0,&total)==0&&total==50000);
    q.filter=MOROS_REMOTE;
    assert(moros_page(g,n,q,0,out,24,&total)==0&&total==0);
    moros_launch_request r;
    g[0].runtime=MOROS_STEAM_CLIENT;g[0].external_id="42";
    assert(moros_plan_launch(&g[0],&r)&&r.runtime==MOROS_STEAM_CLIENT);
    g[0].external_id="42&";assert(!moros_plan_launch(&g[0],&r)&&r.argument==0);
    g[0].runtime=MOROS_EMULATION;assert(!moros_plan_launch(&g[0],&r));
    free(g);return 0;
}
