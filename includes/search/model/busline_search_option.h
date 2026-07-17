//
//  busline_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/10/20.
//

#ifndef BUSLINE_SEARCH_OPTION_H
#define BUSLINE_SEARCH_OPTION_H

#include <string>
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class BuslineSearchOption
 * @brief 公交线路检索信息类
 */
class BuslineSearchOption
{
public:
    BuslineSearchOption();
    ~BuslineSearchOption();

    /**
     * @brief 城市名
     */
    std::string city;

    /**
     * @brief 公交线路的uid
     * @details 从Sug检索或者POI城市检索中搜索公交线路,得到的结果中获取。
     */
    std::string busLineUid;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* BUSLINE_SEARCH_OPTION_H */
