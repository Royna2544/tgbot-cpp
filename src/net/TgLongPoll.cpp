#include "tgbot/net/TgLongPoll.h"

#include <chrono>
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "tgbot/Api.h"
#include "tgbot/Bot.h"
#include "tgbot/EventHandler.h"
#include "tgbot/Logger.h"
#include "tgbot/types/Update.h"

namespace TgBot {

TgLongPoll::TgLongPoll(Bot* bot, timeout_t timeout, limit_t limit,
                       Update::Types allowedUpdates)
    : _bot(bot),
      _limit(limit),
      _timeout(timeout),
      _allowedUpdates(allowedUpdates) {

    // If we ask the Telegram bot server to timeout at [timeout]
    // HTTP Clients must timeout after this time
    // Hence define an offset, if the current value is fine, use as is
    constexpr static std::chrono::seconds offset{5};
    _bot->_httpClient->timeout(std::max(_bot->_httpClient->timeout(), std::chrono::seconds(*timeout) + offset));
}

void TgLongPoll::start() {
    // Take the batch out first, so that it is handled exactly once even if
    // the request below fails and start() is called again.
    const auto updates = std::exchange(_updates, {});

    // handle updates
    for (const Update::Ptr& item : updates) {
        if (item->updateId >= _lastUpdateId) {
            _lastUpdateId = item->updateId + 1;
        }
        // One failing listener must not cost the rest of the batch.
        try {
            _bot->_eventHandler->handleUpdate(item);
        } catch (const std::exception& e) {
            detail::log(LogLevel::Error, "Listener failed on update " +
                                             std::to_string(item->updateId) +
                                             ": " + e.what());
        }
    }

    // confirm handled updates
    _updates = _bot->_api->getUpdates(_lastUpdateId, _limit, _timeout,
                                      _allowedUpdates);
}

}  // namespace TgBot
