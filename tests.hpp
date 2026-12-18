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

#include "hud_layout.hpp"

void checkHud() {
    using namespace hud;
    assert(stockCorner({{-1921.921875f,0,600,600},1,0,1,0}));
    assert(!stockCorner(upperLeft));
    assert(artwork(1920,1080,1)==fill);
    assert(artwork(0,0,0)==fill);
    // Title and loading screens should cover 3440x1440 at 3440x1935,
    // with an identical physical crop at both HUD scales.
    for (float scale : {1.f, .7f}) {
        float dpi = scale * 1440.f / 1080.f;
        auto crop = artwork(3440,1440,dpi).offsets;
        assert(std::abs((crop.x+crop.w)*dpi)<.01f);
        assert(std::abs((crop.y+crop.h)*dpi+495.f)<.01f);
        assert(std::abs(crop.y*dpi+3440.f/30.f)<.01f);
    }
    struct Screen { float width,height; };
    constexpr Screen screens[]{{1920,1080},{3440,1440},{2560,1080},{5120,1440},
                                {1280,1024},{3840,2160},{1365,767}};
    for (auto [width,height]:screens) for (float scale:{.5f,.7f,1.f,1.25f}) {
        for (float dpi:{scale,scale*height/1080.f}) {
            float w=width/dpi, h=height/dpi;
            assert(gearList.minX==0 && gearStats.minX==1 && gearStats.alignY==.5f);
            assert(gearModel.minX==.5f && gearModel.minY==.5f);
            assert(skillGroup.minX==0 && skillGroup.minY==.5f);
            float modelX=w*.5f+modelOffset(w,1110);
            assert(modelX>=1110 && (w<2220 || modelX==w*.5f));
            auto card=middle({{-124,162,676,770},1,0,1,0,1,0},-385);
            assert(card.minX==1 && card.minY==.5f && card.offsets.y+card.offsets.h/2==0);
            assert(craftFrame.minX==0 && craftFrame.maxX==1 && craftFrame.offsets.x==craftFrame.offsets.w);
            assert(craftFrame.minY==.5f && craftFrame.offsets.y+craftFrame.offsets.h/2==16);
            auto panel=middle({{98,150,848,804}},-402);
            auto list=middle({{125,140,100,30}},-412);
            assert(panel.offsets.y+panel.offsets.h/2==0);
            assert(list.offsets.y-panel.offsets.y==140-150 && list.minY==panel.minY);
            auto pair=savePreview(w);
            assert(std::abs(1420+pair.x-std::max(1420.f,w*.5f))<.01f);
            assert(-395+521+pair.y==30);
            auto orders=partyOrders({{0,770,100,30},.5f,0,.5f,0,.5f,0});
            assert(orders.minX==.5f && orders.alignX==.5f && orders.maxY==orders.minY);
            assert(std::abs((orders.minY*h+orders.offsets.y+67)*dpi-height*.775f)<.01f);
            assert(orders.minY*1080+orders.offsets.y==770);
            auto settings=optionList({{114,153,100,30}});
            assert(settings.offsets.x==114 && optionList(settings)==settings);
            assert(std::abs((settings.minY*h+settings.offsets.y+375)*dpi-height/2)<.01f);
            auto left=stats({{76,200,100,30}});
            assert(left.minX==0 && left.offsets.x==76 && left.offsets.w==100);
            assert(left.minY*h+left.offsets.y+346==h*.5f);
            assert(equipment.minX==1 && equipment.offsets.x==-64);
            assert(equipment.minY*h+equipment.offsets.y+354==h*.5f);
            assert(credits.offsets.y+credits.offsets.h+12==equipment.offsets.y);
            assert(std::abs(preview.minX*w+preview.offsets.x+540-w*.5f)<.01f);
            assert(std::abs(preview.minY*h+preview.offsets.y-484-h*.5f)<.01f);
            auto offsets=artwork(width,height,dpi).offsets;
            assert(offsets.x<=0 && offsets.y<=0 && offsets.w<=0 && offsets.h<=0);
            assert(std::abs((w-offsets.x-offsets.w)/(h-offsets.y-offsets.h)-16.f/9.f)<1e-5f);
            float x=w*centeredPrompt.minX+centeredPrompt.offsets.x;
            float y=h*centeredPrompt.minY+centeredPrompt.offsets.y;
            assert(std::abs((x+133)*dpi-width/2)<.01f);
            assert(std::abs((y-104)*dpi-height/2)<.01f);
            assert(upperLeft.minX*w+upperLeft.offsets.x==0);
            assert(upperLeft.minY*h+upperLeft.offsets.y==0);
            assert(fill.maxX*w-fill.offsets.w==w && fill.maxY*h-fill.offsets.h==h);
        }
    }
    puts("Menu, artwork, prompt and damage anchors passed (56 viewport/scale cases).");
}

int main() {
    checkHud();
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
    p.right=p.left+3440;
    call(&view,&axis,&h,&p);
    assert(p.matrix[2][0]==.125f);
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
