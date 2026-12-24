#include "httplib_wrapper.h"

#include <cstddef>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "tgbot/TgException.h"
#include "tgbot/net/HttplibClient.h"

namespace TgBot {

// Pool of keep-alive connections. A httplib::Client keeps a single connection
// and is not safe for concurrent use, so every request borrows one exclusively
// and hands it back afterwards. A slow request (a long poll, a file upload)
// therefore never holds up the others.
struct HttplibClient::Impl {
    // Connections kept open while idle. More may be open at once under load;
    // the surplus is closed as soon as it is handed back.
    static constexpr std::size_t kMaxIdle = 4;

    struct Connection {
        std::string base;
        std::unique_ptr<httplib::Client> client;
    };

    class Lease {
       public:
        Lease(Impl& pool, Connection connection)
            : _pool(pool), _connection(std::move(connection)) {}
        ~Lease() { _pool.release(std::move(_connection)); }
        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;

        httplib::Client& client() { return *_connection.client; }

       private:
        Impl& _pool;
        Connection _connection;
    };

    Connection acquire(const std::string& base) {
        {
            const std::lock_guard<std::mutex> lock(mutex);
            // Most recently used first: it is the least likely to have been
            // closed by the server in the meantime.
            for (auto it = idle.rbegin(); it != idle.rend(); ++it) {
                if (it->base == base) {
                    Connection connection = std::move(*it);
                    idle.erase(std::next(it).base());
                    return connection;
                }
            }
        }
        Connection connection{base, std::make_unique<httplib::Client>(base)};
        connection.client->set_follow_location(true);
        connection.client->set_keep_alive(true);
        return connection;
    }

    void release(Connection connection) {
        const std::lock_guard<std::mutex> lock(mutex);
        if (idle.size() < kMaxIdle) {
            idle.push_back(std::move(connection));
        }
    }

    Impl() { idle.reserve(kMaxIdle); }

   private:
    std::mutex mutex;
    std::vector<Connection> idle;
};

HttplibClient::HttplibClient(std::chrono::seconds timeout)
    : HttpClient(timeout), _impl(std::make_unique<Impl>()) {}

HttplibClient::~HttplibClient() = default;

namespace {

[[noreturn]] void throwNetworkError(const httplib::Result& res,
                                    const std::string& host) {
    if (res) {
        throw NetworkException(
            NetworkException::State::Read,
            "HTTP status " + std::to_string(res->status) + " from " + host);
    }
    throw NetworkException(
        NetworkException::State::Connect,
        "cpp-httplib error: " + httplib::to_string(res.error()) + " (" + host +
            ")");
}

}  // namespace

std::string HttplibClient::makeRequest(const Url& url,
                                       const HttpReqArg::Vec& args) const {
    const std::string base = url.protocol + "://" + url.host;

    Impl::Lease lease(*_impl, _impl->acquire(base));
    httplib::Client& client = lease.client();

    // The timeout may change between calls (e.g. long polling), so apply it
    // every time.
    const auto timeoutSecs = timeout().count();
    client.set_connection_timeout(timeoutSecs);
    client.set_read_timeout(timeoutSecs);
    client.set_write_timeout(timeoutSecs);

    // HTTPS certificate verification: httplib falls back to the system's
    // default verify paths when no explicit CA certificate is configured.
    if (auto cert = getServerCert(); cert) {
        client.set_ca_cert_path(cert->string().c_str());
    }
    client.enable_server_certificate_verification(true);

    httplib::Result res;
    if (args.empty()) {
        std::string path = url.path;
        if (!url.query.empty()) {
            path += "?" + url.query;
        }
        res = client.Get(path);
    } else {
        bool hasFile = false;
        for (const auto& arg : args) {
            if (arg->isFile()) {
                hasFile = true;
                break;
            }
        }

        if (hasFile) {
            httplib::UploadFormDataItems items;
            items.reserve(args.size());
            for (const auto& arg : args) {
                httplib::UploadFormData item;
                item.name = arg->name;
                item.content = arg->value;
                if (arg->isFile()) {
                    const auto* file =
                        static_cast<const HttpReqArgFile*>(arg.get());
                    item.filename = file->fileName;
                    item.content_type = file->mimeType;
                }
                items.push_back(std::move(item));
            }
            res = client.Post(url.path, items);
        } else {
            httplib::Params params;
            for (const auto& arg : args) {
                params.emplace(arg->name, arg->value);
            }
            res = client.Post(url.path, params);
        }
    }

    if (!res || res->status < 200 || res->status >= 300) {
        // Telegram returns a JSON error body together with a 4xx status for
        // API-level failures; surface that body so the Api layer can parse it.
        if (res && !res->body.empty()) {
            return res->body;
        }
        throwNetworkError(res, url.host);
    }

    return res->body;
}

}  // namespace TgBot
