
#include <iostream>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>

#include <winsock2.h>
#include <ws2tcpip.h>

#include "Storage.h"

#pragma comment(lib, "ws2_32.lib")

using namespace std;


// تبدیل متن به حروف کوچک
string toLower(string text)
{
    transform(text.begin(), text.end(), text.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        });

    return text;
}


// ارسال کامل پاسخ به مرورگر
bool sendAll(SOCKET client, const string& data)
{
    int totalSent = 0;
    int dataSize = static_cast<int>(data.size());

    while (totalSent < dataSize)
    {
        int sent = send(
            client,
            data.c_str() + totalSent,
            dataSize - totalSent,
            0
        );

        if (sent == SOCKET_ERROR || sent == 0)
            return false;

        totalSent += sent;
    }

    return true;
}


// ساخت و ارسال پاسخ HTTP
void sendResponse(
    SOCKET client,
    const string& status,
    const string& body
)
{
    string headers =
        "HTTP/1.1 " + status + "\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: " + to_string(body.size()) + "\r\n"
        "Connection: close\r\n"
        "\r\n";

    sendAll(client, headers + body);
}


// پاسخ به درخواست OPTIONS
void sendOptionsResponse(SOCKET client)
{
    string response =
        "HTTP/1.1 204 No Content\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n"
        "\r\n";

    sendAll(client, response);
}


// دریافت کامل درخواست HTTP
bool receiveRequest(
    SOCKET client,
    string& request
)
{
    char buffer[1024];

    const int MAX_HEADER_SIZE = 8192;
    const int MAX_BODY_SIZE = 4096;

    size_t headerEnd = string::npos;
    int contentLength = 0;

    // ابتدا دریافت Header
    while (headerEnd == string::npos)
    {
        int received = recv(
            client,
            buffer,
            sizeof(buffer),
            0
        );

        if (received <= 0)
            return false;

        request.append(buffer, received);

        if (request.size() > MAX_HEADER_SIZE)
            return false;

        headerEnd = request.find("\r\n\r\n");
    }

    // استخراج بخش Header
    string headers = request.substr(0, headerEnd);

    // پیدا کردن Content-Length
    string lowerHeaders = toLower(headers);

    size_t position = lowerHeaders.find("content-length:");

    if (position != string::npos)
    {
        size_t start = position + 15;
        size_t end = lowerHeaders.find("\r\n", start);

        string lengthText = headers.substr(
            start,
            end == string::npos ? string::npos : end - start
        );

        try
        {
            contentLength = stoi(lengthText);
        }
        catch (...)
        {
            return false;
        }
    }

    if (contentLength < 0 || contentLength > MAX_BODY_SIZE)
        return false;

    size_t totalSize = headerEnd + 4 + contentLength;

    // دریافت ادامه Body در صورت ناقص بودن
    while (request.size() < totalSize)
    {
        int received = recv(
            client,
            buffer,
            sizeof(buffer),
            0
        );

        if (received <= 0)
            return false;

        request.append(buffer, received);
    }

    // حذف داده احتمالی اضافه
    request.resize(totalSize);

    return true;
}


// بررسی اینکه متن فقط یک عدد معتبر باشد
bool isValidInteger(const string& value)
{
    try
    {
        size_t position;

        stoi(value, &position);

        while (position < value.size() &&
            isspace(static_cast<unsigned char>(value[position])))
        {
            position++;
        }

        return position == value.size();
    }
    catch (...)
    {
        return false;
    }
}


bool isValidBigInt(const string& value)
{
    try
    {
        size_t position;

        stoll(value, &position);

        while (position < value.size() &&
            isspace(static_cast<unsigned char>(value[position])))
        {
            position++;
        }

        return position == value.size();
    }
    catch (...)
    {
        return false;
    }
}


bool isValidDouble(const string& value)
{
    try
    {
        size_t position;

        double number = stod(value, &position);

        while (position < value.size() &&
            isspace(static_cast<unsigned char>(value[position])))
        {
            position++;
        }

        return position == value.size() && isfinite(number);
    }
    catch (...)
    {
        return false;
    }
}


// پردازش درخواست
void handleRequest(SOCKET client, Storage& db)
{
    string request;

    if (!receiveRequest(client, request))
    {
        sendResponse(
            client,
            "400 Bad Request",
            "{\"error\":\"Invalid or incomplete request\"}"
        );

        return;
    }

    // خواندن خط اول درخواست
    stringstream stream(request);

    string method;
    string path;
    string version;

    stream >> method >> path >> version;

    // پاسخ به درخواست OPTIONS
    if (method == "OPTIONS")
    {
        sendOptionsResponse(client);
        return;
    }

    // استخراج Body
    size_t bodyPosition = request.find("\r\n\r\n");

    string body = "";

    if (bodyPosition != string::npos)
        body = request.substr(bodyPosition + 4);


    // دریافت همه رکوردها
    if (method == "GET" && path == "/records")
    {
        sendResponse(
            client,
            "200 OK",
            db.getAll()
        );

        return;
    }


    // ثبت INTEGER
    if (method == "POST" && path == "/integer")
    {
        if (!isValidInteger(body))
        {
            sendResponse(
                client,
                "400 Bad Request",
                "{\"error\":\"Invalid INTEGER value\"}"
            );

            return;
        }

        unsigned int id = db.insertInteger(stoi(body));

        if (id == 0)
        {
            sendResponse(
                client,
                "500 Internal Server Error",
                "{\"error\":\"Could not save record\"}"
            );

            return;
        }

        sendResponse(
            client,
            "201 Created",
            "{\"id\":" + to_string(id) + "}"
        );

        return;
    }


    // ثبت BIGINT
    if (method == "POST" && path == "/bigint")
    {
        if (!isValidBigInt(body))
        {
            sendResponse(
                client,
                "400 Bad Request",
                "{\"error\":\"Invalid BIGINT value\"}"
            );

            return;
        }

        unsigned int id = db.insertBigInt(stoll(body));

        if (id == 0)
        {
            sendResponse(
                client,
                "500 Internal Server Error",
                "{\"error\":\"Could not save record\"}"
            );

            return;
        }

        sendResponse(
            client,
            "201 Created",
            "{\"id\":" + to_string(id) + "}"
        );

        return;
    }


    // ثبت DOUBLE
    if (method == "POST" && path == "/double")
    {
        if (!isValidDouble(body))
        {
            sendResponse(
                client,
                "400 Bad Request",
                "{\"error\":\"Invalid DOUBLE value\"}"
            );

            return;
        }

        unsigned int id = db.insertDouble(stod(body));

        if (id == 0)
        {
            sendResponse(
                client,
                "500 Internal Server Error",
                "{\"error\":\"Could not save record\"}"
            );

            return;
        }

        sendResponse(
            client,
            "201 Created",
            "{\"id\":" + to_string(id) + "}"
        );

        return;
    }


    // ثبت STRING
    if (method == "POST" && path == "/string")
    {
        if (body.size() > 252)
        {
            sendResponse(
                client,
                "400 Bad Request",
                "{\"error\":\"STRING is too long. Maximum is 252 bytes\"}"
            );

            return;
        }

        unsigned int id = db.insertString(body);

        if (id == 0)
        {
            sendResponse(
                client,
                "500 Internal Server Error",
                "{\"error\":\"Could not save record\"}"
            );

            return;
        }

        sendResponse(
            client,
            "201 Created",
            "{\"id\":" + to_string(id) + "}"
        );

        return;
    }


    // حذف رکورد
    if (method == "DELETE" &&
        path.find("/records/") == 0)
    {
        string idText = path.substr(9);

        try
        {
            size_t position;

            unsigned int id = stoul(idText, &position);

            if (position != idText.size() || id == 0)
                throw invalid_argument("Invalid ID");

            bool success = db.deleteRecord(id);

            if (!success)
            {
                sendResponse(
                    client,
                    "404 Not Found",
                    "{\"error\":\"Record not found\"}"
                );

                return;
            }

            sendResponse(
                client,
                "200 OK",
                "{\"message\":\"Deleted\"}"
            );

            return;
        }
        catch (...)
        {
            sendResponse(
                client,
                "400 Bad Request",
                "{\"error\":\"Invalid record ID\"}"
            );

            return;
        }
    }


    // مسیر ناشناخته
    sendResponse(
        client,
        "404 Not Found",
        "{\"error\":\"Unknown endpoint\"}"
    );
}


int main()
{
    // راه‌اندازی Winsock
    WSADATA wsa;

    int result = WSAStartup(
        MAKEWORD(2, 2),
        &wsa
    );

    if (result != 0)
    {
        cout << "Winsock startup failed." << endl;
        return 1;
    }


    // ساخت Socket
    SOCKET server = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (server == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }


    // تنظیم آدرس سرور
    sockaddr_in address = {};

    address.sin_family = AF_INET;
    address.sin_port = htons(8080);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");


    // اتصال Socket به پورت
    if (bind(
        server,
        (sockaddr*)&address,
        sizeof(address)
    ) == SOCKET_ERROR)
    {
        cout << "Bind failed. Error: "
             << WSAGetLastError() << endl;

        closesocket(server);
        WSACleanup();

        return 1;
    }


    // شروع گوش دادن
    if (listen(server, 10) == SOCKET_ERROR)
    {
        cout << "Listen failed." << endl;

        closesocket(server);
        WSACleanup();

        return 1;
    }


    Storage db;

    cout << "Yalda DB Server is running." << endl;
    cout << "Address: http://127.0.0.1:8080" << endl;
    cout << "Press Ctrl+C to stop." << endl;


    // دریافت درخواست‌های کاربران
    while (true)
    {
        SOCKET client = accept(
            server,
            NULL,
            NULL
        );

        if (client == INVALID_SOCKET)
        {
            cout << "Accept failed." << endl;
            continue;
        }

        handleRequest(client, db);

        closesocket(client);
    }


    closesocket(server);
    WSACleanup();

    return 0;
}
