/*
 * Copyright � 2021 Jorgen Lind
 *
 * Permission to use, copy, modify, distribute, and sell this software and its
 * documentation for any purpose is hereby granted without fee, provided that
 * the above copyright notice appear in all copies and that both that copyright
 * notice and this permission notice appear in supporting documentation, and
 * that the name of the copyright holders not be used in advertising or
 * publicity pertaining to distribution of the software without specific,
 * written prior permission.  The copyright holders make no representations
 * about the suitability of this software for any purpose.  It is provided "as
 * is" without express or implied warranty.
 *
 * THE COPYRIGHT HOLDERS DISCLAIM ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
 * INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO
 * EVENT SHALL THE COPYRIGHT HOLDERS BE LIABLE FOR ANY SPECIAL, INDIRECT OR
 * CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE,
 * DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
 * TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE
 * OF THIS SOFTWARE.
 */

#define JS_STL_MAP
#include <json_struct/json_struct.h>

#include "catch2/catch.hpp"

namespace
{

static const char json_data1[] = R"json({
  "One": "foo / bar",
  "Two": "foo \/ bar"
})json";

struct Struct
{
  std::string One;
  std::string Two;
  JS_OBJ(One, Two);
};

TEST_CASE("test_forward_slash", "[json_struct][escape]")
{
  JS::ParseContext context(json_data1);
  Struct substruct;
  auto error = context.parseTo(substruct);

  REQUIRE(error == JS::Error::NoError);
  REQUIRE(substruct.One == "foo / bar");
  REQUIRE(substruct.Two == "foo / bar");

  std::string out = JS::serializeStruct(substruct);

  Struct second_struct;
  JS::ParseContext context2(out);
  error = context2.parseTo(second_struct);
  REQUIRE(error == JS::Error::NoError);
  REQUIRE(substruct.One == second_struct.One);
  REQUIRE(substruct.Two == second_struct.Two);


}

struct Text
{
  std::string text;
  JS_OBJ(text);
};

TEST_CASE("control_characters_are_escaped", "[json_struct][escape]")
{
  Text in;
  for (int c = 0; c < 0x20; c++)
    in.text.push_back(char(c));
  in.text += "\x7f\"\\/";

  std::string out = JS::serializeStruct(in, JS::SerializerOptions(JS::SerializerOptions::Compact));
  REQUIRE(out == "{\"text\":\"\\u0000\\u0001\\u0002\\u0003\\u0004\\u0005\\u0006\\u0007\\b\\t\\n\\u000b\\f\\r\\u000e\\u000f"
                 "\\u0010\\u0011\\u0012\\u0013\\u0014\\u0015\\u0016\\u0017\\u0018\\u0019\\u001a\\u001b\\u001c\\u001d"
                 "\\u001e\\u001f\x7f\\\"\\\\/\"}");

  Text back;
  JS::ParseContext context(out);
  REQUIRE(context.parseTo(back) == JS::Error::NoError);
  REQUIRE(back.text == in.text);
}

struct Keys
{
  std::map<std::string, int> keys;
  JS_OBJ(keys);
};

TEST_CASE("map_keys_are_escaped_and_unescaped", "[json_struct][escape]")
{
  Keys in;
  in.keys["quote\"key"] = 1;
  in.keys["back\\slash"] = 2;
  in.keys["line\nbreak"] = 3;
  in.keys[std::string("nul\0key", 7)] = 4;

  std::string out = JS::serializeStruct(in, JS::SerializerOptions(JS::SerializerOptions::Compact));
  REQUIRE(out == "{\"keys\":{\"back\\\\slash\":2,\"line\\nbreak\":3,\"nul\\u0000key\":4,\"quote\\\"key\":1}}");

  Keys back;
  JS::ParseContext context(out);
  REQUIRE(context.parseTo(back) == JS::Error::NoError);
  REQUIRE(back.keys == in.keys);
}

TEST_CASE("empty_map_key_is_written", "[json_struct][escape]")
{
  Keys in;
  in.keys[""] = 1;
  in.keys["z"] = 2;

  std::string out = JS::serializeStruct(in, JS::SerializerOptions(JS::SerializerOptions::Compact));
  REQUIRE(out == "{\"keys\":{\"\":1,\"z\":2}}");

  Keys back;
  JS::ParseContext context(out);
  REQUIRE(context.parseTo(back) == JS::Error::NoError);
  REQUIRE(back.keys == in.keys);

  std::string pretty = JS::serializeStruct(in);
  Keys back_from_pretty;
  JS::ParseContext pretty_context(pretty);
  REQUIRE(pretty_context.parseTo(back_from_pretty) == JS::Error::NoError);
  REQUIRE(back_from_pretty.keys == in.keys);
}
} // namespace
