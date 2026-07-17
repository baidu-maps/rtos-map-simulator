//
//  route_node.h
//  Search
//
//  Created by zhangbaojin on 2023/10/20.
//

#ifndef ROUTE_NODE_H
#define ROUTE_NODE_H

#include <string>

#include "coordinate.h"
// #include "route_node.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class RouteNode
 * @brief 此类表示路线中的一节点，节点包括：路线起终点，公交站点等
 */
class RouteNode
{
public:
    /**
     * @brief 构造函数
     */
    RouteNode();
    /**
     * @brief 析构函数
     */
    ~RouteNode();

    /**
     * @brief 该节点uid
     */
    std::string uid;

    /**
     * @brief 该节点的名称
     */
    std::string title;

    /**
     * @brief 该节点的坐标
     */
    Coordinate location;
};

/**
 * @class BusStation
 * @brief 此类表示公交站点信息
 */
class BusStation : public RouteNode
{
public:
    /**
     * @brief 构造函数
     */
    BusStation();
    /**
     * @brief 析构函数
     */
    ~BusStation();
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ROUTE_NODE_H */
