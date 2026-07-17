//
//  guidebook_search_option.h
//  Search
//
//  Guidebook 模块（步行规划等导览类检索）的请求参数模型
//

#ifndef GUIDEBOOK_SEARCH_OPTION_H
#define GUIDEBOOK_SEARCH_OPTION_H

#include <string>

#include "search_namespace.h"
#include "common/coordinate.h"

NAMESPACE_BAIDU_SEARCH_BEGIN

/**
 * @class WalkPlanNode
 * @brief 步行规划起终点节点（对应 sn/en 中的 JSON 字段）
 */
class WalkPlanNode
{
public:
    /** @brief 关键字（type=2 时必填） */
    std::string keyword;
    /** @brief 备用关键字 */
    std::string keyword2;
    /** @brief 节点类型：1=坐标(xy)，2=关键字(keyword)，默认 2 */
    int type = 2;
    /** @brief POI uid，可为空 */
    std::string uid;
    /** @brief 墨卡托坐标，格式 "x,y"（type=1 时必填） */
    std::string xy;

    Coordinate pt;
};

/**
 * @class WalkPlanSearchOption
 * @brief 路书 (qt=walkplan) 查询参数
 */
class WalkPlanSearchOption
{
public:
    WalkPlanSearchOption();
    ~WalkPlanSearchOption();

    /** @brief 起点 */
    WalkPlanNode from;
    /** @brief 终点 */
    WalkPlanNode to;
    /** @brief 协议版本，默认 6 */
    int version = 6;
    /** @brief 跑步路线规划标识。固定传1 */
    int run = 1;
    /** @brief 单段距离（公里） */
    int run_dis = 5;
    /** @brief 段索引，默认 0 */
    int run_index = 0;
    /** @brief 返回格式，默认 "json" */
    std::string rp_format = "json";
    /** @brief 路径类型，默认 1 */
    int spath_type = 1;
    /** @brief 资源 ID，默认 "02" */
    std::string resid = "02";
};

class WalkPlanPbUrlSearchOption
{
public:
    WalkPlanPbUrlSearchOption();
    ~WalkPlanPbUrlSearchOption();
    std::string walkplan_pb_url;
};
/**
 * @class GuideBookListSearchOption
 * @brief 路书列表 查询参数
 *
 * 业务类型：骑行路书=101，步行=102，跑步推荐路线=2102
 */
class GuideBookListSearchOption
{
public:
    GuideBookListSearchOption();
    ~GuideBookListSearchOption();

    /** @brief 业务类型，数据分流唯一字段（必填） */
    int business;
    /** @brief 定位城市 ID */
    int c;
    /** @brief 筛选城市 ID */
    int city_id;
    /** @brief 用户唯一标识 */
    std::string cuid;
    /** @brief 路书 no 起点，与 current_index 互斥（暂未使用） */
    // std::string current_id;
    /** @brief 结果起始索引，与 current_id 互斥 */
    int current_index;
    /** @brief 需要返回的结果数 */
    int current_num;
    /** @brief 定位坐标墨卡托 X */
    double loc_x;
    /** @brief 定位坐标墨卡托 Y */
    double loc_y;
    /** @brief 请求来源：NA端=0或空，FE=1 */
    int rb_from;
    /** @brief 版本号 */
    std::string sv;
    /** @brief tab 分类 ID，留空时返回第一个 */
    int tab_id;
    /** @brief 请求过滤距离，单位为米 */
    int max_distance;

    Coordinate pt;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* GUIDEBOOK_SEARCH_OPTION_H */
