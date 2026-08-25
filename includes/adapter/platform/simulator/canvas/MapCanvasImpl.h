/**
 * Copyright (c) Mac Device Co., Ltd. 2026-2026. All rights reserved.
 * Description: 百度地图canvas相关接口定义.
 * Author: hubenyong/00028613
 * Create: 2026-01-12
 */

#ifndef _MAP_CANVAS_IMPL_H_
#define _MAP_CANVAS_IMPL_H_

#include "CanvasContextCommonInterface.h"
#include <string>
#include <vector>

namespace baidu::rtos_map::view {

typedef struct {
    double a;
    double b;
    double c;
    double d;
    double e;
    double f;
} TransformArray;


class MapCanvasImpl : public CanvasContextCommonInterface {
public:
    MapCanvasImpl();
    ~MapCanvasImpl();

    /**
     * @brief 设置填充样式
     * @param style 填充样式（颜色、渐变或模式）
     */
    void setFillStyle(const std::string& style);

    /**
     * @brief 获取填充样式
     * @return 填充样式字符串
     */
    std::string getFillStyle() const;

    /**
     * @brief 设置描边样式
     * @param style 描边样式（颜色、渐变或模式）
     */
    void setStrokeStyle(const std::string& style);

    /**
     * @brief 获取描边样式
     * @return 描边样式字符串
     */
    std::string getStrokeStyle() const;

    /**
     * @brief 设置线条宽度
     * @param width 线条宽度
     */
    void setLineWidth(double width);

    /**
     * @brief 获取线条宽度
     * @return 线条宽度
     */
    double getLineWidth() const;

    /**
     * @brief 设置线条端点样式
     * @param cap 端点样式（"butt", "round", "square"）
     */
    void setLineCap(const std::string& cap);

    /**
     * @brief 设置线条虚线样式
     * @param segments 虚线样式数组
     */
    void setLineDash(const std::vector<double>& segments);

    /**
     * @brief 获取线条端点样式
     * @return 端点样式字符串
     */
    std::string getLineCap() const;

    /**
     * @brief 设置线条连接样式
     * @param join 连接样式（"round", "bevel", "miter"）
     */
    void setLineJoin(const std::string& join);

    /**
     * @brief 获取线条连接样式
     * @return 连接样式字符串
     */
    std::string getLineJoin() const;

    /**
     * @brief 设置全局透明度
     * @param alpha 透明度值（0.0-1.0）
     */
    void setGlobalAlpha(double alpha);

    /**
     * @brief 获取全局透明度
     * @return 透明度值
     */
    double getGlobalAlpha() const;

    /**
     * @brief 设置字体
     * @param font 字体字符串
     */
    void setFont(const std::string& font);

    /**
     * @brief 获取字体
     * @return 字体字符串
     */
    std::string getFont() const;

    /**
     * @brief 设置文本对齐方式
     * @param align 对齐方式（"start", "end", "left", "right", "center"）
     */
    void setTextAlign(const std::string& align);

    /**
     * @brief 获取文本对齐方式
     * @return 对齐方式字符串
     */
    std::string getTextAlign() const;

    /**
     * @brief 设置文本基线
     * @param baseline 基线（"top", "hanging", "middle", "alphabetic", "ideographic", "bottom"）
     */
    void setTextBaseline(const std::string& baseline);

    /**
     * @brief 获取文本基线
     * @return 基线字符串
     */
    std::string getTextBaseline() const;

    // ==================== 状态管理 ====================

    /**
     * @brief 保存当前绘图状态
     */
    void save();

    /**
     * @brief 恢复之前保存的绘图状态
     */
    void restore();

    // ==================== 变换方法 ====================

    /**
     * @brief 缩放绘图
     * @param x 水平缩放比例
     * @param y 垂直缩放比例
     */
    void scale(double x, double y);

    /**
     * @brief 旋转绘图
     * @param angle 旋转角度（弧度）
     */
    void rotate(double angle);

    /**
     * @brief 移动画布原点
     * @param x 水平移动距离
     * @param y 垂直移动距离
     */
    void translate(double x, double y);

    /**
     * @brief 应用变换矩阵
     * @param a 矩阵参数a
     * @param b 矩阵参数b
     * @param c 矩阵参数c
     * @param d 矩阵参数d
     * @param e 矩阵参数e
     * @param f 矩阵参数f
     */
    void transform(double a, double b, double c, double d, double e, double f);

    /**
     * @brief 设置变换矩阵
     * @param a 矩阵参数a
     * @param b 矩阵参数b
     * @param c 矩阵参数c
     * @param d 矩阵参数d
     * @param e 矩阵参数e
     * @param f 矩阵参数f
     */
    void setTransform(double a, double b, double c, double d, double e, double f);

    // ==================== 矩形绘制 ====================

    /**
     * @brief 创建矩形路径
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    void rect(double x, double y, double width, double height);

    /**
     * @brief 绘制填充矩形
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    void fillRect(double x, double y, double width, double height);

    /**
     * @brief 绘制矩形描边
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    void strokeRect(double x, double y, double width, double height);

    /**
     * @brief 清除矩形区域
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    void clearRect(double x, double y, double width, double height);

    // ==================== 路径绘制 ====================

    /**
     * @brief 开始新路径
     */
    void beginPath();

    /**
     * @brief 关闭路径
     */
    void closePath();

    /**
     * @brief 填充当前路径
     */
    void fill();

    /**
     * @brief 绘制当前路径描边
     */
    void stroke();

    /**
     * @brief 移动绘制点到指定坐标
     * @param x x坐标
     * @param y y坐标
     */
    void moveTo(double x, double y);

    /**
     * @brief 绘制直线到指定点
     * @param x 目标x坐标
     * @param y 目标y坐标
     */
    void lineTo(double x, double y);

    /**
     * @brief 绘制二次贝塞尔曲线
     * @param cpx 控制点x坐标
     * @param cpy 控制点y坐标
     * @param x 终点x坐标
     * @param y 终点y坐标
     */
    void quadraticCurveTo(double cpx, double cpy, double x, double y);

    /**
     * @brief 绘制三次贝塞尔曲线
     * @param cp1x 第一个控制点x坐标
     * @param cp1y 第一个控制点y坐标
     * @param cp2x 第二个控制点x坐标
     * @param cp2y 第二个控制点y坐标
     * @param x 终点x坐标
     * @param y 终点y坐标
     */
    void bezierCurveTo(double cp1x, double cp1y, double cp2x, double cp2y, double x, double y);

    /**
     * @brief 绘制圆弧路径
     * @param x1 第一个点x坐标
     * @param y1 第一个点y坐标
     * @param x2 第二个点x坐标
     * @param y2 第二个点y坐标
     * @param radius 半径
     */
    void arcTo(double x1, double y1, double x2, double y2, double radius);

    /**
     * @brief 绘制圆弧
     * @param x 圆心x坐标
     * @param y 圆心y坐标
     * @param radius 半径
     * @param startAngle 起始角度（弧度）
     * @param endAngle 结束角度（弧度）
     * @param anticlockwise 是否逆时针
     */
    void arc(double x, double y, double radius, double startAngle, double endAngle, bool anticlockwise = false);

    /**
     * @brief 设置裁剪区域
     */
    void clip();

    /**
     * @brief 判断点是否在路径内
     * @param x 点x坐标
     * @param y 点y坐标
     * @return 是否在路径内
     */
    bool isPointInPath(double x, double y);

    // ==================== 文本操作 ====================

    /**
     * @brief 绘制填充文本
     * @param text 文本内容
     * @param x x坐标
     * @param y y坐标
     * @param maxWidth 最大宽度（可选）
     */
    void fillText(const std::string& text, double x, double y, double maxWidth = -1);

    /**
     * @brief 绘制描边文本
     * @param text 文本内容
     * @param x x坐标
     * @param y y坐标
     * @param maxWidth 最大宽度（可选）
     */
    void strokeText(const std::string& text, double x, double y, double maxWidth = -1);

    /**
     * @brief 测量文本宽度和高度
     * @param text 文本内容
     * @param width 输出文本宽度
     * @param height 输出文本高度
     * @return 是否测量成功
     */
    bool measureText(const std::string& text, double& width, double& height);

    // ==================== 图像绘制 ====================

    /**
     * @brief 绘制图像
     * @param image 图像对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     */
    void drawImage(const std::shared_ptr<void>& image, double dx, double dy);

    /**
     * @brief 绘制图像（带缩放）
     * @param image 图像对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     * @param dw 目标宽度
     * @param dh 目标高度
     */
    void drawImage(const std::shared_ptr<void>& image, double dx, double dy, double dw, double dh);

    /**
     * @brief 绘制图像（带裁剪和缩放）
     * @param image 图像对象
     * @param sx 源x坐标
     * @param sy 源y坐标
     * @param sw 源宽度
     * @param sh 源高度
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     * @param dw 目标宽度
     * @param dh 目标高度
     */
    void drawImage(const std::shared_ptr<void>& image, double sx, double sy, double sw, double sh,
                          double dx, double dy, double dw, double dh);

    // ==================== 渐变和图案 ====================

    /**
     * @brief 创建线性渐变
     * @param x0 起始点x坐标
     * @param y0 起始点y坐标
     * @param x1 结束点x坐标
     * @param y1 结束点y坐标
     * @return 渐变对象
     */
    std::shared_ptr<void> createLinearGradient(double x0, double y0, double x1, double y1);

    /**
     * @brief 创建径向渐变
     * @param x0 起始圆心x坐标
     * @param y0 起始圆心y坐标
     * @param r0 起始半径
     * @param x1 结束圆心x坐标
     * @param y1 结束圆心y坐标
     * @param r1 结束半径
     * @return 渐变对象
     */
    std::shared_ptr<void> createRadialGradient(double x0, double y0, double r0,
                                                       double x1, double y1, double r1);

    /**
     * @brief 创建图案
     * @param image 图像对象
     * @param repetition 重复方式
     * @return 图案对象
     */
    std::shared_ptr<void> createPattern(const std::shared_ptr<void>& image, const std::string& repetition);

    // ==================== 像素操作 ====================

    /**
     * @brief 获取图像数据
     * @param sx 起始x坐标
     * @param sy 起始y坐标
     * @param sw 宽度
     * @param sh 高度
     * @return 图像数据对象
     */
    std::shared_ptr<void> getImageData(double sx, double sy, double sw, double sh);

    /**
     * @brief 放置图像数据
     * @param imageData 图像数据对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     */
    void putImageData(const std::shared_ptr<void>& imageData, double dx, double dy);

    /**
     * @brief 放置图像数据（带裁剪）
     * @param imageData 图像数据对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     * @param dirtyX 脏区域x坐标
     * @param dirtyY 脏区域y坐标
     * @param dirtyWidth 脏区域宽度
     * @param dirtyHeight 脏区域高度
     */
    void putImageData(const std::shared_ptr<void>& imageData, double dx, double dy,
                             double dirtyX, double dirtyY, double dirtyWidth, double dirtyHeight);

    // ==================== 阴影效果 ====================

    /**
     * @brief 设置阴影水平偏移
     * @param offsetX 水平偏移距离
     */
    void setShadowOffsetX(double offsetX);

    /**
     * @brief 获取阴影水平偏移
     * @return 水平偏移距离
     */
    double getShadowOffsetX() const;

    /**
     * @brief 设置阴影垂直偏移
     * @param offsetY 垂直偏移距离
     */
    void setShadowOffsetY(double offsetY);

    /**
     * @brief 获取阴影垂直偏移
     * @return 垂直偏移距离
     */
    double getShadowOffsetY() const;

    /**
     * @brief 设置阴影模糊
     * @param blur 模糊程度
     */
    void setShadowBlur(double blur);

    /**
     * @brief 获取阴影模糊
     * @return 模糊程度
     */
    double getShadowBlur() const;

    /**
     * @brief 设置阴影颜色
     * @param color 颜色字符串
     */
    void setShadowColor(const std::string& color);

    /**
     * @brief 获取阴影颜色
     * @return 颜色字符串
     */
    std::string getShadowColor() const;

    // ==================== 合成操作 ====================

    /**
     * @brief 设置全局合成操作
     * @param operation 合成操作类型
     */
    void setGlobalCompositeOperation(const std::string& operation);

    /**
     * @brief 获取全局合成操作
     * @return 合成操作类型
     */
    std::string getGlobalCompositeOperation() const;

    // ==================== 其他方法 ====================

    /**
     * @brief 设置Canvas对象
     * @param canvas Canvas指针
     *
     * 用于设置底层Canvas对象，支持外部生命周期管理
     * 注意：此方法不负责Canvas对象的生命周期管理
     */
    void setCanvas(void* canvas);
    void setCanvasSize(int width, int height);

    /**
     * @brief 检查Canvas是否有效
     * @return 如果Canvas有效返回true，否则返回false
     */
    bool isCanvasValid() const;

    /**
     * @brief 清除整个画布
     */
    void clear();

    /**
     * @brief 绘制圆形
     * @param x 圆心x坐标
     * @param y 圆心y坐标
     * @param radius 半径
     * @param style 样式对象
     */
    void drawCircle(double x, double y, double radius, void* style);

    /**
     * @brief 绘制路径
     * @param path 路径对象
     * @param style 样式对象
     */
    void drawPath(void* path, void* style);

    /**
     * @brief 裁剪矩形区域
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    void clipRect(double x, double y, double width, double height);

    /**
     * @brief 旋转（带中心点）
     * @param angle 旋转角度（弧度）
     * @param centerX 中心点x坐标
     * @param centerY 中心点y坐标
     */
    void rotate(double angle, double centerX, double centerY);

private:
    std::string fillStyle_;
    std::string strokeStyle_;
    double lineWidth_;
    std::string lineCap_;
    std::vector<double> lineDash_;
    std::string lineJoin_;
    double globalAlpha_;
    std::string font_;
    std::string textAlign_;
    std::string textBaseline_;
    double shadowOffsetX_;
    double shadowOffsetY_;
    double shadowBlur_;
    std::string shadowColor_;
    std::string globalCompositeOperation_;
    void* canvas_;
    TransformArray transform_;
    int canvas_width_{0};
    int canvas_height_{0};
};
}

#endif //_MAP_CANVAS_IMPL_H