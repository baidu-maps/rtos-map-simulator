#ifndef _NETWORK_FETCH_H_
#define _NETWORK_FETCH_H_

#include <stddef.h>
#include <stdint.h>

struct BNetwork_FetchConfig
{
    const char* url;
    const char* header;
    const char* method;
    const char* data;
    int timeout;
    size_t data_size;
    bool is_large_file;
};


typedef struct BNetwork_FetchResponse {
    int http_code = -1;
    uint8_t* header = nullptr;
    size_t header_size = 0;
    uint8_t* data = nullptr;
    size_t data_size = 0;
    void* user_data = nullptr;
    BNetwork_FetchConfig* config = nullptr;
    // 文件模式相关字段：is_file=true表示文件（瓦片需要rename），is_file=false表示数据流，file_path为文件路径
    bool is_file = false;              // 数据类型：true=文件，false=数据流
    const char* file_path = nullptr;    // 文件路径（当is_file为true时使用）
} BNetwork_FetchResponse;


/*
    ## 回调
    ### fetch请求结果
    #### 请求成功
    ##### 参数
    | 参数      | 类型                                  | 说明                                                     |
    | --------- | ------------------------------------ | -------------------------------------------------------- |
    | session   | void*                                | 此http请求创建的session指针                               |
    | response  | struct BNetwork_FetchResponse *    | fetch请求响应结果                                           |
    ##### 返回值
    无
*/
typedef void(* onFetchSucceeded)(void* session, BNetwork_FetchResponse *response);

/*
    #### 请求失败
    ##### 参数
    | 参数      | 类型                                  | 说明                                                     |
    | --------- | ------------------------------------ | -------------------------------------------------------- |
    | session   | void*                                | 此http请求创建的session指针                               |
    | errCode   | int                                  | fetch请求的错误代码                                       |
    | response  | struct BNetwork_FetchResponse *    | fetch请求响应结果                                           |
    ##### 返回值
    无
*/
typedef void(*onFetchFailed)(void* session, int errCode, BNetwork_FetchResponse *response);

/*
    #### 请求完成
    ##### 参数
    | 参数      | 类型                                  | 说明                                                     |
    | --------- | ------------------------------------ | -------------------------------------------------------- |
    | session   | void*                                | 此http请求创建的session指针                               |
    | opCode    | int                                  | fetch请求完成操作码                                       |
    | response  | struct BNetwork_FetchResponse *    | fetch请求响应结果                                           |
    ##### 返回值
    无
*/
typedef void(*onFetchCompleted)(void* session, int opCode, BNetwork_FetchResponse *response);

/*
### 请求结果监听 BNetwork_FetchCallbacks
包含http的请求结果回调的结构体，需设置“成功”、“失败”、“完成”三种回调。
*/
typedef struct BNetwork_FetchCallbacks {
    onFetchSucceeded succeeded_cb;  // Http请求成功
    onFetchFailed failed_cb;        // Http请求失败
    onFetchCompleted completed_cb;  // Http请求完成
} BNetwork_FetchCallbacks;

/* 实现sync */
// 异步请求的线程数据结构
typedef struct BNetwork_ThreadData {
    // pthread_t thread_id;
    // CURL* curl;
    BNetwork_FetchConfig* config;
    BNetwork_FetchCallbacks callbacks;
    void* user_data;
} BNetwork_ThreadData;

// Http请求相关操作成功
#define BNETWORK_FETCH_OK      0
// Http请求相关操作失败
#define BNETWORK_FETCH_ERROR   -1

/* 创建Http请求session */
int BNetwork_fetchCreateSession(void **session);

/* 销毁Http请求session */
int BNetwork_fetchDestroySession(void *session);

/*
#### 参数
| 参数(输出)  | 类型    | 说明                                       |
| ---------- | ------- | ------------------------------------------ |
| session    | void*  | 要销毁的Http请求的session指针                  |
#### 返回值
| 返回值  | 类型                    | 说明                                              |
| ------ | ----------------------- | ------------------------------------------------- |
| result | int                     | Http请求相关操作状态值。                           |
### 发起Http请求
*/
int BNetwork_fetch(void* session, BNetwork_FetchConfig *config, BNetwork_FetchCallbacks callbacks, void *user_data);

#endif // #ifndef _NETWORK_FETCH_H_
