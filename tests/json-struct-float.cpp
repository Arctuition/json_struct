/*
 * Copyright © 2021 Jorgen Lind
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

#include <json_struct/json_struct.h>

#include "catch2/catch.hpp"

namespace
{
const char json_data[] = R"json(
{
"num1": 32587.403333333333333333,
"num2": 32587.403333333333333333
}
)json";

struct Json1
{
  float num1;
  double num2;

  JS_OBJ(num1, num2);
};

TEST_CASE("json_struct_float", "[json_struct][float]")
{
  JS::ParseContext context(json_data);
  Json1 json;
  auto error = context.parseTo(json);
  REQUIRE(error == JS::Error::NoError);
  REQUIRE(json.num1 == 32587.403333333333333333f);
  REQUIRE(json.num2 == 32587.403333333333333333);
  // context.parseTo(missing);
  // std::string out = JS::serializeStruct(missing);
}

struct Numbers
{
  double d = -1;
  float f = -1;
  JS_OBJ(d, f);
};

static Numbers parseNumbers(const std::string &number)
{
  std::string json = "{\"d\":" + number + ",\"f\":" + number + "}";
  JS::ParseContext context(json);
  Numbers numbers;
  REQUIRE(context.parseTo(numbers) == JS::Error::NoError);
  return numbers;
}

TEST_CASE("leading_zero_digits", "[json_struct][float]")
{
  // Nineteen zero digits once filled the significand with nothing but zeros,
  // and the next digit divided by it.
  REQUIRE(parseNumbers("0.0000000000000000000").d == 0.0);
  REQUIRE(parseNumbers("0.00000000000000000000000").f == 0.0f);
  REQUIRE(parseNumbers("00000000000000000000").d == 0.0);
  REQUIRE(parseNumbers("0.0000000000000000005").d == 5e-19);
  REQUIRE(parseNumbers("0.0000000000000000005").f == 5e-19f);
  REQUIRE(parseNumbers("-0.000000000000000000000012345").d == -1.2345e-23);
  REQUIRE(parseNumbers("0.0000000000000000000000000000000000000001e40").d == 1.0);
  REQUIRE(parseNumbers("0.00012345678901234567890").d == 0.00012345678901234567890);
}

TEST_CASE("twenty_or_more_digits_before_the_point", "[json_struct][float]")
{
  REQUIRE(parseNumbers("100000000000000000000").d == 1e20);
  REQUIRE(parseNumbers("18446744073709551616").d == 18446744073709551616.0);
  REQUIRE(parseNumbers("123456789012345678901234").d == 123456789012345678901234.0);
  REQUIRE(parseNumbers("12345678901234567890.5").d == 12345678901234567890.5);
  REQUIRE(parseNumbers("100000000000000000000").f == 1e20f);
  REQUIRE(parseNumbers("1234567890123456789012e-2").d == 12345678901234567890.12);
}
} // namespace
