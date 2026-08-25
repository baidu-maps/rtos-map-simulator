#pragma once

#include <mutex>
#include <string>
#include <vector>

struct MecpOfflineItem {
    std::string hashcode;
    std::string city_name;
    int city_code{0};
    double lat{0.0};
    double lng{0.0};
    long radius{0};
    int place_type{0};
    int64_t download_time{0};
    float data_size_mb{0.0f};
};

struct MecpRecognizeItem {
    std::string uid;
    std::string name;
    int place_type{0};
    bool is_in_aoi_area{false};
    double distance_to_poi{0.0};
    double distance_near{0.0};
};

struct MecpRecognizeResultEntry {
    int index{0};
    int place_type{0};
    int error_code{0};
    std::vector<MecpRecognizeItem> results;
};

struct MecpRuntimeSnapshot {
    bool initialized{false};
    std::string status_text{"mecp idle"};
    std::vector<MecpOfflineItem> local_datasets;
    std::vector<MecpRecognizeResultEntry> recognize_results;
    // pickup aoi results (from PickupAoiList / PickupAoiByUid)
    struct PickupResult {
        int error_code{0};
        int aoi_count{0};
        std::vector<std::string> uids;
        std::vector<std::string> names;
    };
    PickupResult last_pickup_result;
    std::vector<std::string> log_lines;
    int selected_dataset_index{-1};
};

class MecpRuntime {
public:
    void EnterDemo();
    void Init();
    void Uninit();
    void UpdateConfig(bool encrypt_enable, const std::string& custom_key);
    void RequestData(double lat, double lng, int coord_type, int place_type);
    void UpdateRequestRadius(int radius);
    void QueryData();
    void DeleteSelected();
    void Recognize(double lat, double lng, int coord_type, int place_type,
                   int restrict_recognize_radius, int restrict_poi_radius);
    void SelectDataset(int index);
    void PickupAoiList(double lat, double lng, int coord_type, int radius, int place_type);
    void PickupAoiByUid(const std::string& uid);
    void RecognizeByAoiUid(double lat, double lng, int coord_type, const std::string& uid);
    MecpRuntimeSnapshot Snapshot() const;

    // called from static callbacks (main thread)
    void OnDatasetsUpdated(const std::vector<MecpOfflineItem>& items);
    void OnRecognizeResult(const std::vector<MecpRecognizeResultEntry>& entries);
    void OnPickupResult(const MecpRuntimeSnapshot::PickupResult& result);
    void AppendLog(const std::string& line);

private:
    void AppendLogLocked(const std::string& line);

    mutable std::mutex mu_;
    MecpRuntimeSnapshot snapshot_{};
};
