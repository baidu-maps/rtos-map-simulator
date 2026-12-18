#include "mecp_runtime.h"

#include <cstdio>
#include <cstring>

#if ENABLE_MAPSDK && defined(ENABLE_MECP)
#include "mecp/include/rtos_mecp.h"
#include "mecp/include/rtos_mecp_types.h"
#endif

#if ENABLE_MAPSDK
#include "freertos_app.h"
#endif

namespace {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
void OnRequestDataCb(int error_code, MecpOfflineDataModel* models, int count, void* user_data) {
    MecpRuntime* rt = static_cast<MecpRuntime*>(user_data);
    if (!rt) return;

    std::string log;
    if (error_code == MECP_LOCAL_DATA_EXIST) {
        log = "[request_data] local data exists";
    } else if (error_code == MECP_OK) {
        log = "[request_data] ok, count=" + std::to_string(count);
    } else {
        log = "[request_data] error=" + std::to_string(error_code);
    }
    (void)models;

    EnqueueMainThreadMapWork([rt, log]() {
        rt->AppendLog(log);
        rt->QueryData();
        (void)PostMapRenderEvent();
    });
}

void OnQueryDataCb(int error_code, MecpOfflineDataModel* models, int count, void* user_data) {
    MecpRuntime* rt = static_cast<MecpRuntime*>(user_data);
    if (!rt) return;

    std::vector<MecpOfflineItem> items;
    for (int i = 0; i < count; ++i) {
        MecpOfflineItem item;
        item.hashcode = models[i].hashcode;
        item.city_name = models[i].city_name;
        item.city_code = models[i].city_code;
        item.lat = models[i].lat;
        item.lng = models[i].lng;
        item.radius = models[i].radius;
        item.place_type = static_cast<int>(models[i].place_type);
        item.download_time = models[i].download_time;
        item.data_size_mb = models[i].data_size_kb / 1024.0f;
        items.push_back(item);
    }
    const int ec = error_code;

    EnqueueMainThreadMapWork([rt, ec, items]() {
        std::string log;
        if (ec == MECP_OK) {
            log = "[query] ok, datasets=" + std::to_string(items.size());
        } else {
            log = "[query] error=" + std::to_string(ec);
        }
        rt->AppendLog(log);
        rt->OnDatasetsUpdated(items);
        (void)PostMapRenderEvent();
    });
}

void OnDeleteCb(int error_code, void* user_data) {
    MecpRuntime* rt = static_cast<MecpRuntime*>(user_data);
    if (!rt) return;
    const int ec = error_code;
    EnqueueMainThreadMapWork([rt, ec]() {
        std::string log = (ec == MECP_OK) ? "[delete] ok" : "[delete] error=" + std::to_string(ec);
        rt->AppendLog(log);
        rt->QueryData();
        (void)PostMapRenderEvent();
    });
}

void OnPickupAoiCb(MecpPickupAoiResponse* response, void* user_data) {
    MecpRuntime* rt = static_cast<MecpRuntime*>(user_data);
    if (!rt || !response) return;

    MecpRuntimeSnapshot::PickupResult res;
    res.error_code = response->error_code;
    res.aoi_count = response->aoi_count;
    for (int i = 0; i < response->aoi_count; ++i) {
        res.uids.push_back(response->aois[i].uid);
        res.names.push_back(response->aois[i].name);
    }
    std::string log = "[pickup] error_code=" + std::to_string(res.error_code) +
                      " aoi_count=" + std::to_string(res.aoi_count);
    if (!res.uids.empty()) {
        log += " first_uid=" + res.uids[0];
    }
    rt->AppendLog(log);
    rt->OnPickupResult(res);
    (void)PostMapRenderEvent();
}

void OnRecognizeCb(MecpRecognizeResponse* responses, int response_count, void* user_data) {
    MecpRuntime* rt = static_cast<MecpRuntime*>(user_data);
    if (!rt || !responses) return;

    std::vector<MecpRecognizeResultEntry> entries;
    for (int i = 0; i < response_count; ++i) {
        MecpRecognizeResultEntry entry;
        entry.index = responses[i].index;
        entry.place_type = static_cast<int>(responses[i].place_type);
        entry.error_code = responses[i].error_code;
        for (int j = 0; j < responses[i].result_count; ++j) {
            MecpRecognizeItem item;
            item.uid = responses[i].results[j].uid;
            item.name = responses[i].results[j].name;
            item.place_type = static_cast<int>(responses[i].results[j].place_type);
            item.is_in_aoi_area = responses[i].results[j].is_in_aoi_area != 0;
            item.distance_to_poi = responses[i].results[j].distance_to_poi;
            item.distance_near = responses[i].results[j].distance_near;
            entry.results.push_back(item);
        }
        entries.push_back(entry);
    }
    // mecp_recognize is sync, callback fires in calling thread (main)
    rt->OnRecognizeResult(entries);
}
#endif
} // namespace

void MecpRuntime::EnterDemo() {
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_ = MecpRuntimeSnapshot{};
    snapshot_.status_text = "mecp demo ready";
}

void MecpRuntime::Init() {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    const int ret = mecp_init();
    std::lock_guard<std::mutex> lk(mu_);
    if (ret == MECP_OK) {
        snapshot_.initialized = true;
        snapshot_.status_text = "mecp init ok";
        AppendLogLocked("[init] ok");
    } else {
        snapshot_.status_text = "mecp init failed: " + std::to_string(ret);
        AppendLogLocked("[init] failed code=" + std::to_string(ret));
    }
#else
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.status_text = "ENABLE_MECP not set";
    AppendLogLocked("[init] ENABLE_MECP not set");
#endif
}

void MecpRuntime::Uninit() {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    mecp_uninit();
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.initialized = false;
    snapshot_.local_datasets.clear();
    snapshot_.recognize_results.clear();
    snapshot_.status_text = "mecp uninit";
    AppendLogLocked("[uninit] done");
#else
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[uninit] ENABLE_MECP not set");
#endif
}

void MecpRuntime::UpdateConfig(bool encrypt_enable, const std::string& custom_key) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    if (custom_key.size() == 32) {
        mecp_set_request_key(reinterpret_cast<const uint8_t*>(custom_key.c_str()));
        std::lock_guard<std::mutex> lk(mu_);
        AppendLogLocked("[update_config] custom key set");
    }
    const int ret = mecp_update_config(encrypt_enable ? 1 : 0);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[update_config] encrypt=" + std::to_string(encrypt_enable) +
                    " ret=" + std::to_string(ret));
#else
    (void)encrypt_enable; (void)custom_key;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[update_config] ENABLE_MECP not set");
#endif
}

void MecpRuntime::RequestData(double lat, double lng, int coord_type, int place_type) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    MecpLocation loc{lat, lng, static_cast<MecpCoordType>(coord_type)};
    const int ret = mecp_request_data(loc,
                                      static_cast<MecpPlaceType>(place_type),
                                      OnRequestDataCb,
                                      this);
    std::lock_guard<std::mutex> lk(mu_);
    std::string log = "[request_data] ret=" + std::to_string(ret) +
                      " lat=" + std::to_string(lat) + " lng=" + std::to_string(lng) +
                      " type=" + std::to_string(place_type);
    snapshot_.status_text = "downloading data...";
    AppendLogLocked(log);
#else
    (void)lat; (void)lng; (void)coord_type; (void)place_type;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[request_data] ENABLE_MECP not set");
#endif
}

void MecpRuntime::QueryData() {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    const int ret = mecp_query_data(OnQueryDataCb, this);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[query] submitted ret=" + std::to_string(ret));
#else
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[query] ENABLE_MECP not set");
#endif
}

void MecpRuntime::DeleteSelected() {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    std::unique_lock<std::mutex> lk(mu_);
    const int idx = snapshot_.selected_dataset_index;
    if (idx < 0 || idx >= static_cast<int>(snapshot_.local_datasets.size())) {
        AppendLogLocked("[delete] no dataset selected");
        return;
    }
    const auto& src = snapshot_.local_datasets[static_cast<size_t>(idx)];
    MecpOfflineDataModel model{};
    std::strncpy(model.hashcode, src.hashcode.c_str(), sizeof(model.hashcode) - 1);
    std::strncpy(model.city_name, src.city_name.c_str(), sizeof(model.city_name) - 1);
    model.city_code = src.city_code;
    model.lat = src.lat;
    model.lng = src.lng;
    model.radius = src.radius;
    model.place_type = static_cast<MecpPlaceType>(src.place_type);
    lk.unlock();

    const int ret = mecp_delete_data(&model, OnDeleteCb, this);
    lk.lock();
    AppendLogLocked("[delete] submitted ret=" + std::to_string(ret));
#else
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[delete] ENABLE_MECP not set");
#endif
}

void MecpRuntime::Recognize(double lat, double lng, int coord_type, int place_type,
                             int restrict_recognize_radius, int restrict_poi_radius) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    MecpLocation loc{lat, lng, static_cast<MecpCoordType>(coord_type)};
    MecpPlaceRequest req{};
    req.index = 0;
    req.place_type = static_cast<MecpPlaceType>(place_type);
    req.restrict_recognize_radius = restrict_recognize_radius;
    req.restrict_poi_radius = restrict_poi_radius;
    req.city_code = 0;

    const int ret = mecp_recognize(loc, &req, 1, OnRecognizeCb, this);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[recognize] called ret=" + std::to_string(ret));
#else
    (void)lat; (void)lng; (void)coord_type; (void)place_type;
    (void)restrict_recognize_radius; (void)restrict_poi_radius;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[recognize] ENABLE_MECP not set");
#endif
}

void MecpRuntime::SelectDataset(int index) {
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.selected_dataset_index = index;
}

MecpRuntimeSnapshot MecpRuntime::Snapshot() const {
    std::lock_guard<std::mutex> lk(mu_);
    return snapshot_;
}

void MecpRuntime::AppendLog(const std::string& line) {
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked(line);
}

void MecpRuntime::AppendLogLocked(const std::string& line) {
    snapshot_.log_lines.push_back(line);
    constexpr size_t kMaxLog = 80;
    if (snapshot_.log_lines.size() > kMaxLog) {
        snapshot_.log_lines.erase(snapshot_.log_lines.begin());
    }
}

void MecpRuntime::OnRecognizeResult(const std::vector<MecpRecognizeResultEntry>& entries) {
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.recognize_results = entries;
    std::string log = "[recognize] response_count=" + std::to_string(entries.size());
    if (!entries.empty() && !entries[0].results.empty()) {
        const auto& r = entries[0].results[0];
        log += " in_aoi=" + std::string(r.is_in_aoi_area ? "yes" : "no");
        if (!r.name.empty()) log += " name=" + r.name;
    }
    AppendLogLocked(log);
    snapshot_.status_text = log;
}

void MecpRuntime::OnDatasetsUpdated(const std::vector<MecpOfflineItem>& items) {
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.local_datasets = items;
    snapshot_.selected_dataset_index = -1;
}

void MecpRuntime::OnPickupResult(const MecpRuntimeSnapshot::PickupResult& result) {
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.last_pickup_result = result;
}

void MecpRuntime::PickupAoiList(double lat, double lng, int coord_type, int radius, int place_type) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    MecpLocation loc{lat, lng, static_cast<MecpCoordType>(coord_type)};
    const int ret = mecp_pickup_aoi_list(loc, radius,
                                          static_cast<MecpPlaceType>(place_type),
                                          OnPickupAoiCb, this);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[pickup_aoi_list] called ret=" + std::to_string(ret) +
                    " lat=" + std::to_string(lat) + " lng=" + std::to_string(lng) +
                    " radius=" + std::to_string(radius));
#else
    (void)lat; (void)lng; (void)coord_type; (void)radius; (void)place_type;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[pickup_aoi_list] ENABLE_MECP not set");
#endif
}

void MecpRuntime::PickupAoiByUid(const std::string& uid) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    const int ret = mecp_pickup_aoi_by_uid(uid.c_str(), OnPickupAoiCb, this);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[pickup_aoi_by_uid] called ret=" + std::to_string(ret) +
                    " uid=" + uid);
#else
    (void)uid;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[pickup_aoi_by_uid] ENABLE_MECP not set");
#endif
}

void MecpRuntime::RecognizeByAoiUid(double lat, double lng, int coord_type,
                                      const std::string& uid) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    MecpLocation loc{lat, lng, static_cast<MecpCoordType>(coord_type)};
    const int ret = mecp_recognize_by_aoi_uid(loc, uid.c_str(), OnRecognizeCb, this);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[recognize_by_aoi_uid] called ret=" + std::to_string(ret) +
                    " uid=" + uid);
#else
    (void)lat; (void)lng; (void)coord_type; (void)uid;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[recognize_by_aoi_uid] ENABLE_MECP not set");
#endif
}

void MecpRuntime::UpdateRequestRadius(int radius) {
#if ENABLE_MAPSDK && defined(ENABLE_MECP)
    const int ret = mecp_update_request_radius(radius);
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[update_request_radius] radius=" + std::to_string(radius) +
                    " ret=" + std::to_string(ret));
#else
    (void)radius;
    std::lock_guard<std::mutex> lk(mu_);
    AppendLogLocked("[update_request_radius] ENABLE_MECP not set");
#endif
}
