#pragma once
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* 坐标系类型（与 Android PlaceConst.CoordinateType 对应） */
typedef enum {
    MECP_COORD_WGS84   = 0,
    MECP_COORD_GCJ02   = 1,
    MECP_COORD_BD09LL  = 2,
} MecpCoordType;

/* POI/AOI 类型（对应 Android PlaceType，值与服务端一致） */
typedef enum {
    MECP_PLACE_TYPE_NONE             = 0,
    MECP_PLACE_TYPE_AIRPORT          = 1,
    MECP_PLACE_TYPE_TRAIN_STATION    = 2,
    MECP_PLACE_TYPE_SHOPMALL         = 3,
    MECP_PLACE_TYPE_SUBWAY_STATION   = 4,
    MECP_PLACE_TYPE_BUS_STATION      = 5,
    MECP_PLACE_TYPE_FILLING_STATION  = 6,
    MECP_PLACE_TYPE_SCHOOL           = 7,
    MECP_PLACE_TYPE_HOSPITAL         = 8,
    MECP_PLACE_TYPE_RESIDENTIAL_AREA = 9,
    MECP_PLACE_TYPE_SCENIC_AREA      = 10,
    MECP_PLACE_TYPE_PARK             = 11,
    MECP_PLACE_TYPE_FREEWAY_SERVICE  = 12,
    MECP_PLACE_TYPE_WATER            = 13,
} MecpPlaceType;

/* 坐标点 */
typedef struct {
    double lat;
    double lng;
    MecpCoordType coord_type;
} MecpLocation;

/* 识别请求（单条） */
typedef struct {
    int              index;
    MecpPlaceType    place_type;
    int              restrict_recognize_radius;
    int              restrict_poi_radius;
    int              city_code;  /* 0 = 不过滤；非 0 = 仅返回该城市码的数据集 */
} MecpPlaceRequest;

/* 单条识别结果 */
typedef struct {
    char     uid[128];
    char     name[256];
    MecpPlaceType place_type;
    int      is_in_aoi_area;
    double   distance_to_poi;
    double   distance_near;
    char     dataset_hashcode[64];
} MecpPlaceData;

/* 单次识别响应 */
#define MECP_MAX_RESULT_SIZE 20
typedef struct {
    int           error_code;
    int           index;
    MecpPlaceType place_type;
    int           result_count;
    MecpPlaceData results[MECP_MAX_RESULT_SIZE];
} MecpRecognizeResponse;

/* 离线数据集元数据 */
typedef struct {
    char   hashcode[64];
    float  data_size_kb;
    char   city_name[64];
    int    city_code;
    double lat;
    double lng;
    long   radius;
    MecpPlaceType place_type;
    int64_t download_time; /* 下载完成时的 Unix 时间戳（毫秒），0 表示未知 */
} MecpOfflineDataModel;

/* AOI 信息 */
typedef struct {
    char uid[128];
    char name[256];
    char polygon[4096];
} MecpAoiInfo;

#define MECP_MAX_AOI_LIST_SIZE 50
typedef struct {
    int         error_code;
    int         aoi_count;
    MecpAoiInfo aois[MECP_MAX_AOI_LIST_SIZE];
} MecpPickupAoiResponse;

/* 错误码。同步校验失败（权限/参数/未初始化）通过返回值告知，不触发回调；
 * 异步执行结果（网络/无数据/成功）通过回调 error_code 告知。 */
typedef enum {
    MECP_OK                 = 0,   /* 成功 */
    MECP_LOCAL_DATA_EXIST   = 1,   /* 本地已有匹配数据，跳过下载（仅 MecpRequestCallback） */
    MECP_ERR_INVALID_PARAM  = -1,  /* 参数非法（返回值） */
    MECP_ERR_NOT_INIT       = -2,  /* SDK 未初始化（返回值） */
    MECP_ERR_DB             = -3,  /* 数据库操作失败（返回值） */
    MECP_ERR_NET            = -4,  /* 网络请求失败或服务端返回异常（回调） */
    MECP_ERR_NO_DATA        = -5,  /* 服务端或本地无数据（回调） */
    MECP_ERR_NO_PERMISSION  = -6,  /* license 未授权或 token 为空（返回值） */
} MecpErrorCode;

/* 回调函数类型 */
typedef void (*MecpRequestCallback)(int error_code, MecpOfflineDataModel* models,
                                    int count, void* user_data);
typedef void (*MecpQueryCallback)(int error_code, MecpOfflineDataModel* models,
                                  int count, void* user_data);
typedef void (*MecpDeleteCallback)(int error_code, void* user_data);
typedef void (*MecpRecognizeCallback)(MecpRecognizeResponse* responses,
                                      int response_count, void* user_data);
typedef void (*MecpPickupAoiCallback)(MecpPickupAoiResponse* response, void* user_data);

#ifdef __cplusplus
}
#endif
