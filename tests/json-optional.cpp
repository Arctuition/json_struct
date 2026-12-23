#include <json_struct/json_struct.h>
#ifdef JS_STD_OPTIONAL
#include <optional>
#endif
#include "catch2/catch.hpp"

namespace
{
struct SmallStructWithoutOptional
{
  int a;
  float b = 2.2f;
  std::string d;

  JS_OBJ(a, b, d);
};

#ifdef JS_STD_OPTIONAL
struct SmallStructStd
{
  int a;
  std::optional<float> b = 2.2f;
  std::optional<std::string> c;
  std::optional<std::string> d;

  JS_OBJ(a, b, c, d);
};
#endif

const char json[] = R"json(
{
  "a": 1,
  "b": 2.2,
  "c": "hello world"
}
)json";

TEST_CASE("test_optional", "[json_struct]")
{
  {
    JS::ParseContext context(json);
    context.allow_unasigned_required_members = false;
    SmallStructWithoutOptional data;
    auto error = context.parseTo(data);
    REQUIRE(error != JS::Error::NoError);
  }
#ifdef JS_STD_OPTIONAL
  {
    JS::ParseContext context(json);
    context.allow_unasigned_required_members = false;
    SmallStructStd data;
    auto error = context.parseTo(data);
    REQUIRE(error == JS::Error::NoError);
    REQUIRE(context.error == JS::Error::NoError);
    REQUIRE(data.a == 1);
    REQUIRE(data.b.value() > 2.199);
    REQUIRE(data.b.value() < 2.201);
    REQUIRE(data.c.value() == "hello world");
  }
#endif
}

#ifdef JS_STD_OPTIONAL
struct OptionalNumbers
{
  std::optional<double> d = 1.0;
  std::optional<float> f = 1.0f;
  JS_OBJ(d, f);
};

struct PlainNumbers
{
  double d = 1.0;
  float f = 1.0f;
  JS_OBJ(d, f);
};

TEST_CASE("null_into_floating_point", "[json_struct][optional]")
{
  // A number that is not finite is written as null, which an optional number
  // reads as empty; a plain number has no value to take from it.
  OptionalNumbers in;
  in.d = std::numeric_limits<double>::quiet_NaN();
  in.f = std::numeric_limits<float>::infinity();
  std::string out = JS::serializeStruct(in, JS::SerializerOptions(JS::SerializerOptions::Compact));
  REQUIRE(out == "{\"d\":null,\"f\":null}");

  OptionalNumbers back;
  JS::ParseContext context(out);
  REQUIRE(context.parseTo(back) == JS::Error::NoError);
  REQUIRE(!back.d.has_value());
  REQUIRE(!back.f.has_value());

  PlainNumbers plain;
  JS::ParseContext plain_double("{\"d\":null}");
  REQUIRE(plain_double.parseTo(plain) == JS::Error::FailedToParseDouble);
  JS::ParseContext plain_float("{\"f\":null}");
  REQUIRE(plain_float.parseTo(plain) == JS::Error::FailedToParseFloat);
}
#endif
} // namespace
