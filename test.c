#include <assert.h>
#include "main/gallery.h"
static void motion_tests(void){
    int spans[]={0,1,7,10,11,180,400,4096};
    for(unsigned i=0;i<sizeof(spans)/sizeof(int);++i){
        int n=spans[i], leg=1500+n*50, last=0;
        for(int t=0;t<=leg;++t){
            int x=position(n,t);
            assert(x>=last && x<=last+1 && x<=n);
            assert(position(n,t+leg)==n-x);
            last=x;
        }
        assert(last==n);
    }
    Key k={0};
    assert(!pressed(&k,true,0));
    assert(!pressed(&k,false,8));
    assert(!pressed(&k,true,12));
    assert(pressed(&k,true,42));
    assert(!pressed(&k,true,2000));
    assert(!pressed(&k,false,2100));
    assert(!pressed(&k,false,2140));
    assert(!pressed(&k,true,2200));
    assert(pressed(&k,true,2230));
}

static void tap(Gallery *g, char key, int64_t t) {
    bool a=key=='A', b=key=='B';
    assert(!gallery_input(g,a,b,t,2,4));
    assert(gallery_input(g,a,b,t+40,2,4));
    assert(!gallery_input(g,a,b,t+80,2,4));
    assert(!gallery_input(g,0,0,t+100,2,4));
    assert(!gallery_input(g,0,0,t+140,2,4));
    assert(g->index >= (g->hidden?2:0) && g->index < (g->hidden?4:2));
}

int main(void) {
    motion_tests();
    for (unsigned seq=0;seq<256;seq++) {
        Gallery g={0};
        for (int i=0;i<8;i++) {
            tap(&g,(seq & (128u>>i))?'B':'A',i*200);
            if (i<7) assert(!g.hidden);
        }
        assert(g.hidden==(seq==0x35));
    }
    Gallery g={0};
    for (int i=0;i<8;i++) tap(&g,GALLERY_CODE[i],i*200+(i>=4?2000:0));
    assert(!g.hidden);
    tap(&g,'B',4000);
    for (int i=0;i<8;i++) tap(&g,GALLERY_CODE[i],4200+i*200);
    assert(g.hidden && g.index==2);
    tap(&g,'A',6000);assert(g.index==3);
    tap(&g,'B',6300);assert(g.index==2);
    gallery_input(&g,1,1,6600,2,4);
    gallery_input(&g,1,1,6650,2,4);
    gallery_input(&g,1,1,7400,2,4);
    assert(g.hidden);
    assert(gallery_input(&g,1,1,7500,2,4));
    assert(!g.hidden && g.index==0);
}
