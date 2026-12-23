#ifndef TGBOT_HTTPLIBCLIENT_H
#define TGBOT_HTTPLIBCLIENT_H

#include <chrono>
#include <memory>
#include <string>

#include "tgbot/net/HttpClient.h"
#include "tgbot/net/HttpReqArg.h"
#include "tgbot/net/Url.h"

namespace TgBot {

/**
 * @brief This class makes http requests via cpp-httplib.
 *
 * It is the default HttpClient used by Bot and supports HTTPS out of the box
 * using the system's trusted CA store (or a custom certificate set through
 * HttpClient::setServerCert). Connections are kept alive and reused across
 * requests. A single instance can be shared between threads: concurrent
 * requests each use their own connection, so a slow one does not hold up the
 * others. The vendored cpp-httplib is fully hidden behind this class (pimpl),
 * so it never appears in the public headers.
 *
 * @ingroup net
 */
class TGBOT_API HttplibClient : public HttpClient {
   public:
    explicit HttplibClient(std::chrono::seconds timeout = kDefaultTimeout);
    ~HttplibClient() override;

    /**
     * @brief Sends a request to the url.
     *
     * If there's no args specified, a GET request will be sent, otherwise a
     * POST request will be sent. If at least 1 arg is marked as file, the
     * content type of a request will be multipart/form-data, otherwise it will
     * be application/x-www-form-urlencoded.
     */
    std::string makeRequest(const Url& url,
                            const HttpReqArg::Vec& args) const override;

   private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};

}  // namespace TgBot

#endif  // TGBOT_HTTPLIBCLIENT_H
