//
//  poi_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef POI_SEARCH_RESULT_H
#define POI_SEARCH_RESULT_H

#include "common/poi_info.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class PoiSearchResult
 * @brief POI检索结果类，城市检索、周边检索、矩形区域检索服务都使用此结果类。
 */
class PoiSearchResult
{
public:
    PoiSearchResult();
    ~PoiSearchResult();
    /**
     * @brief 符合条件的检索结果总页数
     */
    int totalPageNum;

    /**
     * @brief 当前页的页数索引
     */
    int curPageIndex;

    /**
     * @brief 符合条件的检索结果总个数
     */
    int totalPOINum;

    /**
     * @brief 当前页的结果个数
     */
    int curPOINum;

    /**
     * @brief POI列表，成员是PoiInfo
     */
    std::vector<PoiInfo> poiInfoList;
};

/**
 * @class PoiDetailSearchResult
 * @brief POI详情检索结果类
 */
class PoiDetailSearchResult
{
public:
    PoiDetailSearchResult();
    ~PoiDetailSearchResult();

    /**
     * @brief 符合条件的检索结果总个数
     */
    int totalPOINum;

    /**
     * @brief POI列表，成员是PoiInfo
     */
    std::vector<PoiInfo> poiInfoList;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* POI_SEARCH_RESULT_H */
