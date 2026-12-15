#include <cmath>
#include <initializer_list>

// Exercise an actual x64 detour on an isolated projection fixture.
__declspec(noinline) void fixture(const View* view, const Byte* axis, void* camera, Projection* p) {
    const float h = *static_cast<float*>(camera);
    float a = float(p->right-p->left)/float(p->bottom-p->top);
    if (view->flags & 1) a = 16.f/9.f;
    p->matrix[0][0] = *axis == 1 ? h : h/a;
    p->matrix[1][1] = p->matrix[0][0]*a;
    p->matrix[2][0] = .125f;
    p->matrix[3][2] = 10.f;
    p->prefix[0] = view->flags;
}
void checkScope() {
    using namespace scope;
    constexpr Rect stock[]{{0,-200,960,740},{960,-200,960,740},
                           {0,540,960,740},{960,540,960,740}};
    for (unsigned i=0;i<4;i++) assert(compatible(stock[i],i));
    assert(!compatible(stock[1],0));
    assert(!extent(1920,1080,0).w && !extent(0,1080,1).w);
    assert(extent(1920,1080,1).w==964 && extent(1920,1080,1).h==740);
    struct Screen {float width,height;};
    constexpr Screen screens[]{{1920,1080},{3440,1440},{2560,1080},{5120,1440},
                                {1280,1024},{3840,2160},{1365,767}};
    for(auto res:screens) for(float scale:{.5f,.7f,1.f,1.25f}) {
        for(float dpi:{scale,scale*res.height/1080.f}) {
            auto size=extent(res.width,res.height,dpi);
            for(unsigned i=0;i<4;i++) {
                auto r=quadrant(size,i);
                assert(compatible(r,i));
                assert((i&1 ? r.x : r.x+r.w)==960);
                assert((i&2 ? r.y : r.y+r.h)==540);
                assert(r.w*dpi>=res.width/2 && r.h*dpi>=res.height/2);
            }
        }
    }
    puts("Scope mask coverage and center tests passed (56 viewport/scale cases).");
}

int main() {
    checkScope();
    Calculate volatile call = fixture;
    assert(attach(reinterpret_cast<void*>(&fixture)));
    View view{};
    view.flags = 3;
    Projection p{};
    p.left = 10; p.top = 20; p.bottom = 1460;
    for (int w : {1920,2560,3440,5120}) {
        p.right = w+10;
        float a = w/1440.f;
        for (Byte axis : {0,1,2}) for (float h : {.5f,1.f,2.f,4.f}) {
            call(&view,&axis,&h,&p);
            float y = h * (a > 16.f/9.f ? 16.f/9.f : a);
            assert(std::abs(p.matrix[0][0] - y/a)<1e-5f);
            assert(std::abs(p.matrix[1][1] - y)<1e-5f);
            assert(p.prefix[0]==2 && view.flags==3);
            assert(p.matrix[2][0]==.125f && p.matrix[3][2]==10.f);
        }
    }
    Byte axis=1;
    float h=1;
    view.mode=1;
    call(&view,&axis,&h,&p);
    assert(p.prefix[0]==3);
    view.mode=0;
    p.right=p.left;
    call(&view,&axis,&h,&p);
    assert(p.prefix[0]==3);
    p.right=p.left+5120;
    view.flags=2;
    call(&view,&axis,&h,&p);
    assert(p.matrix[0][0]==.5f && p.prefix[0]==2);
    view.flags=3;
    detach();
    call(&view,&axis,&h,&p);
    assert(p.prefix[0]==3 && p.matrix[0][0]==1);
    puts("Native detour, projection and removal tests passed.");
}
