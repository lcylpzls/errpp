// JSON 线格式测试：用 json++ 回读输出，逐字段核对。

#include "errpp/json.hh"
#include <gtest/gtest.h>

#include <string>

#include "jsonpp.hh"

using errpp::Code;
using errpp::Error;
using errpp::Kind;

namespace {

jsonpp::Document ParseOrDie(const std::string& text) {
  auto doc = jsonpp::Parse(text);
  EXPECT_TRUE(doc.has_value());
  return doc.has_value() ? std::move(*doc) : jsonpp::Document{};
}

constexpr Code kOrderFail{"ORDER_FAIL", "下单失败"};

}  // namespace

TEST(JsonWire, MinimalErrorWritesCodeAndKind) {
  Error e(kOrderFail, Kind::kNotFound);
  const std::string json = errpp::ToJson(e);
  auto doc = ParseOrDie(json);
  ASSERT_TRUE(doc.valid());

  jsonpp::Value root = doc.Root();
  EXPECT_EQ(root["code"].AsString(), std::string_view("ORDER_FAIL"));
  EXPECT_EQ(root["kind"].AsString(), std::string_view("not_found"));
  // 空消息与空字段必须省略，而不是输出空串/空数组。
  EXPECT_FALSE(root["message"].IsValid());
  EXPECT_FALSE(root["fields"].IsValid());
  EXPECT_FALSE(root["cause"].IsValid());
}

TEST(JsonWire, MessageIsIncludedWhenPresent) {
  Error e(kOrderFail, Kind::kInternal, "下单失败");
  auto doc = ParseOrDie(errpp::ToJson(e));
  EXPECT_EQ(doc.Root()["message"].AsString(), std::string_view("下单失败"));
}

TEST(JsonWire, EmptyCodeStillWritten) {
  // code 无 omitempty：空码也要输出空串。
  Error e(Code{}, Kind::kUnknown);
  auto doc = ParseOrDie(errpp::ToJson(e));
  EXPECT_TRUE(doc.Root()["code"].IsValid());
  EXPECT_EQ(doc.Root()["code"].AsString(), std::string_view(""));
}

TEST(JsonWire, FieldsAreKeyValueArray) {
  Error e = Error(kOrderFail, Kind::kInternal, "失败")
                .With("order_id", "10086")
                .With("user", "alice");
  auto doc = ParseOrDie(errpp::ToJson(e));
  jsonpp::Value fields = doc.Root()["fields"];
  ASSERT_TRUE(fields.IsArray());
  ASSERT_EQ(fields.AsArray().size(), std::size_t{2});
  EXPECT_EQ(fields.At(0)["key"].AsString(), std::string_view("order_id"));
  EXPECT_EQ(fields.At(0)["value"].AsString(), std::string_view("10086"));
  EXPECT_EQ(fields.At(1)["key"].AsString(), std::string_view("user"));
}

TEST(JsonWire, CauseIsNestedObject) {
  Error cause(Code{"DB_TIMEOUT"}, Kind::kUnavailable, "数据库超时");
  Error top(kOrderFail, Kind::kInternal, "下单失败");
  auto doc = ParseOrDie(errpp::ToJson(top.WithCause(cause)));

  jsonpp::Value nested = doc.Root()["cause"];
  ASSERT_TRUE(nested.IsObject());
  EXPECT_EQ(nested["code"].AsString(), std::string_view("DB_TIMEOUT"));
  EXPECT_EQ(nested["kind"].AsString(), std::string_view("unavailable"));
  EXPECT_EQ(nested["message"].AsString(), std::string_view("数据库超时"));
}

TEST(JsonWire, DeepCauseChainIsNested) {
  Error a(Code{"A"}, Kind::kInternal);
  Error b(Code{"B"}, Kind::kUnavailable);
  Error c(Code{"C"}, Kind::kNotFound);
  auto doc = ParseOrDie(errpp::ToJson(a.WithCause(b).WithCause(c)));

  jsonpp::Value b_node = doc.Root()["cause"];
  jsonpp::Value c_node = b_node["cause"];
  EXPECT_EQ(b_node["code"].AsString(), std::string_view("B"));
  EXPECT_EQ(c_node["code"].AsString(), std::string_view("C"));
  EXPECT_FALSE(c_node["cause"].IsValid());
}

TEST(JsonWire, InvalidErrorWritesNull) {
  EXPECT_EQ(errpp::ToJson(Error{}), std::string("null"));
}

TEST(JsonWire, JsonIsSingleLine) {
  Error e = Error(kOrderFail, Kind::kInternal, "失败").With("k", "v");
  const std::string json = errpp::ToJson(e);
  EXPECT_TRUE(json.find('\n') == std::string::npos);
}

