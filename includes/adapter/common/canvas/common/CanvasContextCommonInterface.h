/**
 * @file CanvasContextCommonInterface.h
 * @brief Canvas 2D绘图上下文接口抽象类定义
 * @author 百度地图SDK团队
 * @date 2024
 */

#ifndef CANVAS_CONTEXT_COMMON_INTERFACE_H
#define CANVAS_CONTEXT_COMMON_INTERFACE_H

#include <cstdint>
#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <cstdint>

namespace baidu::rtos_map::view {

/**
 * @brief Canvas 2D绘图上下文接口抽象类
 *
 * 定义Canvas 2D绘图上下文的所有操作接口，包括绘制、变换、样式等
 */
class CanvasContextCommonInterface {
public:
    virtual ~CanvasContextCommonInterface() = default;

    // ==================== 属性设置 ====================

    /**
     * @brief 设置填充样式
     * @param style 填充样式（颜色、渐变或模式）
     */
    virtual void setFillStyle(const std::string& style) = 0;

    /**
     * @brief 获取填充样式
     * @return 填充样式字符串
     */
    virtual std::string getFillStyle() const = 0;

    /**
     * @brief 设置描边样式
     * @param style 描边样式（颜色、渐变或模式）
     */
    virtual void setStrokeStyle(const std::string& style) = 0;

    /**
     * @brief 获取描边样式
     * @return 描边样式字符串
     */
    virtual std::string getStrokeStyle() const = 0;

    /**
     * @brief 设置线条宽度
     * @param width 线条宽度
     */
    virtual void setLineWidth(double width) = 0;

    /**
     * @brief 获取线条宽度
     * @return 线条宽度
     */
    virtual double getLineWidth() const = 0;

    /**
     * @brief 设置线条端点样式
     * @param cap 端点样式（"butt", "round", "square"）
     */
    virtual void setLineCap(const std::string& cap) = 0;

    /**
     * @brief 设置线条虚线样式
     * @param segments 虚线样式数组
     * @note 例如，{5, 15} 表示每5像素画一条线段，然后空出15像素
     * @note 默认情况下，线条是实线
     * @note 如果传入空数组，则重置为实线
     *
     */
    virtual void setLineDash(const std::vector<double>& segments) = 0;

    /**
     * @brief 获取线条端点样式
     * @return 端点样式字符串
     */
    virtual std::string getLineCap() const = 0;

    /**
     * @brief 设置线条连接样式
     * @param join 连接样式（"round", "bevel", "miter"）
     */
    virtual void setLineJoin(const std::string& join) = 0;

    /**
     * @brief 获取线条连接样式
     * @return 连接样式字符串
     */
    virtual std::string getLineJoin() const = 0;

    /**
     * @brief 设置全局透明度
     * @param alpha 透明度值（0.0-1.0）
     */
    virtual void setGlobalAlpha(double alpha) = 0;

    /**
     * @brief 获取全局透明度
     * @return 透明度值
     */
    virtual double getGlobalAlpha() const = 0;

    /**
     * @brief 设置字体
     * @param font 字体字符串
     */
    virtual void setFont(const std::string& font) = 0;

    /**
     * @brief 获取字体
     * @return 字体字符串
     */
    virtual std::string getFont() const = 0;

    /**
     * @brief 设置文本对齐方式
     * @param align 对齐方式（"start", "end", "left", "right", "center"）
     */
    virtual void setTextAlign(const std::string& align) = 0;

    /**
     * @brief 获取文本对齐方式
     * @return 对齐方式字符串
     */
    virtual std::string getTextAlign() const = 0;

    /**
     * @brief 设置文本基线
     * @param baseline 基线（"top", "hanging", "middle", "alphabetic", "ideographic", "bottom"）
     */
    virtual void setTextBaseline(const std::string& baseline) = 0;

    /**
     * @brief 获取文本基线
     * @return 基线字符串
     */
    virtual std::string getTextBaseline() const = 0;

    // ==================== 状态管理 ====================

    /**
     * @brief 保存当前绘图状态
     */
    virtual void save() = 0;

    /**
     * @brief 恢复之前保存的绘图状态
     */
    virtual void restore() = 0;

    // ==================== 变换方法 ====================

    /**
     * @brief 缩放绘图
     * @param x 水平缩放比例
     * @param y 垂直缩放比例
     */
    virtual void scale(double x, double y) = 0;

    /**
     * @brief 旋转绘图
     * @param angle 旋转角度（弧度）
     */
    virtual void rotate(double angle) = 0;

    /**
     * @brief 移动画布原点
     * @param x 水平移动距离
     * @param y 垂直移动距离
     */
    virtual void translate(double x, double y) = 0;

    /**
     * @brief 应用变换矩阵
     * @param a 矩阵参数a
     * @param b 矩阵参数b
     * @param c 矩阵参数c
     * @param d 矩阵参数d
     * @param e 矩阵参数e
     * @param f 矩阵参数f
     */
    virtual void transform(double a, double b, double c, double d, double e, double f) = 0;

    /**
     * @brief 设置变换矩阵
     * @param a 矩阵参数a
     * @param b 矩阵参数b
     * @param c 矩阵参数c
     * @param d 矩阵参数d
     * @param e 矩阵参数e
     * @param f 矩阵参数f
     */
    virtual void setTransform(double a, double b, double c, double d, double e, double f) = 0;

    // ==================== 矩形绘制 ====================

    /**
     * @brief 创建矩形路径
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    virtual void rect(double x, double y, double width, double height) = 0;

    /**
     * @brief 绘制填充矩形
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    virtual void fillRect(double x, double y, double width, double height) = 0;

    /**
     * @brief 绘制矩形描边
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    virtual void strokeRect(double x, double y, double width, double height) = 0;

    /**
     * @brief 清除矩形区域
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    virtual void clearRect(double x, double y, double width, double height) = 0;

    // ==================== 路径绘制 ====================

    /**
     * @brief 开始新路径
     */
    virtual void beginPath() = 0;

    /**
     * @brief 关闭路径
     */
    virtual void closePath() = 0;

    /**
     * @brief 填充当前路径
     */
    virtual void fill() = 0;

    /**
     * @brief 绘制当前路径描边
     */
    virtual void stroke() = 0;

    /**
     * @brief 优化接口：直接设置路径数据和变换（避免多次push_back和逐点计算）
     * @param pathCmds 路径命令数组（CMD_MOVE_TO, CMD_LINE_TO, CMD_CLOSE等）
     * @param pathData 路径数据数组（坐标点，保持原始瓦片坐标）
     * @param offsetX 偏移量X（屏幕坐标）
     * @param offsetY 偏移量Y（屏幕坐标）
     * @param scaleX 缩放比例X
     * @param scaleY 缩放比例Y
     * @note 设置后需要调用fill()或stroke()来实际渲染
     * @note 使用copy赋值，因为数据可能被多次使用（多帧渲染）
     * @note 如果实现类不支持此接口，可以不实现（返回空实现），将回退到旧的渲染方式
     */
    virtual void SetDrawPath(const std::vector<uint8_t>& pathCmds, 
                             const std::vector<float>& pathData,
                             double offsetX, double offsetY,
                             double scaleX, double scaleY) {
        // 默认空实现，不支持此优化的平台可以忽略
        (void)pathCmds;
        (void)pathData;
        (void)offsetX;
        (void)offsetY;
        (void)scaleX;
        (void)scaleY;
    }

    /**
     * @brief 移动绘制点到指定坐标
     * @param x x坐标
     * @param y y坐标
     */
    virtual void moveTo(double x, double y) = 0;

    /**
     * @brief 绘制直线到指定点
     * @param x 目标x坐标
     * @param y 目标y坐标
     */
    virtual void lineTo(double x, double y) = 0;

    /**
     * @brief 绘制二次贝塞尔曲线
     * @param cpx 控制点x坐标
     * @param cpy 控制点y坐标
     * @param x 终点x坐标
     * @param y 终点y坐标
     */
    virtual void quadraticCurveTo(double cpx, double cpy, double x, double y) = 0;

    /**
     * @brief 绘制三次贝塞尔曲线
     * @param cp1x 第一个控制点x坐标
     * @param cp1y 第一个控制点y坐标
     * @param cp2x 第二个控制点x坐标
     * @param cp2y 第二个控制点y坐标
     * @param x 终点x坐标
     * @param y 终点y坐标
     */
    virtual void bezierCurveTo(double cp1x, double cp1y, double cp2x, double cp2y, double x, double y) = 0;

    /**
     * @brief 绘制圆弧路径
     * @param x1 第一个点x坐标
     * @param y1 第一个点y坐标
     * @param x2 第二个点x坐标
     * @param y2 第二个点y坐标
     * @param radius 半径
     */
    virtual void arcTo(double x1, double y1, double x2, double y2, double radius) = 0;

    /**
     * @brief 绘制圆弧
     * @param x 圆心x坐标
     * @param y 圆心y坐标
     * @param radius 半径
     * @param startAngle 起始角度（弧度）
     * @param endAngle 结束角度（弧度）
     * @param anticlockwise 是否逆时针
     */
    virtual void arc(double x, double y, double radius, double startAngle, double endAngle, bool anticlockwise = false) = 0;

    /**
     * @brief 设置裁剪区域
     */
    virtual void clip() = 0;

    /**
     * @brief 判断点是否在路径内
     * @param x 点x坐标
     * @param y 点y坐标
     * @return 是否在路径内
     */
    virtual bool isPointInPath(double x, double y) = 0;

    // ==================== 文本操作 ====================

    /**
     * @brief 绘制填充文本
     * @param text 文本内容
     * @param x x坐标
     * @param y y坐标
     * @param maxWidth 最大宽度（可选）
     */
    virtual void fillText(const std::string& text, double x, double y, double maxWidth = -1) = 0;
    
    /**
     * @brief 绘制描边文本
     * @param text 文本内容
     * @param x x坐标
     * @param y y坐标
     * @param maxWidth 最大宽度（可选）
     */
    virtual void strokeText(const std::string& text, double x, double y, double maxWidth = -1) = 0;

    /**
     * @brief 测量文本宽度和高度
     * @param text 文本内容
     * @param width 输出文本宽度
     * @param height 输出文本高度
     * @return 是否测量成功
     */
    virtual bool measureText(const std::string& text, double& width, double& height) = 0;

    // ==================== 图像绘制 ====================

    /**
     * @brief 绘制图像
     * @param image 图像对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     */
    virtual void drawImage(const std::shared_ptr<void>& image, double dx, double dy) = 0;

    /**
     * @brief 绘制图像（带缩放）
     * @param image 图像对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     * @param dw 目标宽度
     * @param dh 目标高度
     */
    virtual void drawImage(const std::shared_ptr<void>& image, double dx, double dy, double dw, double dh) = 0;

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
    virtual void drawImage(const std::shared_ptr<void>& image, double sx, double sy, double sw, double sh,
                          double dx, double dy, double dw, double dh) = 0;

    // ==================== 渐变和图案 ====================

    /**
     * @brief 创建线性渐变
     * @param x0 起始点x坐标
     * @param y0 起始点y坐标
     * @param x1 结束点x坐标
     * @param y1 结束点y坐标
     * @return 渐变对象
     */
    virtual std::shared_ptr<void> createLinearGradient(double x0, double y0, double x1, double y1) = 0;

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
    virtual std::shared_ptr<void> createRadialGradient(double x0, double y0, double r0,
                                                       double x1, double y1, double r1) = 0;

    /**
     * @brief 创建图案
     * @param image 图像对象
     * @param repetition 重复方式
     * @return 图案对象
     */
    virtual std::shared_ptr<void> createPattern(const std::shared_ptr<void>& image, const std::string& repetition) = 0;

    // ==================== 像素操作 ====================

    /**
     * @brief 获取图像数据
     * @param sx 起始x坐标
     * @param sy 起始y坐标
     * @param sw 宽度
     * @param sh 高度
     * @return 图像数据对象
     */
    virtual std::shared_ptr<void> getImageData(double sx, double sy, double sw, double sh) = 0;

    /**
     * @brief 放置图像数据
     * @param imageData 图像数据对象
     * @param dx 目标x坐标
     * @param dy 目标y坐标
     */
    virtual void putImageData(const std::shared_ptr<void>& imageData, double dx, double dy) = 0;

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
    virtual void putImageData(const std::shared_ptr<void>& imageData, double dx, double dy,
                             double dirtyX, double dirtyY, double dirtyWidth, double dirtyHeight) = 0;

    // ==================== 阴影效果 ====================

    /**
     * @brief 设置阴影水平偏移
     * @param offsetX 水平偏移距离
     */
    virtual void setShadowOffsetX(double offsetX) = 0;

    /**
     * @brief 获取阴影水平偏移
     * @return 水平偏移距离
     */
    virtual double getShadowOffsetX() const = 0;

    /**
     * @brief 设置阴影垂直偏移
     * @param offsetY 垂直偏移距离
     */
    virtual void setShadowOffsetY(double offsetY) = 0;

    /**
     * @brief 获取阴影垂直偏移
     * @return 垂直偏移距离
     */
    virtual double getShadowOffsetY() const = 0;

    /**
     * @brief 设置阴影模糊
     * @param blur 模糊程度
     */
    virtual void setShadowBlur(double blur) = 0;

    /**
     * @brief 获取阴影模糊
     * @return 模糊程度
     */
    virtual double getShadowBlur() const = 0;

    /**
     * @brief 设置阴影颜色
     * @param color 颜色字符串
     */
    virtual void setShadowColor(const std::string& color) = 0;

    /**
     * @brief 获取阴影颜色
     * @return 颜色字符串
     */
    virtual std::string getShadowColor() const = 0;

    // ==================== 合成操作 ====================

    /**
     * @brief 设置全局合成操作
     * @param operation 合成操作类型
     */
    virtual void setGlobalCompositeOperation(const std::string& operation) = 0;

    /**
     * @brief 获取全局合成操作
     * @return 合成操作类型
     */
    virtual std::string getGlobalCompositeOperation() const = 0;

    // ==================== 其他方法 ====================

    /**
     * @brief 设置Canvas对象
     * @param canvas Canvas指针
     *
     * 用于设置底层Canvas对象，支持外部生命周期管理
     * 注意：此方法不负责Canvas对象的生命周期管理
     */
    virtual void setCanvas(void* canvas) = 0;

    /**
     * @brief 检查Canvas是否有效
     * @return 如果Canvas有效返回true，否则返回false
     */
    virtual bool isCanvasValid() const = 0;

    /**
     * @brief 清除整个画布
     */
    virtual void clear() = 0;

    /**
     * @brief 绘制圆形
     * @param x 圆心x坐标
     * @param y 圆心y坐标
     * @param radius 半径
     * @param style 样式对象
     */
    virtual void drawCircle(double x, double y, double radius, void* style) = 0;

    /**
     * @brief 绘制路径
     * @param path 路径对象
     * @param style 样式对象
     */
    virtual void drawPath(void* path, void* style) = 0;

    /**
     * @brief 裁剪矩形区域
     * @param x 左上角x坐标
     * @param y 左上角y坐标
     * @param width 宽度
     * @param height 高度
     */
    virtual void clipRect(double x, double y, double width, double height) = 0;

    /**
     * @brief 旋转（带中心点）
     * @param angle 旋转角度（弧度）
     * @param centerX 中心点x坐标
     * @param centerY 中心点y坐标
     */
    virtual void rotate(double angle, double centerX, double centerY) = 0;
};

} // namespace baidu::rtos_map::view

#endif // CANVAS_CONTEXT_COMMON_INTERFACE_H
