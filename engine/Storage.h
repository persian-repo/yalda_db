#pragma once

#include <string>

class Storage
{
public:
    unsigned int insertInteger(int value);
    unsigned int insertBigInt(long long value);
    unsigned int insertDouble(double value);
    unsigned int insertString(std::string value);

    bool updateInteger(unsigned int id, int value);
    bool updateBigInt(unsigned int id, long long value);
    bool updateDouble(unsigned int id, double value);
    bool updateString(unsigned int id, std::string value);

    bool deleteRecord(unsigned int id);

    void readAll();
    std::string getAll();
private:
    unsigned int insertRecord(unsigned char type, const char* data, unsigned short length);

    bool updateRecord(unsigned int id, unsigned char type, const char* data, unsigned short length);
};