#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

// здесь ваш код

// Функция для парсинга значения с учетом спецификатора формата
template <typename T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    using CleanT = std::remove_cvref_t<T>;

    if constexpr (std::is_integral_v<CleanT> && std::is_signed_v<CleanT>) {
        // Ожидаем пустой спецификатор или "%d" для знаковых целых чисел
        if (fmt != "" && fmt != "%d") {
            return std::unexpected(scan_error{"Invalid format specifier for signed integral type"});
        }
    } else if constexpr (std::is_integral_v<CleanT> && std::is_unsigned_v<CleanT>) {
        // Ожидаем пустой спецификатор или "%u" для натуральных (беззнаковых) чисел
        if (fmt != "" && fmt != "%u") {
            return std::unexpected(scan_error{"Invalid format specifier for unsigned integral type"});
        }
    } else if constexpr (std::is_floating_point_v<CleanT>) {
        // Ожидаем пустой спецификатор или "%f" для плавающих точек
        if (fmt != "" && fmt != "%f") {
            return std::unexpected(scan_error{"Invalid format specifier for floating point type"});
        }
    } else if constexpr (std::is_same_v<CleanT, std::string> || std::is_same_v<CleanT, std::string_view>) {
        // Ожидаем пустой спецификатор или "%s" для строк и string_view
        if (fmt != "" && fmt != "%s") {
            return std::unexpected(scan_error{"Invalid format specifier for string type"});
        }
    } else {
        return std::unexpected(scan_error{"Unsupported type for scanning"});
    }
}

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

}  // namespace stdx::details