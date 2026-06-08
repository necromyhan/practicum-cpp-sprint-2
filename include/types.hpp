#pragma once

#include <string>
#include <tuple>
#include <utility>

namespace stdx::details {

// Класс для хранения ошибки неуспешного сканирования

struct scan_error {
    std::string message;
};

// Шаблонный класс для хранения результатов успешного сканирования

template <typename... Ts>
struct scan_result {
    std::tuple<Ts...> data;

    constexpr const std::tuple<Ts...> &values() const & noexcept { return data; }
    constexpr std::tuple<Ts...> &values() & noexcept { return data; }
    constexpr std::tuple<Ts...> &&values() && noexcept { return std::move(data); }
};

}  // namespace stdx::details
