#ifndef _NETWORK_WEBSOCKET_H_
#define _NETWORK_WEBSOCKET_H_

#include <stddef.h>
#include <stdint.h>

/*
    WebSocket 平台接口（接入方实现，SDK 开启巡航长连接时必须提供）。
    约定：
    1. 四个回调全部投递到 SDK 主线程（调用 MapViewApi、执行绘制的线程），与 BNetwork_fetch 一致；
    2. 回调必须异步触发，不能在 Connect / Send / Close 的调用栈里同步回调；
    3. 一个 session 只 Connect 一次，SDK 重连时销毁旧 session 再新建；
    4. 每个 session 恰好一次终止回调（error_cb 或 closed_cb 二选一），之后不再有任何回调：
       握手完成前失败 error_cb(ERR_CONNECT / ERR_HANDSHAKE)；本端 Close 或收到对端 close 帧 closed_cb(close_code)；
       已连接后异常断开 error_cb(ERR_IO)；帧格式错误或消息超长 error_cb(ERR_PROTOCOL)；
    5. 平台负责帧重组和 ping/pong，message_cb 每次交付一条完整消息；data 只在回调期间有效；
    6. DestroySession 之后不再有任何回调（包括已排队未执行的）；config 在 Connect 返回后即可释放；
    7. 平台不做自动重连；
    8. 建议支持 wss://，支持时必须校验服务端证书；
    9. 允许在回调内调用 Close 和 DestroySession（SDK 重连或 Stop 时会这样做），平台不得在回调返回后再访问已销毁的 session；
    10. 平台须检测死链：已连接后长时间收不到任何数据（含 pong）时以 error_cb(ERR_IO) 结束，建议不超过 30 s。
*/

struct BNetwork_WebsocketConfig {
    const char* url;           // ws:// 或 wss://
    const char* header;        // 额外请求头，可为空，格式同 fetch（"Key: Value\r\n" 拼接）
    int connect_timeout;       // ms，覆盖 TCP 建连 + Upgrade 握手
};

/* 握手成功 */
typedef void (*onWebsocketOpened)(void* session, void* user_data);
/* 收到一条完整消息；is_binary=false 为文本帧 */
typedef void (*onWebsocketMessage)(void* session, void* user_data,
                                   const uint8_t* data, size_t size, bool is_binary);
/* 终止回调：出错，err_code 为 BNETWORK_WEBSOCKET_ERR_* */
typedef void (*onWebsocketError)(void* session, void* user_data, int err_code);
/* 终止回调：正常关闭，close_code 为 RFC 6455 关闭码（对端未给出时为 1005） */
typedef void (*onWebsocketClosed)(void* session, void* user_data, int close_code);

typedef struct BNetwork_WebsocketCallbacks {
    onWebsocketOpened  opened_cb;
    onWebsocketMessage message_cb;
    onWebsocketError   error_cb;
    onWebsocketClosed  closed_cb;
} BNetwork_WebsocketCallbacks;

// 接口返回值
#define BNETWORK_WEBSOCKET_OK      0
#define BNETWORK_WEBSOCKET_ERROR   -1

// error_cb 的错误码
#define BNETWORK_WEBSOCKET_ERR_CONNECT    1   // DNS/TCP 失败或超时
#define BNETWORK_WEBSOCKET_ERR_HANDSHAKE  2   // 非 101 或 Sec-WebSocket-Accept 校验失败
#define BNETWORK_WEBSOCKET_ERR_IO         3   // 读写失败、对端异常断开
#define BNETWORK_WEBSOCKET_ERR_PROTOCOL   4   // 帧格式错误、消息超长

/* 创建 session */
int BNetwork_websocketCreateSession(void** session);
/* 异步建连并握手；结果通过回调返回 */
int BNetwork_websocketConnect(void* session, BNetwork_WebsocketConfig* config,
                              BNetwork_WebsocketCallbacks callbacks, void* user_data);
/* 发送一条消息；未处于已连接状态时返回 BNETWORK_WEBSOCKET_ERROR */
int BNetwork_websocketSend(void* session, const uint8_t* data, size_t size, bool is_binary);
/* 发起关闭握手；完成后回调 closed_cb */
int BNetwork_websocketClose(void* session);
/* 销毁 session；之后不再有任何回调 */
int BNetwork_websocketDestroySession(void* session);

#endif // _NETWORK_WEBSOCKET_H_
