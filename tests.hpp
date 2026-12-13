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
int main() {
    config = readSettings(L"..\\config.ini");
    assert(config.enabled && config.removeBars && config.correct);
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
    config.removeBars=false;
    call(&view,&axis,&h,&p);
    assert(p.prefix[0]==3);
    config.removeBars=true;
    config.correct=false;
    config.multiplier=2;
    call(&view,&axis,&h,&p);
    assert(p.matrix[0][0]==.5f && p.prefix[0]==2);
    detach();
    call(&view,&axis,&h,&p);
    assert(p.prefix[0]==3 && p.matrix[0][0]==1);
    puts("Native detour, projection, config and removal tests passed.");
}
