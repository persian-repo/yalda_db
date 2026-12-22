#include <iostream>
#include <fstream>
#include <cstring>
#include <sstream>

#include "Storage.h"

using namespace std;

const int PAGE_SIZE = 4096;
const int SLOT_SIZE = 256;
const int SLOTS_PER_PAGE = 16;
const int MAX_DATA_SIZE = 252;

const unsigned char INTEGER_TYPE = 1;
const unsigned char BIGINT_TYPE = 2;
const unsigned char DOUBLE_TYPE = 3;
const unsigned char STRING_TYPE = 4;


// Insert a new record

unsigned int Storage::insertRecord(unsigned char type, const char* data, unsigned short length)
{
    if (length > MAX_DATA_SIZE)
        return 0;

    fstream file("data.dat", ios::in | ios::out | ios::binary);

    if (!file)
    {
        ofstream createFile("data.dat", ios::binary);
        createFile.close();

        file.open("data.dat", ios::in | ios::out | ios::binary);
    }

    file.seekg(0, ios::end);

    unsigned int fileSize = (unsigned int)file.tellg();

    if (fileSize % PAGE_SIZE != 0)
    {
        file.close();
        return 0;
    }

    unsigned int slotCount = fileSize / SLOT_SIZE;
    unsigned int position = slotCount;

    // Find an empty slot

    for (unsigned int i = 0; i < slotCount; i++)
    {
        file.seekg(i * SLOT_SIZE);

        char used;
        file.read(&used, 1);

        if (!file)
        {
            file.close();
            return 0;
        }

        if (used == 0)
        {
            position = i;
            break;
        }
    }

    // Create a new page if needed

    if (position == slotCount)
    {
        char emptyPage[PAGE_SIZE] = {};

        file.clear();
        file.seekp(0, ios::end);
        file.write(emptyPage, PAGE_SIZE);

        if (!file)
        {
            file.close();
            return 0;
        }

        position = slotCount;
    }

    // Build the record

    char slot[SLOT_SIZE] = {};

    slot[0] = 1;
    slot[1] = type;

    memcpy(slot + 2, &length, 2);
    memcpy(slot + 4, data, length);

    // Write the record

    file.seekp(position * SLOT_SIZE);
    file.write(slot, SLOT_SIZE);

    file.close();

    return position + 1;
}


// Integer

unsigned int Storage::insertInteger(int value)
{
    return insertRecord(INTEGER_TYPE, (char*)&value, sizeof(value));
}

bool Storage::updateInteger(unsigned int id, int value)
{
    return updateRecord(id, INTEGER_TYPE, (char*)&value, sizeof(value));
}


// BigInt

unsigned int Storage::insertBigInt(long long value)
{
    return insertRecord(BIGINT_TYPE, (char*)&value, sizeof(value));
}

bool Storage::updateBigInt(unsigned int id, long long value)
{
    return updateRecord(id, BIGINT_TYPE, (char*)&value, sizeof(value));
}


// Double

unsigned int Storage::insertDouble(double value)
{
    return insertRecord(DOUBLE_TYPE, (char*)&value, sizeof(value));
}

bool Storage::updateDouble(unsigned int id, double value)
{
    return updateRecord(id, DOUBLE_TYPE, (char*)&value, sizeof(value));
}


// String

unsigned int Storage::insertString(string value)
{
    return insertRecord(STRING_TYPE, value.c_str(), value.length());
}

bool Storage::updateString(unsigned int id, string value)
{
    return updateRecord(id, STRING_TYPE, value.c_str(), value.length());
}


// Update an existing record

bool Storage::updateRecord(unsigned int id, unsigned char type, const char* data, unsigned short length)
{
    if (id == 0 || length > MAX_DATA_SIZE)
        return false;

    fstream file("data.dat", ios::in | ios::out | ios::binary);

    if (!file)
        return false;

    unsigned int position = id - 1;

    file.seekg(position * SLOT_SIZE);

    char slot[SLOT_SIZE];

    file.read(slot, SLOT_SIZE);

    if (!file || slot[0] != 1 || slot[1] != type)
    {
        file.close();
        return false;
    }

    // Change the record

    memset(slot + 2, 0, SLOT_SIZE - 2);

    memcpy(slot + 2, &length, 2);
    memcpy(slot + 4, data, length);

    file.seekp(position * SLOT_SIZE);
    file.write(slot, SLOT_SIZE);

    bool success = (bool)file;

    file.close();

    return success;
}


// Delete a record

bool Storage::deleteRecord(unsigned int id)
{
    if (id == 0)
        return false;

    fstream file("data.dat", ios::in | ios::out | ios::binary);

    if (!file)
        return false;

    char used;

    file.seekg((id - 1) * SLOT_SIZE);
    file.read(&used, 1);

    if (!file || used != 1)
    {
        file.close();
        return false;
    }

    used = 0;

    file.seekp((id - 1) * SLOT_SIZE);
    file.write(&used, 1);

    bool success = (bool)file;

    file.close();

    return success;
}


// Read all records

void Storage::readAll()
{
    ifstream file("data.dat", ios::binary);

    if (!file)
    {
        cout << "Database not found!" << endl;
        return;
    }

    char slot[SLOT_SIZE];

    unsigned int id = 0;

    while (file.read(slot, SLOT_SIZE))
    {
        id++;

        if (slot[0] != 1)
            continue;

        unsigned char type = slot[1];

        unsigned short length;

        memcpy(&length, slot + 2, 2);

        if (length > MAX_DATA_SIZE)
            continue;

        cout << "ID: " << id << " | ";

        if (type == INTEGER_TYPE && length == sizeof(int))
        {
            int value;
            memcpy(&value, slot + 4, sizeof(value));
            cout << "INTEGER: " << value;
        }
        else if (type == BIGINT_TYPE && length == sizeof(long long))
        {
            long long value;
            memcpy(&value, slot + 4, sizeof(value));
            cout << "BIGINT: " << value;
        }
        else if (type == DOUBLE_TYPE && length == sizeof(double))
        {
            double value;
            memcpy(&value, slot + 4, sizeof(value));
            cout << "DOUBLE: " << value;
        }
        else if (type == STRING_TYPE)
        {
            string value(slot + 4, slot + 4 + length);
            cout << "STRING: " << value;
        }
        else
        {
            cout << "INVALID RECORD";
        }

        cout << endl;
    }

    file.close();
}

string Storage::getAll()
{
    ifstream file("data.dat", ios::binary);

    stringstream result;

    result << "[";

    bool first = true;

    char slot[SLOT_SIZE];

    unsigned int id = 0;

    while (file.read(slot, SLOT_SIZE))
    {
        id++;

        if (slot[0] != 1)
            continue;

        unsigned char type = slot[1];

        unsigned short length;
        memcpy(&length, slot + 2, 2);

        if (length > MAX_DATA_SIZE)
            continue;

        if (!first)
            result << ",";

        first = false;

        result << "{\"id\":" << id;
        result << ",\"type\":\"";

        if (type == INTEGER_TYPE && length == sizeof(int))
        {
            int value;
            memcpy(&value, slot + 4, sizeof(value));

            result << "INTEGER\",\"value\":" << value;
        }
        else if (type == BIGINT_TYPE && length == sizeof(long long))
        {
            long long value;
            memcpy(&value, slot + 4, sizeof(value));

            result << "BIGINT\",\"value\":" << value;
        }
        else if (type == DOUBLE_TYPE && length == sizeof(double))
        {
            double value;
            memcpy(&value, slot + 4, sizeof(value));

            result << "DOUBLE\",\"value\":" << value;
        }
        else if (type == STRING_TYPE)
        {
            string value(slot + 4, slot + 4 + length);

            result << "STRING\",\"value\":\"";

            for (char c : value)
            {
                if (c == '"' || c == '\\')
                    result << '\\';

                if (c == '\n')
                    result << "\\n";
                else if (c == '\r')
                    result << "\\r";
                else
                    result << c;
            }

            result << "\"";
        }
        else
        {
            result << "INVALID\",\"value\":null";
        }

        result << "}";
    }

    result << "]";

    return result.str();
}