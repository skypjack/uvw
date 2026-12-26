#include <gtest/gtest.h>
#include <uvw/idle.h>

TEST(Idle, StartAndStop) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::idle_handle>();

    bool checkIdleEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::idle_event>([&checkIdleEvent](const auto &, auto &hndl) {
        ASSERT_FALSE(checkIdleEvent);

        checkIdleEvent = true;

        ASSERT_EQ(0, hndl.stop());

        hndl.close();

        ASSERT_TRUE(hndl.closing());
    });

    ASSERT_EQ(0, handle->start());
    ASSERT_TRUE(handle->active());
    ASSERT_FALSE(handle->closing());

    loop->run();

    ASSERT_TRUE(checkIdleEvent);
}

TEST(Idle, InitReturnsZero) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->uninitialized_resource<uvw::idle_handle>();

    bool checkIdleEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::idle_event>([&checkIdleEvent](const auto &, auto &hndl) {
        checkIdleEvent = true;

        ASSERT_EQ(0, hndl.stop());

        hndl.close();
    });

    ASSERT_EQ(0, handle->init());
    ASSERT_FALSE(handle->active());

    ASSERT_EQ(0, handle->start());
    ASSERT_TRUE(handle->active());

    loop->run();

    ASSERT_TRUE(checkIdleEvent);
}

TEST(Idle, StopBeforeStart) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::idle_handle>();

    bool checkIdleEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::idle_event>([&checkIdleEvent](const auto &, auto &hndl) {
        checkIdleEvent = true;

        hndl.close();
    });

    ASSERT_FALSE(handle->active());

    ASSERT_EQ(0, handle->stop());
    ASSERT_FALSE(handle->active());

    ASSERT_EQ(0, handle->start());
    ASSERT_TRUE(handle->active());

    loop->run();

    ASSERT_TRUE(checkIdleEvent);
}

TEST(Idle, ReferenceAndUnreference) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::idle_handle>();

    bool checkIdleEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::idle_event>([&checkIdleEvent](const auto &, auto &hndl) {
        checkIdleEvent = true;

        ASSERT_TRUE(hndl.referenced());

        hndl.unreference();
        ASSERT_FALSE(hndl.referenced());

        hndl.reference();
        ASSERT_TRUE(hndl.referenced());

        ASSERT_EQ(0, hndl.stop());

        hndl.close();
    });

    ASSERT_EQ(0, handle->start());
    ASSERT_TRUE(handle->referenced());

    loop->run();

    ASSERT_TRUE(checkIdleEvent);
}

TEST(Idle, Fake) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::idle_handle>();

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handle->on<uvw::idle_event>([](auto &&...) { FAIL(); });

    handle->start();
    handle->close();

    ASSERT_FALSE(handle->active());
    ASSERT_TRUE(handle->closing());

    loop->run();
}
