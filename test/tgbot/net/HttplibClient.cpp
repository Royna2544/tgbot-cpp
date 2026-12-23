#include "net/httplib_wrapper.h"

#include <boost/test/unit_test.hpp>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <tgbot/net/HttpReqArg.h>
#include <tgbot/net/HttplibClient.h>
#include <tgbot/net/Url.h>

using namespace TgBot;

BOOST_AUTO_TEST_SUITE(tHttplibClient)

namespace {

class LocalServer {
   public:
    LocalServer() {
        server.new_task_queue = [] { return new httplib::ThreadPool(16); };
        port = server.bind_to_any_port("127.0.0.1");
        BOOST_REQUIRE(port > 0);
    }
    ~LocalServer() {
        server.stop();
        if (thread.joinable()) {
            thread.join();
        }
    }
    void run() {
        thread = std::thread([this] { server.listen_after_bind(); });
        server.wait_until_ready();
    }
    Url url(const std::string& path) const {
        return Url("http://127.0.0.1:" + std::to_string(port) + path);
    }

    httplib::Server server;
    int port = 0;

   private:
    std::thread thread;
};

}  // namespace

BOOST_AUTO_TEST_CASE(slowRequestDoesNotBlockOthers) {
    LocalServer local;
    std::promise<void> slowStarted;
    std::promise<void> release;
    auto released = release.get_future().share();
    local.server.Get("/slow", [&](const httplib::Request&,
                                  httplib::Response& res) {
        slowStarted.set_value();
        released.wait_for(std::chrono::seconds(5));
        res.set_content("slow", "text/plain");
    });
    local.server.Get("/fast",
                     [](const httplib::Request&, httplib::Response& res) {
                         res.set_content("fast", "text/plain");
                     });
    local.run();

    const HttplibClient client;
    auto slow = std::async(std::launch::async, [&] {
        return client.makeRequest(local.url("/slow"), {});
    });
    slowStarted.get_future().wait();

    // Has to come back while "/slow" is still being held open.
    auto fast = std::async(std::launch::async, [&] {
        return client.makeRequest(local.url("/fast"), {});
    });
    const bool finishedFirst =
        fast.wait_for(std::chrono::seconds(3)) == std::future_status::ready;
    release.set_value();

    BOOST_CHECK(finishedFirst);
    BOOST_CHECK_EQUAL(fast.get(), "fast");
    BOOST_CHECK_EQUAL(slow.get(), "slow");
}

BOOST_AUTO_TEST_CASE(sequentialRequestsReuseTheConnection) {
    LocalServer local;
    std::set<int> remotePorts;
    local.server.Get("/", [&](const httplib::Request& req,
                              httplib::Response& res) {
        remotePorts.insert(req.remote_port);
        res.set_content("ok", "text/plain");
    });
    local.run();

    const HttplibClient client;
    for (int i = 0; i < 5; ++i) {
        BOOST_CHECK_EQUAL(client.makeRequest(local.url("/"), {}), "ok");
    }
    BOOST_CHECK_EQUAL(remotePorts.size(), 1U);
}

BOOST_AUTO_TEST_CASE(manyThreadsShareOneInstance) {
    LocalServer local;
    local.server.Get(R"(/echo/(\d+))", [](const httplib::Request& req,
                                          httplib::Response& res) {
        res.set_content(req.matches[1].str(), "text/plain");
    });
    local.run();

    const HttplibClient client;
    std::atomic<int> mismatches{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&, t] {
            for (int i = 0; i < 50; ++i) {
                const auto id = std::to_string(t * 1000 + i);
                try {
                    if (client.makeRequest(local.url("/echo/" + id), {}) !=
                        id) {
                        ++mismatches;
                    }
                } catch (const std::exception&) {
                    ++mismatches;
                }
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    BOOST_CHECK_EQUAL(mismatches.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
