#pragma once

#include <expected>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "parse.hpp"
#include "types.hpp"

namespace stdx {

namespace details {

template <typename... Ts, size_t... Is>
std::expected<scan_result<std::remove_cvref_t<Ts>...>, scan_error>
scan_helper(const std::vector<std::string_view> &format_parts, const std::vector<std::string_view> &input_parts,
            std::index_sequence<Is...>) {
    if (format_parts.size() != sizeof...(Ts) || input_parts.size() != sizeof...(Ts)) {
        return std::unexpected(scan_error{"The number of arguments does not match the format placeholders"});
    }

    std::tuple<std::expected<std::remove_cvref_t<Ts>, scan_error>...> parsed_values = {
        parse_value_with_format<Ts>(input_parts[Is], format_parts[Is])...};

    scan_error error_found;
    bool has_error = false;

    (
        [&](const auto &item) {
            if (!has_error && !item.has_value()) {
                error_found = item.error();
                has_error = true;
            }
        }(std::get<Is>(parsed_values)),
        ...);

    if (has_error) {
        return std::unexpected(error_found);
    }

    return scan_result<std::remove_cvref_t<Ts>...>{
        std::tuple<std::remove_cvref_t<Ts>...>{std::move(std::get<Is>(parsed_values).value())...}};
}

}  // namespace details

// Главная шаблонная функция scan
template <typename... Ts>
std::expected<details::scan_result<std::remove_cvref_t<Ts>...>, details::scan_error> scan(std::string_view input,
                                                                                          std::string_view format) {
    auto parse_res = details::parse_sources<Ts...>(input, format);

    if (!parse_res.has_value()) {
        return std::unexpected(parse_res.error());
    }

    const auto &[format_parts, input_parts] = parse_res.value();

    return details::scan_helper<Ts...>(format_parts, input_parts, std::make_index_sequence<sizeof...(Ts)>{});
}

}  // namespace stdx
