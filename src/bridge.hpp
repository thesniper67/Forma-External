#pragma once
// Loopback client for the Forma module bridge (127.0.0.1:6970..6984).
// The module writes %LOCALAPPDATA%\Forma\bridge-<pid>.json with its port and
// bearer token; the external uses it to run Lua inside the attached Roblox.
#include <windows.h>
#include <winhttp.h>

#include <fstream>
#include <iterator>
#include <string>

#include <nlohmann/json.hpp>

namespace ext
{
class BridgeClient
{
public:
    unsigned short port = 0;
    std::string token;
    DWORD pid = 0;

    bool available() const { return port != 0 && !token.empty(); }

    bool discover(DWORD targetPid)
    {
        if (targetPid == pid && available())
            return true;
        port = 0;
        token.clear();
        pid = targetPid;
        if (!targetPid)
            return false;
        wchar_t local[MAX_PATH]{};
        if (!GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH))
            return false;
        const std::wstring path = std::wstring(local) + L"\\Forma\\bridge-" + std::to_wstring(targetPid) + L".json";
        std::ifstream in(path, std::ios::binary);
        if (!in)
            return false;
        const std::string body((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto j = nlohmann::json::parse(body, nullptr, false);
        if (j.is_discarded() || !j.is_object() || !j.contains("port") || !j.contains("token"))
            return false;
        if (!j["port"].is_number_integer() || !j["token"].is_string())
            return false;
        port = static_cast<unsigned short>(j["port"].get<int>());
        token = j["token"].get<std::string>();
        return port != 0 && !token.empty();
    }

    bool post(const std::string& body, std::string& response) const
    {
        if (!available())
            return false;
        HINTERNET session = WinHttpOpen(L"FormaExternal/1.3", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME,
                                        WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session)
            return false;
        // Loopback only: a stale bridge file must never stall the caller.
        WinHttpSetTimeouts(session, 300, 300, 1200, 2000);
        bool ok = false;
        HINTERNET connect = WinHttpConnect(session, L"127.0.0.1", port, 0);
        if (connect)
        {
            HINTERNET request = WinHttpOpenRequest(connect, L"POST", L"/bridge", nullptr, WINHTTP_NO_REFERER,
                                                   WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
            if (request)
            {
                const std::wstring headers = L"Content-Type: application/json\r\nAuthorization: Bearer " +
                                             std::wstring(token.begin(), token.end()) + L"\r\n";
                if (WinHttpSendRequest(request, headers.c_str(), static_cast<DWORD>(headers.size()),
                                       const_cast<char*>(body.data()), static_cast<DWORD>(body.size()),
                                       static_cast<DWORD>(body.size()), 0) &&
                    WinHttpReceiveResponse(request, nullptr))
                {
                    DWORD status = 0;
                    DWORD statusSize = sizeof(status);
                    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
                    std::string data;
                    DWORD avail = 0;
                    while (WinHttpQueryDataAvailable(request, &avail) && avail > 0)
                    {
                        std::string chunk(avail, '\0');
                        DWORD read = 0;
                        if (!WinHttpReadData(request, chunk.data(), avail, &read) || read == 0)
                            break;
                        chunk.resize(read);
                        data += chunk;
                        if (data.size() > 32 * 1024 * 1024)
                            break;
                    }
                    response = std::move(data);
                    ok = (status == 200);
                }
                WinHttpCloseHandle(request);
            }
            WinHttpCloseHandle(connect);
        }
        WinHttpCloseHandle(session);
        return ok;
    }

    bool call(const std::string& method, const nlohmann::json& params, nlohmann::json& result, std::string& error) const
    {
        const nlohmann::json body{{"method", method}, {"params", params}};
        std::string response;
        if (!post(body.dump(), response))
        {
            error = "bridge unreachable";
            return false;
        }
        auto j = nlohmann::json::parse(response, nullptr, false);
        if (j.is_discarded() || !j.is_object())
        {
            error = "bad bridge response";
            return false;
        }
        if (!j.value("ok", false))
        {
            error = j.value("error", std::string("bridge error"));
            return false;
        }
        result = j.contains("result") ? j["result"] : nlohmann::json::object();
        return true;
    }

    bool exec(const std::string& code, nlohmann::json& result, std::string& error) const
    {
        return call("dispatch.exec", nlohmann::json{{"code", code}, {"mode", "current"}}, result, error);
    }
};
} // namespace ext
