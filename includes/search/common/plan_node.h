//
//  plan_node.h
//  Search
//
//  Created by zhangbaojin on 2023/8/21.
//

#ifndef PLAN_NODE_H
#define PLAN_NODE_H

#include <string>
#include <vector>

#include "coordinate.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/// 线路检索节点信息,一个路线检索节点可以通过经纬度坐标或城市名加地名确定
class PlanNode
{
public:
    // 节点所在城市
    std::string cityName;

    // 节点所在城市ID
    int cityID;

    // 节点名称
    std::string name;

    // 节点坐标
    Coordinate pt;

    // poi uid
    std::string uid;

    PlanNode();
    ~PlanNode();
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* PLAN_NODE_H */
