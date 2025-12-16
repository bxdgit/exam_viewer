#pragma once

#include <string>
#include <vector>

struct PatientInfo {
    std::string name;
    std::string gender;
    std::string age;
    std::string examDate;
    std::string examTime;
    std::string doctor;
    std::string equipment;
};

struct MediaItem {
    std::string path;
    std::string name;
    std::string size;
    std::string format;
};

struct CaseStatistics {
    int imageCount;
    int videoCount;
    bool hasReport;
};

struct CaseInfo {
    std::string id;
    std::string title;
    std::string date;
    PatientInfo patientInfo;
    std::vector<MediaItem> images;
    std::vector<MediaItem> videos;
    std::string reportFile;
    CaseStatistics statistics;
};