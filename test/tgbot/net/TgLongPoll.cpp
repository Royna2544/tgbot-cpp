#include <boost/test/unit_test.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <tgbot/Bot.h>
#include <tgbot/EventBroadcaster.h>
#include <tgbot/TgException.h>
#include <tgbot/net/HttpClient.h>
#include <tgbot/types/Message.h>

using namespace TgBot;

BOOST_AUTO_TEST_SUITE(tTgLongPoll)

namespace {

const std::string kEmpty = R"({"ok":true,"result":[]})";
const std::string kTwoMessages =
    R"({"ok":true,"result":[)"
    R"({"update_id":10,"message":{"message_id":1,"date":1,"text":"first","chat":{"id":1,"type":"private"}}},)"
    R"({"update_id":11,"message":{"message_id":2,"date":1,"text":"second","chat":{"id":1,"type":"private"}}}]})";
const std::string kBadGateway =
    R"({"ok":false,"error_code":502,"description":"Bad Gateway"})";

// Answers each request with the next scripted response and records the offset
// that was asked for.
class ScriptedClient : public HttpClient {
   public:
    explicit ScriptedClient(std::vector<std::string>& offsets)
        : HttpClient(kDefaultTimeout), _offsets(offsets) {}

    std::string makeRequest(const Url& /*url*/,
                            const HttpReqArg::Vec& args) const override {
        std::string offset;
        for (const auto& arg : args) {
            if (arg->name == "offset") {
                offset = arg->value;
            }
        }
        _offsets.push_back(offset);
        if (responses.empty()) {
            return kEmpty;
        }
        auto response = responses.front();
        responses.pop();
        return response;
    }

    mutable std::queue<std::string> responses;

   private:
    std::vector<std::string>& _offsets;
};

struct Fixture {
    explicit Fixture(const std::vector<std::string>& script) {
        auto client = std::make_unique<ScriptedClient>(offsets);
        for (const auto& response : script) {
            client->responses.push(response);
        }
        bot = std::make_unique<Bot>("TOKEN", std::move(client));
        poll = bot->createLongPoll();
    }

    std::vector<std::string> offsets;
    std::vector<std::string> seen;
    std::unique_ptr<Bot> bot;
    TgLongPoll* poll = nullptr;
};

}  // namespace

BOOST_AUTO_TEST_CASE(throwingListenerDoesNotStopTheBatch) {
    Fixture f({kTwoMessages});
    f.bot->getEvents().onAnyMessage([&f](const Message::Ptr& message) {
        f.seen.push_back(message->text.value());
        if (f.seen.size() == 1) {
            throw std::runtime_error("listener failure");
        }
    });

    f.poll->start();                        // fetches the batch
    BOOST_CHECK_NO_THROW(f.poll->start());  // handles it
    BOOST_CHECK_NO_THROW(f.poll->start());

    const std::vector<std::string> expected{"first", "second"};
    BOOST_TEST(f.seen == expected, boost::test_tools::per_element());
    BOOST_REQUIRE_EQUAL(f.offsets.size(), 3U);
    BOOST_CHECK_EQUAL(f.offsets[1], "12");
}

BOOST_AUTO_TEST_CASE(failedRequestDoesNotReplayTheBatch) {
    Fixture f({kTwoMessages, kBadGateway});
    f.bot->getEvents().onAnyMessage([&f](const Message::Ptr& message) {
        f.seen.push_back(message->text.value());
    });

    f.poll->start();
    // The batch is handled, then the request that would confirm it fails.
    BOOST_CHECK_THROW(f.poll->start(), TgException);
    f.poll->start();

    const std::vector<std::string> expected{"first", "second"};
    BOOST_TEST(f.seen == expected, boost::test_tools::per_element());
    // The retry still confirms the batch to Telegram.
    BOOST_REQUIRE_EQUAL(f.offsets.size(), 3U);
    BOOST_CHECK_EQUAL(f.offsets[2], "12");
}

BOOST_AUTO_TEST_SUITE_END()
