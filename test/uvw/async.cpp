#include <gtest/gtest.h>
#include <uvw/async.h>

TEST(Async, Send) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::async_handle>();

    bool checkAsyncEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::async_event>([&checkAsyncEvent](const auto &, auto &hndl) {
        ASSERT_FALSE(checkAsyncEvent);
        checkAsyncEvent = true;
        hndl.close();
        ASSERT_TRUE(hndl.closing());
    });

    ASSERT_EQ(0, handle->send());
    ASSERT_TRUE(handle->active());
    ASSERT_FALSE(handle->closing());

    loop->run();

    ASSERT_TRUE(checkAsyncEvent);
}

TEST(Async, InitReturnsZeroAndStartsImmediately) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->uninitialized_resource<uvw::async_handle>();

    bool checkAsyncEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::async_event>([&checkAsyncEvent](const auto &, auto &hndl) {
        checkAsyncEvent = true;
        hndl.close();
    });

    ASSERT_EQ(0, handle->init());
    ASSERT_TRUE(handle->active());
    ASSERT_FALSE(handle->closing());

    ASSERT_EQ(0, handle->send());

    loop->run();

    ASSERT_TRUE(checkAsyncEvent);
}

TEST(Async, RepeatedSendsCoalesce) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::async_handle>();

    int events = 0;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::async_event>([&events](const auto &, auto &hndl) {
        ++events;
        hndl.close();
    });

    ASSERT_EQ(0, handle->send());
    ASSERT_EQ(0, handle->send());
    ASSERT_EQ(0, handle->send());

    loop->run();

    ASSERT_GE(events, 1);
    ASSERT_LE(events, 3);
}

TEST(Async, Fake) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::async_handle>();

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handle->on<uvw::async_event>([](auto &&...) { FAIL(); });

    handle->send();
    handle->close();

    ASSERT_FALSE(handle->active());
    ASSERT_TRUE(handle->closing());

    loop->run();
}
