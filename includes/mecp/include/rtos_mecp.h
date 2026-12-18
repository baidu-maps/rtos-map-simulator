#pragma once
#include "rtos_mecp_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* SDK 生命周期 */
int  mecp_init(void);
void mecp_uninit(void);

/* 数据下载 */
int mecp_request_data(MecpLocation location, MecpPlaceType type,
                      MecpRequestCallback cb, void* user_data);

/* 设置 WATER 类型的下载半径（米）；0 = 恢复 SDK 默认值（1000m）。
   须在 mecp_request_data 之前调用，仅对 MECP_PLACE_TYPE_WATER 有效。 */
int mecp_update_request_radius(int radius);

/* 本地数据管理 */
int mecp_query_data(MecpQueryCallback cb, void* user_data);
int mecp_delete_data(const MecpOfflineDataModel* model, MecpDeleteCallback cb, void* user_data);

/* 识别接口 */
int mecp_recognize(MecpLocation location,
                   const MecpPlaceRequest* requests, int request_count,
                   MecpRecognizeCallback cb, void* user_data);

int mecp_recognize_by_aoi_uid(MecpLocation location, const char* uid,
                               MecpRecognizeCallback cb, void* user_data);

/* AOI 提取 */
int mecp_pickup_aoi_list(MecpLocation location, int radius,
                          MecpPlaceType aoi_type,
                          MecpPickupAoiCallback cb, void* user_data);

int mecp_pickup_aoi_by_uid(const char* uid, MecpPickupAoiCallback cb, void* user_data);

/* 鉴权/加密配置 */
void mecp_set_request_key(const uint8_t* key32);    // 覆盖 SDK 内置的 32 字节 AES-256 密钥；通常不需要调用
int  mecp_update_config(int request_encrypt_enable); // 1=开启 location 加密，0=关闭

#ifdef __cplusplus
}
#endif
