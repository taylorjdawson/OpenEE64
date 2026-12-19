// No window or GPU. Exercise both consumers of the copied bounds.
#include <cassert>
#include <cmath>
#include <thread>
#define LLE_API
#include "lle/UIPaneClip.h"

struct GXVERTEX_STD_COLOR { float x, y, tu, tv; };
static float scale = 1;
struct UIAnchor {
    static void GetDrawMapping(float& s, float& x, float& y) { s = scale; x = y = 0; }
};
#include "scope.inc"

struct GERectangle {
    float left, top, right, bottom;
    float GetLeft() const { return left; }
    float GetTop() const { return top; }
    float GetRight() const { return right; }
    float GetBottom() const { return bottom; }
    void SetLeft(float x) { left = x; }
    void SetTop(float x) { top = x; }
    void SetRight(float x) { right = x; }
    void SetBottom(float x) { bottom = x; }
};
static bool textBounds(GERectangle inWindow, GERectangle& out)
{
    constexpr bool kErrorOK = false;
#include "text.inc"
    out = inRectangle;
    return true;
}

int main()
{
    GERectangle text{};
    assert(!UIGetPaneClip());
    {
        UIPaneScope pane({2, 2, 8, 8, true});
        auto* outer = UIGetPaneClip();
        std::thread([] { assert(!UIGetPaneClip()); }).join();
        {
            UIPaneScope inner({0, 4, 6, 12, true});
            UIPaneScope inherit({});
            assert(textBounds({3, 0, 9, 10}, text));
            assert(text.left == 3 && text.top == 4 && text.right == 6 && text.bottom == 8);
            GXVERTEX_STD_COLOR quad[] = {{-.5f,-.5f,0,0},{4.5f,-.5f,1,0},{-.5f,4.5f,0,1},{4.5f,4.5f,1,1}};
            scale = 2;
            DX7MapQuad(quad, true);
            assert(quad[0].x == 1.5f && quad[0].y == 3.5f && quad[3].x == 5.5f && quad[3].y == 7.5f);
            assert(quad[0].tu == .2f && quad[0].tv == .4f && quad[3].tu == .6f && quad[3].tv == .8f);
        }
        assert(UIGetPaneClip() == outer);
        {
            UIPaneScope hidden({0, 0, 0, 0, true});
            assert(!textBounds({0, 0, 10, 10}, text));
            GXVERTEX_STD_COLOR quad[] = {{0,0},{9,0},{9,9},{0,9}};
            scale = 1;
            DX7MapQuad(quad, false);
            for (auto v : quad) assert(v.x == quad[0].x);
        }
        assert(UIGetPaneClip() == outer);
    }
    assert(!UIGetPaneClip() && textBounds({0, 0, 10, 10}, text) && text.right == 10);
}
