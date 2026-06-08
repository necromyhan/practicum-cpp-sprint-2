#include "scan.hpp"
#include <cstdint>
#include <gtest/gtest.h>
#include <string>
#include <string_view>

// Успешный парсинг всех базовых типов со спецификаторами по умолчанию "{}"
TEST(ScanTest, ValidDefaultSpecifiers) {
    auto result = stdx::scan<int32_t, uint64_t, double, std::string, std::string_view>(
        "-2026 1234567890123 3.14159 text view", "{} {} {} {} {}");

    ASSERT_TRUE(result.has_value());

    auto &[i32, u64, dbl, str, sv] = result.value().values();
    EXPECT_EQ(i32, -2026);
    EXPECT_EQ(u64, 1234567890123ULL);
    EXPECT_DOUBLE_EQ(dbl, 3.14159);
    EXPECT_EQ(str, "text");
    EXPECT_EQ(sv, "view");
}

// Успешный парсинг с явным указанием спецификаторов {%d}, {%u}, {%f}, {%s}
TEST(ScanTest, ValidExplicitSpecifiers) {
    auto result = stdx::scan<int16_t, uint32_t, float, std::string>("-500 4000000 0.25 hello", "{%d} {%u} {%f} {%s}");

    ASSERT_TRUE(result.has_value());

    auto [i16, u32, flt, str] = result.value().values();
    EXPECT_EQ(i16, -500);
    EXPECT_EQ(u32, 4000000U);
    EXPECT_FLOAT_EQ(flt, 0.25f);
    EXPECT_EQ(str, "hello");
}
// Успешный парсинг фиксированной ширины int8_t
TEST(ScanTest, ValidInt8) {
    auto resultMin = stdx::scan<int8_t>("-128", "{%d}");
    auto resultMax = stdx::scan<int8_t>("127", "{}");

    ASSERT_TRUE(resultMin.has_value());
    ASSERT_TRUE(resultMax.has_value());

    EXPECT_EQ(std::get<0>(resultMin.value().values()), -128);
    EXPECT_EQ(std::get<0>(resultMax.value().values()), 127);
}

// Успешный парсинг фиксированной ширины uint8_t
TEST(ScanTest, ValidUint8) {
    auto resultZero = stdx::scan<uint8_t>("0", "{%u}");
    auto resultMax = stdx::scan<uint8_t>("255", "{}");

    ASSERT_TRUE(resultZero.has_value());
    ASSERT_TRUE(resultMax.has_value());

    EXPECT_EQ(std::get<0>(resultZero.value().values()), 0);
    EXPECT_EQ(std::get<0>(resultMax.value().values()), 255);
}

// Успешный парсинг для const и volatile типов данных
TEST(ScanTest, ValidCvQualifiedTypes) {
    auto result =
        stdx::scan<const int32_t, const volatile double, const std::string_view>("777 9.99 permanent", "{} {} {}");

    ASSERT_TRUE(result.has_value());

    auto [i, d, sv] = result.value().values();
    EXPECT_EQ(i, 777);
    EXPECT_DOUBLE_EQ(d, 9.99);
    EXPECT_EQ(sv, "permanent");
}

// Успешный парсинг сложного статического текста вокруг плейсхолдеров
TEST(ScanTest, ValidComplexStaticText) {
    auto result = stdx::scan<int32_t, std::string>("GET /index.html HTTP/1.1 Status: 200 OK",
                                                   "GET /index.html HTTP/1.1 Status: {} {}");

    ASSERT_TRUE(result.has_value());

    auto [status_code_int, status_code_str] = result.value().values();
    EXPECT_EQ(status_code_int, 200);
    EXPECT_EQ(status_code_str, "OK");
}

// Успешный парсинг пустой строки в качестве значения для std::string и std::string_view
TEST(ScanTest, ValidEmptyString) {
    auto result = stdx::scan<std::string, std::string_view>("<><>", "<{}><{}>");

    ASSERT_TRUE(result.has_value());

    auto [str, sv] = result.value().values();
    EXPECT_TRUE(str.empty());
    EXPECT_TRUE(sv.empty());
}

// Ошибка: Использование {%u} для знакового типа
TEST(ScanTest, ErrorUnsignedSpecifierForSignedType) {
    auto result = stdx::scan<int32_t>("100", "{%u}");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Invalid format specifier for signed integral type");
}

// Ошибка: Использование {%d} для беззнакового типа
TEST(ScanTest, ErrorSignedSpecifierForUnsignedType) {
    auto result = stdx::scan<uint32_t>("100", "{%d}");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Invalid format specifier for unsigned integral type");
}

// Ошибка: Использование {%f} для строк или {%s} для чисел
TEST(ScanTest, ErrorTypeAndSpecifierMismatch) {
    auto resultFloatStr = stdx::scan<float>("3.14", "{%s}");
    auto resultStrFloat = stdx::scan<std::string>("hello", "{%f}");

    ASSERT_FALSE(resultFloatStr.has_value());
    ASSERT_FALSE(resultStrFloat.has_value());
    EXPECT_EQ(resultFloatStr.error().message, "Invalid format specifier for floating point type");
    EXPECT_EQ(resultStrFloat.error().message, "Invalid format specifier for string type");
}

// Ошибка: Несовпадение статического текста в начале строк
TEST(ScanTest, ErrorStaticTextMismatchStart) {
    auto result = stdx::scan<int32_t>("Weight: 80", "Age: {}");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unformatted text in input and format string are different");
}

// Ошибка: Несовпадение статического текста в конце строк
TEST(ScanTest, ErrorStaticTextMismatchEnd) {
    auto result = stdx::scan<int32_t>("100 USD", "{} EUR");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unformatted text in input and format string are different");
}

// Ошибка: Количество переданных типов не совпадает со строкой формата
TEST(ScanTest, ErrorCountMismatch) {
    auto resultTooFew = stdx::scan<int32_t>("10 20", "{} {} {}");

    ASSERT_FALSE(resultTooFew.has_value());
    EXPECT_EQ(resultTooFew.error().message, "Unformatted text in input and format string are different");
}

// Ошибка: Выход за границы диапазона для int8_t
TEST(ScanTest, ErrorInt8Overflow) {
    auto result = stdx::scan<int8_t>("128", "{%d}");  // Максимум для int8_t это 127

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range for signed 8-bit integral");
}

// Ошибка: Выход за границы диапазона для uint8_t
TEST(ScanTest, ErrorUint8Underflow) {
    auto result = stdx::scan<uint8_t>("-1", "{%u}");  // Беззнаковое число не может быть отрицательным

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Failed to parse unsigned 8-bit integral value");
}

// Ошибка: Некорректный синтаксис числа с плавающей точкой в данных
TEST(ScanTest, ErrorInvalidFloatData) {
    auto result = stdx::scan<double>("3.14abc", "{%f}");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Failed to parse floating point value");
}

// Ошибка: Попытка распарсить нечисловые символы в целое число
TEST(ScanTest, ErrorInvalidIntData) {
    auto result = stdx::scan<int32_t>("xyz", "{%d}");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Failed to parse signed integral value");
}