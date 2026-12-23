/*
 * Regression tests for correctness bugs found during the optimization/bug hunt.
 */

#include <json_struct/json_struct.h>

#include "catch2/catch.hpp"

#include <cmath>
#include <limits>

namespace
{

struct IntBox
{
  int x = -1;
  JS_OBJ(x);
};

TEST_CASE("integer_takes_the_number_a_token_starts_with", "[json_struct][number]")
{
  // An integer member reads the number at the start of its token, a string's
  // included, and the rest of the token is not looked at: one odd value does
  // not fail the whole struct.
  const struct
  {
    const char *value;
    int expected;
  } read[] = {
    {"\"12\"", 12},  {"\"12abc\"", 12}, {"\"12 \"", 12}, {"\" 12\"", 12}, {"\"12.50\"", 12}, {"12.0", 12},
    {"12.5", 12},    {"1e3", 1000},     {"100", 100},     {"1e2", 100},     {"1e2e3", 100},     {"12-3", 12},
  };
  for (const auto &entry : read)
  {
    const std::string json = std::string("{\"x\": ") + entry.value + "}";
    JS::ParseContext c(json);
    IntBox b;
    REQUIRE(c.parseTo(b) == JS::Error::NoError);
    REQUIRE(b.x == entry.expected);
  }
  for (const char *value : {"\"\"", "\"+5\"", "null"})
  {
    const std::string json = std::string("{\"x\": ") + value + "}";
    JS::ParseContext c(json);
    IntBox b;
    REQUIRE(c.parseTo(b) == JS::Error::FailedToParseInt);
  }
}

struct DoubleBox
{
  double d = 0.0;
  JS_OBJ(d);
};

struct FloatBox
{
  float f = 0.0f;
  JS_OBJ(f);
};

TEST_CASE("nonfinite_serializes_as_valid_json", "[json_struct][number]")
{
  {
    DoubleBox b;
    b.d = std::numeric_limits<double>::quiet_NaN();
    std::string out = JS::serializeStruct(b);
    REQUIRE(out.find("nan") == std::string::npos);
    REQUIRE(out.find("null") != std::string::npos);
    // The emitted document must be valid JSON (previously it was the bare token
    // "nan"). A plain double field cannot absorb null, so tokenize-verify that the
    // output is structurally well-formed instead of round-tripping into a double.
    JS::Tokenizer tok;
    tok.addData(out.c_str(), out.size());
    JS::Token token;
    JS::Error e = JS::Error::NoError;
    do
    {
      e = tok.nextToken(token);
    } while (e == JS::Error::NoError && token.value_type != JS::Type::ObjectEnd);
    REQUIRE(e == JS::Error::NoError);
    REQUIRE(token.value_type == JS::Type::ObjectEnd);
  }
  {
    DoubleBox b;
    b.d = std::numeric_limits<double>::infinity();
    std::string out = JS::serializeStruct(b);
    REQUIRE(out.find("inf") == std::string::npos);
    REQUIRE(out.find("null") != std::string::npos);
  }
  {
    FloatBox b;
    b.f = -std::numeric_limits<float>::infinity();
    std::string out = JS::serializeStruct(b);
    REQUIRE(out.find("inf") == std::string::npos);
    REQUIRE(out.find("null") != std::string::npos);
  }
}

struct MultiInt
{
  int a = 0;
  int b = 0;
  int c = 0;
  JS_OBJ(a, b, c);
};

TEST_CASE("pretty_skip_delimiter_omits_comma", "[serializer]")
{
  MultiInt m;
  m.a = 1;
  m.b = 2;
  m.c = 3;
  JS::SerializerOptions opts(JS::SerializerOptions::Pretty);
  opts.skipDelimiter(true);
  std::string out = JS::serializeStruct(m, opts);
  // The Pretty shortcut path must honor skipDelimiter: no separating commas.
  REQUIRE(out.find(',') == std::string::npos);
}

} // namespace
