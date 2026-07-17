//
//  coordinate.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef COORDINATE_H
#define COORDINATE_H

#include <stdio.h>
#include "../search_namespace.h"

// TODO: 下沉至base组件或复用struct LatLng替换Coordinate类
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class Coordinate
 * @brief 经纬度类
 */
class Coordinate
{
public:
    /**
     * @brief 纬度
     */
    double latitude;

    /**
     * @brief 经度
     */
    double longitude;
    Coordinate();
    /**
     * @brief 构造函数
     * @param lat 纬度
     * @param lon 经度
     */
    Coordinate(double lat, double lon);
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* COORDINATE_H */
