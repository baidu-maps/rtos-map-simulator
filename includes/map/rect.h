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

        static VBool IsIntersect(VRect* lpRect1, VRect* lpRect2);
    };
}
#endif