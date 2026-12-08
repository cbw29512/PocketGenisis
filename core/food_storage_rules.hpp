#pragma once
namespace genesis::storage::rules {
inline constexpr unsigned capacity=64,local_surplus=24;
inline constexpr unsigned portions_per_day=3,coverage_days=2;
inline constexpr unsigned coverage=portions_per_day*coverage_days;
}
