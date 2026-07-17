#ifndef MAPSDK_SEARCH_VNAMESPACE_H
#define MAPSDK_SEARCH_VNAMESPACE_H

#define NAMESPACE_BAIDU_SEARCH baidu_search

/** namespace开始宏 */
#define NAMESPACE_BAIDU_SEARCH_BEGIN \
    namespace NAMESPACE_BAIDU_SEARCH \
    {
/** namespace结束宏 */
#define NAMESPACE_BAIDU_SEARCH_END }
/** namespace使用宏 */
#define NAMESPACE_BAIDU_SEARCH_USE using namespace NAMESPACE_BAIDU_SEARCH;

#endif // MAPSDK_SEARCH_VNAMESPACE_H