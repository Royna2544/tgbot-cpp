#include <tgbot/TgTypeParser.h>
#include <tgbot/types/InlineQueryResult.h>
#include <tgbot/types/InlineQueryResultArticle.h>
#include <tgbot/types/InlineQueryResultAudio.h>
#include <tgbot/types/InlineQueryResultCachedAudio.h>
#include <tgbot/types/InlineQueryResultCachedDocument.h>
#include <tgbot/types/InlineQueryResultCachedGif.h>
#include <tgbot/types/InlineQueryResultCachedMpeg4Gif.h>
#include <tgbot/types/InlineQueryResultCachedPhoto.h>
#include <tgbot/types/InlineQueryResultCachedSticker.h>
#include <tgbot/types/InlineQueryResultCachedVideo.h>
#include <tgbot/types/InlineQueryResultCachedVoice.h>
#include <tgbot/types/InlineQueryResultContact.h>
#include <tgbot/types/InlineQueryResultDocument.h>
#include <tgbot/types/InlineQueryResultGame.h>
#include <tgbot/types/InlineQueryResultGif.h>
#include <tgbot/types/InlineQueryResultLocation.h>
#include <tgbot/types/InlineQueryResultMpeg4Gif.h>
#include <tgbot/types/InlineQueryResultPhoto.h>
#include <tgbot/types/InlineQueryResultVenue.h>
#include <tgbot/types/InlineQueryResultVideo.h>
#include <tgbot/types/InlineQueryResultVoice.h>
#include <nlohmann/json.hpp>

namespace TgBot {

template <>
std::shared_ptr<InlineQueryResult> parse(const nlohmann::json &data) {
    std::string type;
    InlineQueryResult::Ptr result;
    parse(data, "type", &type);
    if (type == "article") {
        result = parse<InlineQueryResultArticle>(data);
    } else if (type == "photo") {
        result = parse<InlineQueryResultPhoto>(data);
    } else if (type == "gif") {
        result = parse<InlineQueryResultGif>(data);
    } else if (type == "mpeg4_gif") {
        result = parse<InlineQueryResultMpeg4Gif>(data);
    } else if (type == "video") {
        result = parse<InlineQueryResultVideo>(data);
    } else if (type == "audio") {
        result = parse<InlineQueryResultAudio>(data);
    } else if (type == "voice") {
        result = parse<InlineQueryResultVoice>(data);
    } else if (type == "document") {
        result = parse<InlineQueryResultDocument>(data);
    } else if (type == "location") {
        result = parse<InlineQueryResultLocation>(data);
    } else if (type == "venue") {
        result = parse<InlineQueryResultVenue>(data);
    } else if (type == "contact") {
        result = parse<InlineQueryResultContact>(data);
    } else if (type == "game") {
        result = parse<InlineQueryResultGame>(data);
    } else {
        throw invalidType("InlineQueryResult", type);
    }

    return result;
}

namespace {

// Cached results share their "type" value with the uncached ones, so the type
// alone does not tell which class the object is.
template <typename T, typename CachedT>
nlohmann::json putMaybeCached(
    const std::shared_ptr<InlineQueryResult> &object) {
    return object->isCached ? put<CachedT>(object) : put<T>(object);
}

}  // namespace

template <>
nlohmann::json put(const std::shared_ptr<InlineQueryResult> &object) {
    JsonWrapper json;
    if (object) {
        json.put("type", object->type);
        if (object->type == "article") {
            json += put<InlineQueryResultArticle>(object);
        } else if (object->type == "photo") {
            json += putMaybeCached<InlineQueryResultPhoto,
                                   InlineQueryResultCachedPhoto>(object);
        } else if (object->type == "gif") {
            json += putMaybeCached<InlineQueryResultGif,
                                   InlineQueryResultCachedGif>(object);
        } else if (object->type == "mpeg4_gif") {
            json += putMaybeCached<InlineQueryResultMpeg4Gif,
                                   InlineQueryResultCachedMpeg4Gif>(object);
        } else if (object->type == "video") {
            json += putMaybeCached<InlineQueryResultVideo,
                                   InlineQueryResultCachedVideo>(object);
        } else if (object->type == "audio") {
            json += putMaybeCached<InlineQueryResultAudio,
                                   InlineQueryResultCachedAudio>(object);
        } else if (object->type == "voice") {
            json += putMaybeCached<InlineQueryResultVoice,
                                   InlineQueryResultCachedVoice>(object);
        } else if (object->type == "document") {
            json += putMaybeCached<InlineQueryResultDocument,
                                   InlineQueryResultCachedDocument>(object);
        } else if (object->type == "sticker") {
            // Stickers only exist as cached results.
            json += put<InlineQueryResultCachedSticker>(object);
        } else if (object->type == "location") {
            json += put<InlineQueryResultLocation>(object);
        } else if (object->type == "venue") {
            json += put<InlineQueryResultVenue>(object);
        } else if (object->type == "contact") {
            json += put<InlineQueryResultContact>(object);
        } else if (object->type == "game") {
            json += put<InlineQueryResultGame>(object);
        } else {
            throw invalidType("InlineQueryResult", object->type);
        }
    }
    return json;
}

} // namespace TgBot
