#include <gtest/gtest.h>
#include <uvw/timer.h>

TEST(Timer, StartAndStop) {
    auto loop = uvw::loop::get_default();
    auto handleNoRepeat = loop->resource<uvw::timer_handle>();
    auto handleRepeat = loop->resource<uvw::timer_handle>();

    bool checkTimerNoRepeatEvent = false;
    bool checkTimerRepeatEvent = false;

    handleNoRepeat->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handleRepeat->on<uvw::error_event>([](auto &&...) { FAIL(); });

    handleNoRepeat->on<uvw::timer_event>([&checkTimerNoRepeatEvent](const auto &, auto &handle) {
        ASSERT_FALSE(checkTimerNoRepeatEvent);

        checkTimerNoRepeatEvent = true;

        ASSERT_EQ(0, handle.stop());

        handle.close();

        ASSERT_TRUE(handle.closing());
    });

    handleRepeat->on<uvw::timer_event>([&checkTimerRepeatEvent](const auto &, auto &handle) {
        if(checkTimerRepeatEvent) {
            ASSERT_EQ(0, handle.stop());

            handle.close();

            ASSERT_TRUE(handle.closing());
        } else {
            checkTimerRepeatEvent = true;
            ASSERT_FALSE(handle.closing());
        }
    });

    ASSERT_EQ(0, handleNoRepeat->start(uvw::timer_handle::time{0}, uvw::timer_handle::time{0}));
    ASSERT_EQ(0, handleRepeat->start(uvw::timer_handle::time{0}, uvw::timer_handle::time{1}));

    ASSERT_TRUE(handleNoRepeat->active());
    ASSERT_FALSE(handleNoRepeat->closing());

    ASSERT_TRUE(handleRepeat->active());
    ASSERT_FALSE(handleRepeat->closing());

    loop->run();

    ASSERT_TRUE(checkTimerNoRepeatEvent);
    ASSERT_TRUE(checkTimerRepeatEvent);
}

TEST(Timer, Again) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::timer_handle>();

    bool checkTimerEvent = false;

    handle->on<uvw::error_event>([](const auto &, auto &) { FAIL(); });

    handle->on<uvw::timer_event>([&checkTimerEvent](const auto &, auto &hndl) {
        static bool guard = false;

        if(guard) {
            hndl.stop();
            hndl.close();
            checkTimerEvent = true;
            ASSERT_TRUE(hndl.closing());
        } else {
            guard = true;
            ASSERT_EQ(0, hndl.again());
            ASSERT_EQ(hndl.repeat(), uvw::timer_handle::time{1});
            ASSERT_FALSE(hndl.closing());
        }
    });

    ASSERT_NE(0, handle->again());
    ASSERT_FALSE(handle->active());

    handle->start(uvw::timer_handle::time{0}, uvw::timer_handle::time{1});

    ASSERT_TRUE(handle->active());
    ASSERT_FALSE(handle->closing());

    loop->run();

    ASSERT_TRUE(checkTimerEvent);

    handle->close();

    ASSERT_FALSE(handle->active());
    ASSERT_TRUE(handle->closing());

    ASSERT_NE(0, handle->start(uvw::timer_handle::time{0}, uvw::timer_handle::time{1}));
}

TEST(Timer, InitReturnsZero) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->uninitialized_resource<uvw::timer_handle>();

    ASSERT_EQ(0, handle->init());

    bool checkTimerEvent = false;

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handle->on<uvw::timer_event>([&checkTimerEvent](const auto &, auto &) { checkTimerEvent = true; });

    ASSERT_EQ(0, handle->start(uvw::timer_handle::time{1}, uvw::timer_handle::time{0}));

    loop->run();

    ASSERT_TRUE(checkTimerEvent);

    handle->close();

    // this forces an internal call to the close callback
    // (possible leak detected by valgrind otherwise)
    loop->run();
}

TEST(Timer, DueInCountsDownToZero) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::timer_handle>();
    auto guard = loop->resource<uvw::timer_handle>();

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    guard->on<uvw::error_event>([](auto &&...) { FAIL(); });

    bool checkTimerExpired = false;

    guard->on<uvw::timer_event>([&](const auto &, uvw::timer_handle &hndl) {
        // the guard fires before the handle expires: due_in() is still positive
        ASSERT_GT(handle->due_in(), uvw::timer_handle::time{0});
        hndl.close();
        loop->stop();
    });

    handle->on<uvw::timer_event>([&](const auto &, uvw::timer_handle &hndl) {
        checkTimerExpired = true;

        // a non-repeating timer is stopped before its callback: it expired
        ASSERT_EQ(uvw::timer_handle::time{0}, hndl.due_in());

        hndl.close();
    });

    ASSERT_EQ(0, handle->start(uvw::timer_handle::time{100}, uvw::timer_handle::time{0}));
    ASSERT_EQ(0, guard->start(uvw::timer_handle::time{0}, uvw::timer_handle::time{0}));

    loop->run();

    // the loop stopped on the guard: the handle is still waiting
    ASSERT_FALSE(checkTimerExpired);

    loop->run();

    ASSERT_TRUE(checkTimerExpired);

    // this forces an internal call to the close callbacks
    // (possible leak detected by valgrind otherwise)
    loop->run();
}

TEST(Timer, Repeat) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::timer_handle>();

    ASSERT_NO_THROW(handle->repeat(uvw::timer_handle::time{42}));
    ASSERT_EQ(handle->repeat(), uvw::timer_handle::time{42});
    ASSERT_NO_THROW(handle->close());

    // this forces an internal call to the close callback
    // (possible leak detected by valgrind otherwise)
    loop->run();
}

TEST(Timer, Fake) {
    auto loop = uvw::loop::get_default();
    auto handle = loop->resource<uvw::timer_handle>();

    handle->on<uvw::error_event>([](auto &&...) { FAIL(); });
    handle->on<uvw::timer_event>([](auto &&...) { FAIL(); });

    handle->start(uvw::timer_handle::time{0}, uvw::timer_handle::time{0});
    handle->close();

    ASSERT_FALSE(handle->active());
    ASSERT_TRUE(handle->closing());

    loop->run();
}

TEST(Timer, BaseHandleWalk) {
    auto loop = uvw::loop::get_default();
    auto timer = loop->resource<uvw::timer_handle>();

    timer->on<uvw::timer_event>([](const auto &, uvw::timer_handle &handle) {
        handle.parent().walk(uvw::overloaded{[](uvw::timer_handle &elem) { elem.close(); }, [](auto &&) {}});
    });

    timer->start(uvw::timer_handle::time{3}, uvw::timer_handle::time{3});
    loop->run();
}
