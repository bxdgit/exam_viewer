#include "patient_record.h"

#include <fstream>
#include <sstream>
#include <cstring>

#define FILE_PATIENT_RECORD "pr.bin"
const uint32_t PatientRecord::FILE_VERSION = 0x00000001;
PatientRecord::PatientRecord()
{
    id = -1;
    memset(patient_id, 0, sizeof(patient_id));
    memset(patient_name, 0, sizeof(patient_name));
    memset(patient_sex, 0, sizeof(patient_sex));
    exam_age =  0;
    memset(exam_date, 0, sizeof(exam_date));
    memset(procedureStep_desc, 0, sizeof(procedureStep_desc));
}
void PatientRecord::createPatientRecord(int id,const std::string &patient_id, const std::string &name, const std::string &gender,
    int age, const std::string &time, const std::string &procedure)
{
    this->id = id;
    strncpy(this->patient_id, patient_id.c_str(), sizeof(this->patient_id) - 1);
    strncpy(this->patient_name, name.c_str(), sizeof(this->patient_name) - 1);
    strncpy(this->patient_sex, gender.c_str(), sizeof(this->patient_sex) - 1);
    this->exam_age = age;
    strncpy(this->exam_date, time.c_str(), sizeof(this->exam_date) - 1);
    strncpy(this->procedureStep_desc, procedure.c_str(), sizeof(this->procedureStep_desc) - 1);
}

void PatientRecord::displayRecord()
{
    std::cout << "ID: " << patient_id << std::endl;
    std::cout << "Name: " << patient_name << std::endl;
    std::cout << "Age: " << exam_age << std::endl;
    std::cout << "Gender: " << patient_sex << std::endl;
    std::cout << "Time: " << exam_date << std::endl;
    std::cout << "Procedure: " << procedureStep_desc << std::endl;
}

void PatientRecord::encryptData(char *data, size_t size)
{
    const char key = 0x55;
    for (size_t i = 0; i < size; ++i)
    {
        data[i] ^= key;
    }
}

void PatientRecord::decryptData(char *data, size_t size)
{
    encryptData(data, size);
}

bool PatientRecord::writeToFile(const std::string &filePath)
{
    std::string fileName = std::string(filePath) + "/" + FILE_PATIENT_RECORD;
    std::ofstream outFile(fileName, std::ios::binary);
    if (!outFile)
    {
        return false;
    }
    // write 4 bytes version number
    outFile.write(reinterpret_cast<const char *>(&FILE_VERSION), sizeof(FILE_VERSION));

    // reserve 124 bytes of space.
    char reserved[124] = {0};
    outFile.write(reserved, sizeof(reserved));

    encryptData(reinterpret_cast<char *>(this), sizeof(PatientRecord));
    outFile.write(reinterpret_cast<char *>(this), sizeof(PatientRecord));
    outFile.close();
    return true;
}

bool PatientRecord::readFromFile(const std::string &filePath)
{
    std::string fileName = std::string(filePath) + "/" + FILE_PATIENT_RECORD;
    std::ifstream inFile(fileName, std::ios::binary);
    if (!inFile)
    {
        return false;
    }

    // read and verify the version number
    uint32_t fileVersion;
    inFile.read(reinterpret_cast<char *>(&fileVersion), sizeof(fileVersion));
    if (fileVersion != FILE_VERSION)
    {
        //LOG_ERROR(PADLogger, "file version mismatch! expected version:" << FILE_VERSION << "actual version number:" << fileVersion);
        inFile.close();
        return false;
    }

    // skip 124 bytes of reserved space
    inFile.seekg(124, std::ios::cur);

    inFile.read(reinterpret_cast<char *>(this), sizeof(PatientRecord));
    inFile.close();
    decryptData(reinterpret_cast<char *>(this), sizeof(PatientRecord));
    return true;
}

bool PatientRecord::fileExists(const std::string &filePath)
{
    std::string fileName = std::string(filePath) + "/"+ FILE_PATIENT_RECORD;
    std::ifstream file(fileName);
    return file.good();
}