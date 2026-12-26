#include <cerrno>
#include <type_traits>
#include <gtest/gtest.h>
#include <uvw/emitter.h>

struct FakeEvent {};

struct TestEmitter: uvw::emitter<TestEmitter, FakeEvent> {
    void emit() {
        publish(FakeEvent{});
    }
};

TEST(ErrorEvent, Functionalities) {
    auto ecode = static_cast<std::underlying_type_t<uv_errno_t>>(UV_EADDRINUSE);

    const uvw::error_event event{ecode};

    ASSERT_EQ(ecode, uvw::error_event::translate(ecode));
    ASSERT_NE(event.what(), nullptr);
    ASSERT_NE(event.name(), nullptr);
    ASSERT_EQ(event.code(), ecode);

    ASSERT_FALSE(static_cast<bool>(uvw::error_event{0}));
    ASSERT_TRUE(static_cast<bool>(uvw::error_event{ecode}));
    ASSERT_TRUE(static_cast<bool>(uvw::error_event{uvw::error_event::translate(ENOENT)}));

    ASSERT_EQ(uvw::error_event{static_cast<short>(1)}.code(), 1);
    ASSERT_EQ(uvw::error_event{static_cast<unsigned>(1)}.code(), 1);
    ASSERT_EQ(uvw::error_event{1L}.code(), 1);

    static_assert(std::is_constructible_v<uvw::error_event, int>);
    static_assert(!std::is_constructible_v<uvw::error_event, float>);
    static_assert(!std::is_constructible_v<uvw::error_event, double>);

    constexpr int unknown = 1234567;
    ASSERT_EQ(uvw::error_event::translate(unknown), uv_translate_sys_error(unknown));

    const uvw::error_event bogus{-1};
    ASSERT_NE(bogus.what(), nullptr);
    ASSERT_NE(bogus.name(), nullptr);
}

TEST(Emitter, Functionalities) {
    TestEmitter emitter{};

    ASSERT_NO_THROW(emitter.emit());

    emitter.on<uvw::error_event>([](const auto &, auto &) {});

    ASSERT_TRUE(emitter.has<uvw::error_event>());
    ASSERT_FALSE(emitter.has<FakeEvent>());

    emitter.reset<FakeEvent>();

    ASSERT_TRUE(emitter.has<uvw::error_event>());
    ASSERT_FALSE(emitter.has<FakeEvent>());

    emitter.reset<uvw::error_event>();

    ASSERT_FALSE(emitter.has<uvw::error_event>());
    ASSERT_FALSE(emitter.has<FakeEvent>());

    bool sentinel = false;
    emitter.on<uvw::error_event>([](const auto &, auto &) {});
    emitter.on<FakeEvent>([&](const auto &, auto &) { sentinel = true; });

    ASSERT_FALSE(sentinel);
    ASSERT_TRUE(emitter.has<uvw::error_event>());
    ASSERT_TRUE(emitter.has<FakeEvent>());

    emitter.emit();

    ASSERT_TRUE(sentinel);
    ASSERT_TRUE(emitter.has<uvw::error_event>());
    ASSERT_TRUE(emitter.has<FakeEvent>());

    emitter.reset();

    ASSERT_FALSE(emitter.has<uvw::error_event>());
    ASSERT_FALSE(emitter.has<FakeEvent>());
}
