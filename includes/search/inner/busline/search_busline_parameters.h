//
//  search_busline_parameters.h
//  Search
//
//  Created by zhangbaojin on 2023/10/20.
//

#ifndef SEARCH_BUSLINE_PARAMETERS_H
#define SEARCH_BUSLINE_PARAMETERS_H

#include <string>
#include <map>
#include <vector>

#include "search_inner_namespace.h"
#include "search_define.h"
#include "model/busline_search_option.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
class SearchBuslineParameters
{
public:
    /**
     * @brief 公交详情检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getBuslineParameters(BuslineSearchOption option);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* SEARCH_BUSLINE_PARAMETERS_H */
