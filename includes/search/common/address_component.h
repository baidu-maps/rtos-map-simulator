//
//  address_component.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef ADDRESS_COMPONENT_H
#define ADDRESS_COMPONENT_H

#include <string>
#include "coordinate.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class AddressComponent
 * @brief 此类表示地址结果的层次化信息
 */
class AddressComponent
{
public:
    /**
     * @brief 国家
     */
    std::string country;

    /**
     * @brief 省份名称
     */
    std::string province;

    /**
     * @brief 城市名称
     */
    std::string city;

    /**
     * @brief 区县名称
     */
    std::string district;

    /**
     * @brief 乡镇
     */
    std::string town;

    /**
     * @brief 街道名称
     */
    std::string streetName;

    /**
     * @brief 街道号码
     */
    std::string streetNumber;

    /**
     * @brief 行政区域编码
     */
    std::string adCode;

    /**
     * @brief 国家代码
     */
    std::string countryCode;

    /**
     * @brief 国家英文缩写(三位)
     */
    std::string countryCodeISO;

    /**
     * @brief 国家英文缩写(两位)
     */
    std::string countryCodeISO2;

    /**
     * @brief 乡镇id
     */
    std::string townCode;

    /**
     * @brief 城市所在级别
     * @details 仅国外有参考意义。国外行政区划与中国有差异，城市对应的层级不一定为『city』。country、province、city、district、town分别对应0-4级，
     * 若city_level=3，则district层级为该国家的city层级
     */
    std::string cityLevel;

    /**
     * @brief 相对当前坐标点的方向，当有门牌号的时候返回数据
     */
    std::string direction;

    /**
     * @brief 相对当前坐标点的距离，当有门牌号的时候返回数据
     */
    std::string distance;

    AddressComponent();
    ~AddressComponent();
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ADDRESS_COMPONENT_H */
