#include "SBEngine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RENDER_CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x); exit(1); } } while (0)
typedef struct { float *l,*r; double *source,*saved; size_t n,capacity; } Render;
/* Runs all input through a configured engine until it drains. r is NULL for a mono engine.
   capacity bounds the output frames, including room for one more pull. */
static Render render_engine(SBEngine *e,const float *l,const float *r,size_t n,int64_t base,size_t chunk,size_t pull,size_t capacity) {
    Render out={calloc(capacity,sizeof(float)),calloc(capacity,sizeof(float)),
                calloc(capacity,sizeof(double)),calloc(capacity,sizeof(double)),0,capacity};
    RENDER_CHECK(out.l&&out.r&&out.source&&out.saved);
    size_t accepted=0,turns=0;
    int finished=0;
    while (!sb_engine_is_drained(e)) {
        size_t count=n-accepted; if(count>chunk)count=chunk;
        size_t pushed=count?sb_engine_push(e,l+accepted,r?r+accepted:NULL,count):0;
        accepted+=pushed;
        if(accepted==n&&!finished){sb_engine_finish(e);finished=1;}
        RENDER_CHECK(out.n+pull<=out.capacity);
        size_t got=sb_engine_read(e,out.l+out.n,r?out.r+out.n:NULL,out.source+out.n,out.saved+out.n,pull);
        out.n+=got;
        RENDER_CHECK(pushed||got||sb_engine_is_drained(e));
        RENDER_CHECK(++turns<n*4+10000);
    }
    RENDER_CHECK(accepted==n);
    for(size_t i=0;i<out.n;i++) {
        RENDER_CHECK(isfinite(out.l[i])&&isfinite(out.r[i]));
        RENDER_CHECK(isfinite(out.source[i])&&isfinite(out.saved[i]));
        RENDER_CHECK(out.source[i]>=base&&out.source[i]<=base+(double)n+5);
        RENDER_CHECK(out.saved[i]>=0&&out.saved[i]<=n);
        if(i){RENDER_CHECK(out.source[i]>=out.source[i-1]);RENDER_CHECK(out.saved[i]>=out.saved[i-1]);}
    }
    return out;
}
