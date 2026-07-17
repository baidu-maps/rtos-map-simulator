//
//  guidebook_search_result.h
//  Search
//
//  Guidebook 模块（步行规划等导览类检索）的结果模型
//

#ifndef GUIDEBOOK_SEARCH_RESULT_H
#define GUIDEBOOK_SEARCH_RESULT_H

#include <string>
#include <vector>

#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_BEGIN

/**
 * @class WalkPlanLink
 * @brief Step 内一条 link 的关键属性
 */
class WalkPlanLink
{
public:
    std::string id;
    int idx = 0;
    int length = 0;
    int linkType = 0;
    int linkAttr = 0;
    int roadLevel = 0;
    int roadWidth = 0;
    int trafficLight = 0;
    int hasPanid = 0;
    int fcrossNumToTurn = 0;
    int fcrossDisToTurn = 0;
    int innerCrossLink = 0;
    int isBindTrafficLight = 0;
};

/**
 * @class WalkPlanPoi
 * @brief Step 沿途经过的 POI
 */
class WalkPlanPoi
{
public:
    std::string name;
    /** sint32[] 坐标序列 */
    std::vector<int> slocation;
    int side = 0;
    std::string heading;
    std::string pitch;
    std::string panoid;
    std::string uid;
    /** sint32[] 显示坐标 */
    std::vector<int> displayPt;
    std::string iconUrl;
    std::string facePictureUrl;
    std::string stdTag;
    int facePicLong = 0;
    int facePicWide = 0;
    int startAddDist = 0;
    int endAddDist = 0;
    int type = 0;
    int distToStepStart = 0;
};

/**
 * @class WalkPlanConnectedPoi
 * @brief Leg 之间的连接 POI（室内外衔接点等）
 */
class WalkPlanConnectedPoi
{
public:
    int type = 0;
    int typeDir = 0;
    std::string info;
    /** int32[] 坐标 */
    std::vector<int> location;
    std::string floor;
    std::string building;
};

/**
 * @class WalkPlanStep
 * @brief 单步导航数据
 */
class WalkPlanStep
{
public:
    /** sint32[] 几何点串 */
    std::vector<int> spath;
    std::string instructions;
    int type = 0;
    std::string name;
    int firstLinkEndIndex = 0;
    int turnType = 0;
    int walkType = 0;
    int light = 0;
    int circleRoad = 0;
    int roadWidth = 0;
    int distance = 0;
    int duration = 0;
    int direction = 0;
    int hasPanid = 0;
    int trafficType = 0;
    int stepStatus = 0;
    int guideType = 0;
    /** sint32[] step 起点坐标 */
    std::vector<int> startLocation;
    /** sint32[] step 终点坐标 */
    std::vector<int> endLocation;
    std::vector<int> trafficMarkLoc;
    std::vector<int> spathForNavi;
    std::vector<WalkPlanLink> links;
    std::vector<WalkPlanPoi> pois;
};

/**
 * @class WalkPlanLeg
 * @brief 一段腿（route 内一段）
 */
class WalkPlanLeg
{
public:
    /** sint32[] 起点坐标 */
    std::vector<int> startLocation;
    /** sint32[] 终点坐标 */
    std::vector<int> endLocation;
    std::string startAddress;
    std::string endAddress;
    int distance = 0;
    int duration = 0;
    int side = 0;
    int startDist = 0;
    int endDist = 0;
    int type = 0;
    bool hasLegLinked = false;
    int legLinkedPrev = 0;
    int legLinkedNext = 0;
    std::vector<WalkPlanStep> steps;
    std::vector<WalkPlanConnectedPoi> connectedPois;
};

/**
 * @class WalkPlanRouteTip
 */
class WalkPlanRouteTip
{
public:
    std::string content;
    std::string iconUrl;
    std::string link;
    std::string darkIconUrl;
    std::string materialType;
    int type = 0;
};

/**
 * @class WalkPlanRouteClimb
 */
class WalkPlanRouteClimb
{
public:
    int upDistance = 0;
    int downDistance = 0;
    int climbHeight = 0;
};

/**
 * @class WalkPlanRouteGuideInfo
 */
class WalkPlanRouteGuideInfo
{
public:
    int type = 0;
    std::string guideStr;
};

/**
 * @class WalkPlanRouteUgcInfo
 */
class WalkPlanRouteUgcInfo
{
public:
    int type = 0;
    std::string materialId;
};

/**
 * @class WalkPlanRoute
 * @brief 一条完整的步行路线
 */
class WalkPlanRoute
{
public:
    /** distance / duration 由 legs 累加得到 */
    int distance = 0;
    int duration = 0;

    bool hasClimb = false;
    WalkPlanRouteClimb climb;

    bool hasTip = false;
    WalkPlanRouteTip tip;

    std::string routeIdf;
    std::vector<WalkPlanRouteGuideInfo> guideInfos;
    std::vector<WalkPlanRouteUgcInfo> ugcInfos;
    std::vector<WalkPlanLeg> legs;
};

/**
 * @class WalkPlanLocation
 * @brief Option 中起终点位置数据
 */
class WalkPlanLocation
{
public:
    std::string pt;
    std::string wd;
    std::string uid;
    /** sint32[] 编码坐标 */
    std::vector<int> spt;
    std::string floor;
    std::string building;
    std::string buildingName;
    std::string floorInfo;
    bool hasBusStop = false;
    bool busStop = false;
    int indoorLocTech = 0;
    int rtBus = 0;
};

/**
 * @class WalkPlanCity
 */
class WalkPlanCity
{
public:
    int code = 0;
    std::string cname;
};

/**
 * @class WalkPlanOption
 */
class WalkPlanOption
{
public:
    int total = 0;
    std::string exptime;
    int sy = 0;
    bool hasStart = false;
    WalkPlanLocation start;
    std::vector<WalkPlanLocation> end;
    int avoidJam = 0;
    bool hasStartCity = false;
    WalkPlanCity startCity;
    std::vector<WalkPlanCity> endCity;
    int disSy = 0;
    std::string reqTm;
    int spathType = 0;
    std::string sessionId;
};

/**
 * @class WalkPlanTaxiPriceDetail
 */
class WalkPlanTaxiPriceDetail
{
public:
    std::string kmPrice;
    std::string startPrice;
    std::string totalPrice;
    std::string desc;
};

/**
 * @class WalkPlanTaxiInfo
 */
class WalkPlanTaxiInfo
{
public:
    std::string distance;
    std::string duration;
    std::string remark;
    std::vector<WalkPlanTaxiPriceDetail> details;
};

/**
 * @class WalkPlanExtRoute
 * @brief 顶层 ext_routes 列表项
 */
class WalkPlanExtRoute
{
public:
    std::string tabType;
    std::string extData;
    int idx = 0;
};

/**
 * @class WalkPlanSearchResult
 * @brief 步行路线规划 (qt=walkplan) 检索结果
 *
 * 服务返回的数据可能为 JSON 或 PB 二进制（取决于 rp_format）。
 * - rp_format = "json"：透传 rawJson；
 * - rp_format = "pb"：rawPb 持有二进制 buffer，其余字段为已解析数据。
 */
class WalkPlanSearchResult
{
public:
    WalkPlanSearchResult();
    ~WalkPlanSearchResult();

    /** @brief WalkPlan Result */
    int resultType = 0;
    int resultError = 0;

    /** @brief WalkPlan.current_city.code */
    int currentCityCode = 0;
    bool hasCurrentCity = false;

    int yawStatus = 0;
    bool hasYawStatus = false;

    int vehicle = 0;
    bool hasVehicle = false;

    /** @brief WalkPlan.session.cache_id */
    std::string sessionCacheId;

    bool hasOption = false;
    WalkPlanOption option;

    bool hasTaxi = false;
    WalkPlanTaxiInfo taxi;

    std::vector<WalkPlanExtRoute> extRoutes;

    /** @brief 解析得到的所有步行路线 */
    std::vector<WalkPlanRoute> routes;
};

/**
 * @class GuideBookListSearchResult
 * @brief 路书列表 检索结果
 *
 * 服务返回的 JSON 透传给业务层（通过回调的 json 参数），此处仅持有原始字符串以备扩展。
 */
class GuideBookListSearchResult
{
public:
    GuideBookListSearchResult();
    ~GuideBookListSearchResult();
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* GUIDEBOOK_SEARCH_RESULT_H */
