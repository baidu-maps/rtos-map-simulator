#include "fetch/network_fetch.h"

#include "freertos_app.h"

#include <curl/curl.h>

#include <cctype>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {

struct CurlSession {
    std::mutex mu;
    std::condition_variable cv;
    bool alive{true};
    int in_flight{0};
};

struct AsyncRequest {
    CurlSession* session{nullptr};
    BNetwork_FetchConfig* origin_config{nullptr};
    BNetwork_FetchConfig config{};
    std::string url_storage;
    std::string header_storage;
    std::string method_storage;
    std::vector<char> data_storage;
    BNetwork_FetchCallbacks callbacks{};
    void* user_data{nullptr};
};

struct CallbackContext {
    AsyncRequest* req{nullptr};
    CURL* curl{nullptr};
    std::vector<uint8_t>* body_buf{nullptr};
    std::string* header_buf{nullptr};
    long http_code{0};
    bool large_file_mode{false};
};

// MinGW/MSYS libcurl 使用 OpenSSL，需要 ca-bundle；MSVC+vcpkg 使用 Schannel，走系统证书库。
#if defined(_WIN32) && defined(__MINGW32__)
bool WindowsPathExists(const std::string& path) {
    DWORD attr = GetFileAttributesA(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

std::string GetWindowsCaBundlePath() {
    char modulePath[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return {};
    }
    std::string exePath(modulePath, len);
    size_t pos = exePath.find_last_of("\\/");
    if (pos == std::string::npos) {
        return {};
    }
    std::string exeDir = exePath.substr(0, pos);
    std::string caPath = exeDir + "\\certs\\ca-bundle.crt";
    if (!WindowsPathExists(caPath)) {
        return {};
    }
    return caPath;
}
#endif

#if defined(__APPLE__)
bool MacPathIsRegularFile(const std::string& path) {
    struct stat st {};
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

std::string GetMacCaBundlePath() {
    char path[PATH_MAX] = {0};
    uint32_t size = static_cast<uint32_t>(sizeof(path));
    if (_NSGetExecutablePath(path, &size) != 0) {
        return {};
    }
    char resolved[PATH_MAX] = {0};
    const char* exe = realpath(path, resolved);
    if (exe == nullptr) {
        exe = path;
    }
    std::string exePath(exe);
    size_t pos = exePath.find_last_of('/');
    if (pos == std::string::npos) {
        return {};
    }
    std::string caPath = exePath.substr(0, pos) + "/certs/ca-bundle.crt";
    if (!MacPathIsRegularFile(caPath)) {
        return {};
    }
    return caPath;
}
#endif

struct PendingResponse {
    BNetwork_FetchCallbacks callbacks{};
    void* session{nullptr};
    void* user_data{nullptr};
    BNetwork_FetchConfig* config{nullptr};
    uint8_t* header{nullptr};
    uint32_t header_size{0};
    uint8_t* data{nullptr};
    uint32_t data_size{0};
    int http_code{0};
    int op_code{BNETWORK_FETCH_ERROR};
    std::string fail_log;

    ~PendingResponse() {
        delete[] header;
        delete[] data;
    }
};

size_t WriteBodyCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    if (!userdata || !ptr) {
        return 0;
    }
    size_t bytes = size * nmemb;
    auto* ctx = static_cast<CallbackContext*>(userdata);
    if (!ctx->req || !ctx->req->config.url) {
        return 0;
    }

    if (!ctx->large_file_mode) {
        if (!ctx->body_buf) {
            return 0;
        }
        ctx->body_buf->insert(ctx->body_buf->end(),
                              reinterpret_cast<uint8_t*>(ptr),
                              reinterpret_cast<uint8_t*>(ptr) + bytes);
        return bytes;
    }

    if (ctx->curl) {
        curl_easy_getinfo(ctx->curl, CURLINFO_RESPONSE_CODE, &ctx->http_code);
    }
    if (ctx->http_code < 200 || ctx->http_code >= 300) {
        return bytes;
    }

    if (ctx->req->callbacks.succeeded_cb) {
        BNetwork_FetchResponse chunk_resp{};
        chunk_resp.http_code = static_cast<int>(ctx->http_code);
        if (ctx->header_buf && !ctx->header_buf->empty()) {
            chunk_resp.header_size = ctx->header_buf->size();
            chunk_resp.header = new uint8_t[chunk_resp.header_size];
            std::memcpy(chunk_resp.header, ctx->header_buf->data(), chunk_resp.header_size);
        }
        chunk_resp.data_size = bytes;
        chunk_resp.data = new uint8_t[bytes];
        std::memcpy(chunk_resp.data, ptr, bytes);
        chunk_resp.user_data = ctx->req->user_data;
        chunk_resp.config = ctx->req->origin_config;
        ctx->req->callbacks.succeeded_cb(ctx->req->session, &chunk_resp);
        delete[] chunk_resp.header;
        delete[] chunk_resp.data;
    }
    return bytes;
}

size_t WriteHeaderCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    if (!userdata) {
        return 0;
    }
    size_t bytes = size * nmemb;
    auto* header = static_cast<std::string*>(userdata);
    header->append(ptr, bytes);
    return bytes;
}

void ParseJsonLikeHeaders(const char* raw, curl_slist** out_list) {
    if (!raw || !out_list) {
        return;
    }
    std::string s(raw);
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && s[i] != '"') {
            ++i;
        }
        if (i >= s.size()) {
            break;
        }
        size_t k1 = ++i;
        while (i < s.size() && s[i] != '"') {
            ++i;
        }
        if (i >= s.size()) {
            break;
        }
        std::string key = s.substr(k1, i - k1);
        ++i;
        while (i < s.size() && s[i] != ':') {
            ++i;
        }
        if (i >= s.size()) {
            break;
        }
        ++i;
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) {
            ++i;
        }
        std::string value;
        if (i < s.size() && s[i] == '"') {
            size_t v1 = ++i;
            while (i < s.size() && s[i] != '"') {
                ++i;
            }
            value = s.substr(v1, i - v1);
            if (i < s.size()) {
                ++i;
            }
        } else {
            size_t v1 = i;
            while (i < s.size() && s[i] != ',' && s[i] != '}') {
                ++i;
            }
            value = s.substr(v1, i - v1);
        }
        if (!key.empty() && !value.empty()) {
            std::string line = key + ": " + value;
            *out_list = curl_slist_append(*out_list, line.c_str());
        }
    }
}

static bool IsHeaderJsonEmptyObject(const char* raw) {
    if (!raw) {
        return true;
    }
    std::string s(raw);
    size_t begin = 0;
    while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin]))) {
        ++begin;
    }
    size_t end = s.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    if (begin >= end) {
        return true;
    }
    std::string trimmed = s.substr(begin, end - begin);
    return trimmed == "{}";
}

static void FinalizeRequest(AsyncRequest* req) {
    if (!req || !req->session) {
        delete req;
        return;
    }
    {
        std::lock_guard<std::mutex> lock(req->session->mu);
        req->session->in_flight--;
    }
    req->session->cv.notify_all();
    delete req;
}

static void RunFetchAsync(AsyncRequest* req) {
    if (!req) {
        return;
    }

    BNetwork_FetchResponse response{};
    response.http_code = 0;
    response.header = nullptr;
    response.header_size = 0;
    response.data = nullptr;
    response.data_size = 0;
    response.user_data = req->user_data;
    response.config = req->origin_config;

    std::vector<uint8_t> body_buf;
    std::string header_buf;
    CURL* curl = curl_easy_init();
    curl_slist* header_list = nullptr;
    int op_code = BNETWORK_FETCH_ERROR;
    CallbackContext cb_ctx{};
    cb_ctx.req = req;
    cb_ctx.curl = curl;
    cb_ctx.body_buf = &body_buf;
    cb_ctx.header_buf = &header_buf;
    cb_ctx.large_file_mode = req->config.is_large_file;

    if (!curl) {
        auto pending = std::make_shared<PendingResponse>();
        pending->callbacks = req->callbacks;
        pending->session   = req->session;
        pending->user_data = req->user_data;
        pending->config    = req->origin_config;
        pending->fail_log  = "[mapsdk_network_stub] curl_easy_init() failed";
        EnqueueMainThreadMapWork([pending]() {
            BNetwork_FetchResponse resp{};
            resp.user_data = pending->user_data;
            resp.config    = pending->config;
            std::fprintf(stderr, "%s\n", pending->fail_log.c_str());
            if (pending->callbacks.failed_cb) {
                pending->callbacks.failed_cb(pending->session, BNETWORK_FETCH_ERROR, &resp);
            }
            if (pending->callbacks.completed_cb) {
                pending->callbacks.completed_cb(pending->session, BNETWORK_FETCH_ERROR, &resp);
            }
        });
        FinalizeRequest(req);
        return;
    }

    CURLcode setopt_res = CURLE_OK;
    auto check_setopt = [&](CURLoption option, auto value, const char* name) -> bool {
        CURLcode code = curl_easy_setopt(curl, option, value);
        if (code != CURLE_OK) {
            std::fprintf(stderr,
                         "[mapsdk_network_stub] curl_easy_setopt failed: opt=%s code=%d msg=%s url=%s\n",
                         name,
                         static_cast<int>(code),
                         curl_easy_strerror(code),
                         req->config.url ? req->config.url : "(null)");
            setopt_res = code;
            return false;
        }
        return true;
    };
    bool setopt_ok = true;
    setopt_ok = setopt_ok && check_setopt(CURLOPT_URL, req->config.url, "CURLOPT_URL");
    setopt_ok = setopt_ok && check_setopt(CURLOPT_FOLLOWLOCATION, 1L, "CURLOPT_FOLLOWLOCATION");
    setopt_ok = setopt_ok && check_setopt(CURLOPT_WRITEFUNCTION, WriteBodyCallback, "CURLOPT_WRITEFUNCTION");
    setopt_ok = setopt_ok && check_setopt(CURLOPT_WRITEDATA, &cb_ctx, "CURLOPT_WRITEDATA");
    setopt_ok = setopt_ok && check_setopt(CURLOPT_HEADERFUNCTION, WriteHeaderCallback, "CURLOPT_HEADERFUNCTION");
    setopt_ok = setopt_ok && check_setopt(CURLOPT_HEADERDATA, &header_buf, "CURLOPT_HEADERDATA");

    long timeout_sec = req->config.timeout > 0 ? req->config.timeout : 10;
    if (setopt_ok) {
        if (req->config.is_large_file) {
            // 大文件下载不使用短总超时，避免在分片传输中被固定时长中断。
            setopt_ok = setopt_ok && check_setopt(CURLOPT_CONNECTTIMEOUT, 15L, "CURLOPT_CONNECTTIMEOUT");
            setopt_ok = setopt_ok && check_setopt(CURLOPT_TIMEOUT, 0L, "CURLOPT_TIMEOUT");
        } else {
            setopt_ok = setopt_ok && check_setopt(CURLOPT_TIMEOUT, timeout_sec, "CURLOPT_TIMEOUT");
            setopt_ok = setopt_ok && check_setopt(CURLOPT_CONNECTTIMEOUT, timeout_sec, "CURLOPT_CONNECTTIMEOUT");
        }
    }

    if (setopt_ok && req->config.header && std::strlen(req->config.header) > 0 && !IsHeaderJsonEmptyObject(req->config.header)) {
        ParseJsonLikeHeaders(req->config.header, &header_list);
        if (header_list) {
            setopt_ok = setopt_ok && check_setopt(CURLOPT_HTTPHEADER, header_list, "CURLOPT_HTTPHEADER");
        }
    }

#if defined(__APPLE__)
    std::string mac_ca_bundle = GetMacCaBundlePath();
    if (setopt_ok && !mac_ca_bundle.empty()) {
        setopt_ok = setopt_ok && check_setopt(CURLOPT_CAINFO, mac_ca_bundle.c_str(), "CURLOPT_CAINFO");
    }
#elif defined(_WIN32) && defined(__MINGW32__)
    std::string win_ca_bundle = GetWindowsCaBundlePath();
    if (setopt_ok && !win_ca_bundle.empty()) {
        setopt_ok = setopt_ok && check_setopt(CURLOPT_CAINFO, win_ca_bundle.c_str(), "CURLOPT_CAINFO");
    }
#endif

    std::string method = req->config.method ? req->config.method : "GET";
    if (setopt_ok) {
        if (method == "POST") {
            setopt_ok = setopt_ok && check_setopt(CURLOPT_POST, 1L, "CURLOPT_POST");
            if (setopt_ok && req->config.data && req->config.data_size > 0) {
                setopt_ok = setopt_ok && check_setopt(CURLOPT_POSTFIELDS, req->config.data, "CURLOPT_POSTFIELDS");
                setopt_ok = setopt_ok && check_setopt(CURLOPT_POSTFIELDSIZE, static_cast<long>(req->config.data_size), "CURLOPT_POSTFIELDSIZE");
            }
        } else if (method != "GET") {
            setopt_ok = setopt_ok && check_setopt(CURLOPT_CUSTOMREQUEST, method.c_str(), "CURLOPT_CUSTOMREQUEST");
            if (setopt_ok && req->config.data && req->config.data_size > 0) {
                setopt_ok = setopt_ok && check_setopt(CURLOPT_POSTFIELDS, req->config.data, "CURLOPT_POSTFIELDS");
                setopt_ok = setopt_ok && check_setopt(CURLOPT_POSTFIELDSIZE, static_cast<long>(req->config.data_size), "CURLOPT_POSTFIELDSIZE");
            }
        } else {
            setopt_ok = setopt_ok && check_setopt(CURLOPT_HTTPGET, 1L, "CURLOPT_HTTPGET");
        }
    }

    CURLcode res = setopt_res == CURLE_OK ? curl_easy_perform(curl) : setopt_res;
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    cb_ctx.http_code = http_code;
    response.http_code = static_cast<int>(http_code);

    if (!header_buf.empty()) {
        response.header_size = header_buf.size();
        response.header = new uint8_t[response.header_size];
        std::memcpy(response.header, header_buf.data(), response.header_size);
    }
    if (!body_buf.empty()) {
        response.data_size = body_buf.size();
        response.data = new uint8_t[response.data_size];
        std::memcpy(response.data, body_buf.data(), response.data_size);
    }

    bool http_ok = (http_code >= 200 && http_code < 300);
    if (res == CURLE_OK && http_ok) {
        op_code = BNETWORK_FETCH_OK;
    } else {
        op_code = BNETWORK_FETCH_ERROR;
        // 非大文件：success/failed 统一在主线程回调，避免 worker 与主线程双触发 SDK。
        if (req->config.is_large_file) {
            std::fprintf(stderr,
                         "[mapsdk_network_stub] curl failed: code=%d msg=%s http_code=%ld url=%s is_large_file=%d\n",
                         static_cast<int>(res),
                         curl_easy_strerror(res),
                         http_code,
                         req->config.url ? req->config.url : "(null)",
                         req->config.is_large_file ? 1 : 0);
            if (req->callbacks.failed_cb) {
                req->callbacks.failed_cb(req->session, BNETWORK_FETCH_ERROR, &response);
            }
        }
    }

    if (header_list) {
        curl_slist_free_all(header_list);
    }
    curl_easy_cleanup(curl);

    if (!req->config.is_large_file) {
        // 非大文件：把所有 SDK 回调 post 到主线程串行执行，
        // 消除多 HTTP 线程并发修改 SDK 内部状态（req->blocks 等）的数据竞争。
        auto pending = std::make_shared<PendingResponse>();
        pending->callbacks   = req->callbacks;
        pending->session     = req->session;
        pending->user_data   = req->user_data;
        pending->config      = req->origin_config;
        pending->http_code   = static_cast<int>(http_code);
        pending->op_code     = op_code;
        // 转移 header/data 所有权，worker 线程结束后不再访问
        pending->header      = response.header;
        pending->header_size = response.header_size;
        pending->data        = response.data;
        pending->data_size   = response.data_size;
        response.header = nullptr;
        response.data   = nullptr;
        if (op_code != BNETWORK_FETCH_OK) {
            pending->fail_log =
                std::string("[mapsdk_network_stub] curl failed: code=")
                + std::to_string(static_cast<int>(res)) + " msg=" + curl_easy_strerror(res)
                + " http_code=" + std::to_string(http_code)
                + " url=" + (req->config.url ? req->config.url : "(null)");
        }
        EnqueueMainThreadMapWork([pending]() {
            BNetwork_FetchResponse resp{};
            resp.http_code   = pending->http_code;
            resp.header      = pending->header;
            resp.header_size = pending->header_size;
            resp.data        = pending->data;
            resp.data_size   = pending->data_size;
            resp.user_data   = pending->user_data;
            resp.config      = pending->config;
            if (pending->op_code == BNETWORK_FETCH_OK) {
                if (pending->callbacks.succeeded_cb) {
                    pending->callbacks.succeeded_cb(pending->session, &resp);
                }
            } else {
                if (!pending->fail_log.empty()) {
                    std::fprintf(stderr, "%s\n", pending->fail_log.c_str());
                }
                if (pending->callbacks.failed_cb) {
                    pending->callbacks.failed_cb(pending->session, BNETWORK_FETCH_ERROR, &resp);
                }
            }
            if (pending->callbacks.completed_cb) {
                pending->callbacks.completed_cb(pending->session, pending->op_code, &resp);
            }
            // resp.config / resp.user_data(ctx) 由 completed_cb 内部负责释放
            // resp.header / resp.data 由 ~PendingResponse() 统一释放，此处置空防 double-free
            resp.header = nullptr;
            resp.data   = nullptr;
        });
        // FinalizeRequest 在 worker 线程执行：仅递减 in_flight，不访问 SDK 对象
        FinalizeRequest(req);
    } else {
        // 大文件下载：succeeded_cb 已在 WriteBodyCallback 中逐块回调，此处只处理失败和完成
        if (res != CURLE_OK || !http_ok) {
            std::fprintf(stderr,
                         "[mapsdk_network_stub] curl large-file failed: code=%d msg=%s http_code=%ld url=%s\n",
                         static_cast<int>(res), curl_easy_strerror(res), http_code,
                         req->config.url ? req->config.url : "(null)");
            if (req->callbacks.failed_cb) {
                req->callbacks.failed_cb(req->session, BNETWORK_FETCH_ERROR, &response);
            }
        }
        if (req->callbacks.completed_cb) {
            req->callbacks.completed_cb(req->session, op_code, &response);
        }
        delete[] response.header;
        delete[] response.data;
        FinalizeRequest(req);
    }
}

}  // namespace

int BNetwork_fetchCreateSession(void** session) {
    if (!session) {
        return BNETWORK_FETCH_ERROR;
    }
    static std::once_flag curl_once;
    std::call_once(curl_once, []() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    });
    auto* s = new CurlSession();
    s->alive = 1;
    *session = s;
    return BNETWORK_FETCH_OK;
}

int BNetwork_fetchDestroySession(void* session) {
    if (!session) {
        return BNETWORK_FETCH_ERROR;
    }
    auto* s = static_cast<CurlSession*>(session);
    {
        std::unique_lock<std::mutex> lock(s->mu);
        s->alive = false;
        s->cv.wait(lock, [s]() {
            return s->in_flight == 0;
        });
    }
    delete s;
    return BNETWORK_FETCH_OK;
}

int BNetwork_fetch(void* session, BNetwork_FetchConfig* config, BNetwork_FetchCallbacks callbacks, void* user_data) {
    if (!session || !config || !config->url) {
        return BNETWORK_FETCH_ERROR;
    }
    auto* s = static_cast<CurlSession*>(session);
    auto* req = new AsyncRequest();
    req->session = s;
    req->origin_config = config;
    req->callbacks = callbacks;
    req->user_data = user_data;

    req->url_storage = config->url;
    req->config.url = req->url_storage.c_str();

    if (config->header) {
        req->header_storage = config->header;
        req->config.header = req->header_storage.c_str();
    } else {
        req->config.header = nullptr;
    }

    if (config->method) {
        req->method_storage = config->method;
        req->config.method = req->method_storage.c_str();
    } else {
        req->config.method = nullptr;
    }

    req->config.timeout = config->timeout;
    req->config.data_size = config->data_size;
    req->config.is_large_file = config->is_large_file;
    if (config->data && config->data_size > 0) {
        req->data_storage.assign(config->data, config->data + config->data_size);
        req->config.data = req->data_storage.data();
    } else {
        req->config.data = nullptr;
    }

    {
        std::lock_guard<std::mutex> lock(s->mu);
        if (!s->alive) {
            delete req;
            return BNETWORK_FETCH_ERROR;
        }
        s->in_flight++;
    }

    std::thread worker(RunFetchAsync, req);
    worker.detach();
    return BNETWORK_FETCH_OK;
}
