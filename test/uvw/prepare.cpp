#include <gtest/gtest.h>
#include <uvw/prepare.h>

TEST(Prepare, StartAndStop) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::prepare_handle>();

    bool checkPrepareEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handle->on<uvw::prepare_event>([&checkPrepareEvent](const auto &, auto &hndl) {
        ASSERT_FALSE(checkPrepareEvent);

        checkPrepareEvent = true;

        ASSERT_EQ(0, hndl.stop());

        hndl.close();

        ASSERT_TRUE(hndl.closing());
    });

    ASSERT_EQ(0, handle->start());
    ASSERT_TRUE(handle->active());
    ASSERT_FALSE(handle->closing());

    loop->run();

    ASSERT_TRUE(checkPrepareEvent);
}

TEST(Prepare, InitReturnsZero) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->uninitialized_resource<uvw::prepare_handle>();

    ASSERT_EQ(0, handle->init());

    bool checkPrepareEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handle->on<uvw::prepare_event>([&checkPrepareEvent](const auto &, auto &hndl) {
        checkPrepareEvent = true;

        ASSERT_EQ(0, hndl.stop());

        hndl.close();
    });

    ASSERT_EQ(0, handle->start());

    loop->run();

    ASSERT_TRUE(checkPrepareEvent);

    // this forces an internal call to the close callback
    // (possible leak detected by valgrind otherwise)
    loop->run();
}

TEST(Prepare, Fake) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::prepare_handle>();

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handle->on<uvw::prepare_event>([](auto &&...) { FAIL(); });

    handle->start();
    handle->close();

    ASSERT_FALSE(handle->active());
    ASSERT_TRUE(handle->closing());

    loop->run();
}
