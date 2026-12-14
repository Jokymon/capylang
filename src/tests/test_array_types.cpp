#include "../symbol.hpp"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("array types are identified by element type and length", "[types][arrays]")
{
    context ctx;
    const auto u32 = ctx.intern_primitive(primitive_type::U32);
    const auto u8 = ctx.intern_primitive(primitive_type::U8);

    const auto three_u32 = ctx.intern(array_type{u32, 3});
    REQUIRE(ctx.intern(array_type{u32, 3}) == three_u32);
    REQUIRE(ctx.intern(array_type{u32, 5}) != three_u32);
    REQUIRE(ctx.intern(array_type{u8, 3}) != three_u32);
}

TEST_CASE("array types and pointers to arrays remain distinct", "[types][arrays]")
{
    context ctx;
    const auto u32 = ctx.intern_primitive(primitive_type::U32);
    const auto array = ctx.intern(array_type{u32, 3});
    const auto pointer = ctx.intern(pointer_type{array});

    REQUIRE(ctx.is_array_type(array));
    REQUIRE_FALSE(ctx.is_array_type(pointer));
    REQUIRE_FALSE(ctx.is_array_type(u32));
    REQUIRE(ctx.is_pointer_type(pointer));
    REQUIRE(ctx.derefed_type(pointer) == array);
    REQUIRE(ctx.intern(pointer_type{array}) == pointer);
}
