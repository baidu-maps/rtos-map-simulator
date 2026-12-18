#ifndef RECT_H
#define RECT_H

// #include "v_com_define.h"
#include "../base/v_point.h"

// 简化，点结构保持一致性，使用VDPOINT
namespace baidu::rtos_map::utils::geo {

    struct VSize
    {
        double width;  // 宽度
        double height; // 高度
        VSize(double width, double height) : width(width), height(height) {}
    };
    
    class VRect
    {
    public:

        VDouble left;    // 左
        VDouble top;    // 上
        VDouble right;    // 右
        VDouble bottom;    // 下

        /** 构造函数 */
        VRect();

        /** 使用上下左右构造 */
        VRect(VDouble l, VDouble t, VDouble r, VDouble b);

        /** 使用起点坐标和大小 */
        VRect(VDPOINT point, VSize size);

        /** 使用左上点、右下点构造 */
        VRect(VDPOINT topLeft, VDPOINT bottomRight);

        /** Attributes (in addition to RECT members) */
        /** retrieves the width */
        VDouble Width() const;

        /** returns the height */
        VDouble Height() const;

        /** returns the size */
        VSize Size() const;

        /** reference to the top-left point */
        VDPOINT TopLeft();

        /** reference to the bottom-right point */
        VDPOINT BottomRight();

        /** const reference to the top-left point */
        const VDPOINT TopLeft() const;

        /** const reference to the bottom-right point */
        const VDPOINT BottomRight() const;

        /** the geometric center point of the rectangle */
        VDPOINT CenterPoint() const;

        /**
         * 判断一个点是否在矩形中
         *        @param point [in] 点信息
         *
         *        @return 在矩形内部返回V_TRUE,否则返回V_FALSE.
         */
        VBool PtInRect(VDPOINT point) const;

        // 判断两矩形是否相交（右/下为开区间）。内联：POI 碰撞剔除每帧要调 10^4~10^5 次，
        // 而函数体只有两次判空加四次比较，跨 TU 调用开销与函数体同量级。
        static inline VBool IsIntersect(VRect* lpRect1, VRect* lpRect2)
        {
            if (lpRect1 == V_NULL || lpRect2 == V_NULL)
            {
                return V_FALSE;
            }

            if (lpRect1->right <= lpRect2->left) {
                return V_FALSE;
            } else if (lpRect1->left >= lpRect2->right) {
                return V_FALSE;
            } else if (lpRect1->top >= lpRect2->bottom) {
                return V_FALSE;
            } else if (lpRect1->bottom <= lpRect2->top) {
                return V_FALSE;
            } else {
                return V_TRUE;
            }
        }
    };

    // 单精度矩形：屏幕像素量（如标注包围盒）用，避免在只有单精度 FPU 的芯片上走软浮点。
    // 相交语义与 VRect::IsIntersect 一致（右/下为开区间）。
    class VRectF
    {
    public:

        VFloat left;    // 左
        VFloat top;    // 上
        VFloat right;    // 右
        VFloat bottom;    // 下

        /** 使用上下左右构造 */
        VRectF(VFloat l, VFloat t, VFloat r, VFloat b) : left(l), top(t), right(r), bottom(b) {}

        // 判断两矩形是否相交（右/下为开区间），内联原因同 VRect::IsIntersect
        static inline VBool IsIntersect(const VRectF* lpRect1, const VRectF* lpRect2)
        {
            if (lpRect1 == V_NULL || lpRect2 == V_NULL)
            {
                return V_FALSE;
            }

            if (lpRect1->right <= lpRect2->left) {
                return V_FALSE;
            } else if (lpRect1->left >= lpRect2->right) {
                return V_FALSE;
            } else if (lpRect1->top >= lpRect2->bottom) {
                return V_FALSE;
            } else if (lpRect1->bottom <= lpRect2->top) {
                return V_FALSE;
            } else {
                return V_TRUE;
            }
        }
    };
}
#endif