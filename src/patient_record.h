#pragma once

#include <string>
#include <iostream>

class PatientRecord
{

public:
    PatientRecord();
    void createPatientRecord(int id,const std::string &patient_id, const std::string &name, const std::string &gender,
        int age, const std::string &time, const std::string &procedure);

    void displayRecord();
    bool writeToFile(const std::string &filePath);
    bool readFromFile(const std::string &filePath);
    static bool fileExists(const std::string &filePath);

private:
    void encryptData(char *data, size_t size);
    void decryptData(char *data, size_t size);

protected:
    int id;
    char patient_id[64];
    char patient_name[64];
    char patient_sex[64];
    int exam_age;
    char exam_date[64];
    char procedureStep_desc[64];
    static const uint32_t FILE_VERSION;
};