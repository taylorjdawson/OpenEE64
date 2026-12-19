// Window pixels, half-open. A control copies this with its draw data.
// The default is unrestricted. A zero-area clip still runs virtual draw
// methods so the control consumes its normal draw count.
#ifndef LLE_UIPANECLIP_H
#define LLE_UIPANECLIP_H

struct UIPaneClip {
    float mLeft = 0, mTop = 0, mRight = 0, mBottom = 0;
    bool mEnabled = false;

    bool operator==(const UIPaneClip& other) const
    {
        return mEnabled == other.mEnabled && mLeft == other.mLeft && mTop == other.mTop &&
               mRight == other.mRight && mBottom == other.mBottom;
    }

    void Intersect(const UIPaneClip& outer)
    {
        if (!outer.mEnabled)
            return;
        if (!mEnabled) {
            *this = outer;
            return;
        }
        if (mLeft < outer.mLeft) mLeft = outer.mLeft;
        if (mTop < outer.mTop) mTop = outer.mTop;
        if (mRight > outer.mRight) mRight = outer.mRight;
        if (mBottom > outer.mBottom) mBottom = outer.mBottom;
    }

    // The UI's rectangular background, border strips and bitmap quads.
    // Crop after mapping, before batching. Keep bitmap samples in place.
    template<class Vertex> void CropQuad(Vertex* vertices, bool textured) const
    {
        const float left = mLeft - 0.5f, top = mTop - 0.5f;
        const float right = mRight - 0.5f, bottom = mBottom - 0.5f;
        const float x = vertices[0].x, y = vertices[0].y;
        const float width = vertices[1].x - x;
        // The last two corners may be in strip or perimeter order.
        const float height = vertices[2].y - y;
        if (left >= right || top >= bottom || x >= right || y >= bottom ||
            x + width <= left || y + height <= top || width <= 0 || height <= 0) {
            for (int i = 0; i < 4; ++i)
                vertices[i].x = left;
            return;
        }
        float du = 0, dv = 0;
        if (textured) {
            du = (vertices[1].tu - vertices[0].tu) / width;
            dv = (vertices[2].tv - vertices[0].tv) / height;
        }
        for (int i = 0; i < 4; ++i) {
            Vertex& v = vertices[i];
            float cx = v.x < left ? left : v.x > right ? right : v.x;
            float cy = v.y < top ? top : v.y > bottom ? bottom : v.y;
            if (textured) {
                v.tu += (cx - v.x) * du;
                v.tv += (cy - v.y) * dv;
            }
            v.x = cx;
            v.y = cy;
        }
    }
};

LLE_API const UIPaneClip* UIGetPaneClip();

#endif
