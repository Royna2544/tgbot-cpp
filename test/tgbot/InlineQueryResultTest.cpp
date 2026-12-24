#include <boost/test/unit_test.hpp>

#include <memory>
#include <string>

#include <nlohmann/json.hpp>
#include <tgbot/TgTypeParser.h>
#include <tgbot/types/InlineQueryResult.h>
#include <tgbot/types/InlineQueryResultCachedAudio.h>
#include <tgbot/types/InlineQueryResultCachedDocument.h>
#include <tgbot/types/InlineQueryResultCachedGif.h>
#include <tgbot/types/InlineQueryResultCachedMpeg4Gif.h>
#include <tgbot/types/InlineQueryResultCachedPhoto.h>
#include <tgbot/types/InlineQueryResultCachedSticker.h>
#include <tgbot/types/InlineQueryResultCachedVideo.h>
#include <tgbot/types/InlineQueryResultCachedVoice.h>
#include <tgbot/types/InlineQueryResultGif.h>

using namespace TgBot;

BOOST_AUTO_TEST_SUITE(tInlineQueryResult)

namespace {

// Serialises through the base class pointer, as answerInlineQuery does.
template <typename T>
nlohmann::json putCached(std::string T::*fileId) {
    auto result = std::make_shared<T>();
    result->id = "1";
    (*result).*fileId = "FILE";
    return put(std::static_pointer_cast<InlineQueryResult>(result));
}

void checkCached(const nlohmann::json& json, const std::string& type,
                 const std::string& key) {
    BOOST_TEST_CONTEXT("cached " << type) {
        BOOST_CHECK_EQUAL(json.value("type", ""), type);
        BOOST_CHECK_EQUAL(json.value("id", ""), "1");
        BOOST_CHECK_EQUAL(json.value(key, ""), "FILE");
    }
}

}  // namespace

BOOST_AUTO_TEST_CASE(cachedResultsUseTheirFileId) {
    checkCached(putCached(&InlineQueryResultCachedSticker::stickerFileId),
                "sticker", "sticker_file_id");
    checkCached(putCached(&InlineQueryResultCachedGif::gifFileId), "gif",
                "gif_file_id");
    checkCached(putCached(&InlineQueryResultCachedPhoto::photoFileId), "photo",
                "photo_file_id");
    checkCached(putCached(&InlineQueryResultCachedMpeg4Gif::mpeg4FileId),
                "mpeg4_gif", "mpeg4_file_id");
    checkCached(putCached(&InlineQueryResultCachedVideo::videoFileId), "video",
                "video_file_id");
    checkCached(putCached(&InlineQueryResultCachedAudio::audioFileId), "audio",
                "audio_file_id");
    checkCached(putCached(&InlineQueryResultCachedVoice::voiceFileId), "voice",
                "voice_file_id");
    checkCached(putCached(&InlineQueryResultCachedDocument::documentFileId),
                "document", "document_file_id");
}

BOOST_AUTO_TEST_CASE(uncachedResultUsesItsUrl) {
    auto gif = std::make_shared<InlineQueryResultGif>();
    gif->id = "1";
    gif->gifUrl = "https://example.com/a.gif";
    const auto json = put(std::static_pointer_cast<InlineQueryResult>(gif));
    BOOST_CHECK_EQUAL(json.value("type", ""), "gif");
    BOOST_CHECK_EQUAL(json.value("gif_url", ""), "https://example.com/a.gif");
    BOOST_CHECK(!json.contains("gif_file_id"));
}

BOOST_AUTO_TEST_SUITE_END()
