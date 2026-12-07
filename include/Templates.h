#ifndef TEMPLATES_H
#define TEMPLATES_H

#include "ConsoleUI.h"
#include "Exceptions.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace supermarket {

/**
 * @brief Safely reads a numeric value of type T from stdin with range validation.
 *
 * Supports integral (except bool) and floating-point types.
 * Delegates to ConsoleUI so invalid inputs retry cleanly and EOF throws InvalidInputException.
 */
template <typename T>
T inputNumber(const std::string& prompt, T minVal, T maxVal) {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>,
                  "inputNumber<T> requires a numeric (non-bool) type");

    if (minVal > maxVal) {
        throw InvalidInputException("无效的数值范围: 最小值大于最大值");
    }

    if constexpr (std::is_integral_v<T>) {
        if constexpr (std::is_same_v<T, int>) {
            return ConsoleUI::inputInt(prompt, minVal, maxVal);
        } else {
            while (true) {
                std::string raw = ConsoleUI::inputString(prompt, false);
                try {
                    std::string s = ConsoleUI::trim(raw);
                    std::size_t pos = 0;
                    if constexpr (std::is_signed_v<T>) {
                        long long val = std::stoll(s, &pos, 10);
                        if (pos == s.size() &&
                            val >= static_cast<long long>(minVal) &&
                            val <= static_cast<long long>(maxVal)) {
                            return static_cast<T>(val);
                        }
                    } else {
                        if (!s.empty() && s[0] == '-') {
                            throw InvalidInputException("无符号整数不能为负数");
                        }
                        unsigned long long val = std::stoull(s, &pos, 10);
                        if (pos == s.size() &&
                            val >= static_cast<unsigned long long>(minVal) &&
                            val <= static_cast<unsigned long long>(maxVal)) {
                            return static_cast<T>(val);
                        }
                    }
                } catch (const std::exception&) {
                    // Fall through to retry message.
                }
                std::cout << "输入无效或超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。\n";
            }
        }
    } else {
        double val = ConsoleUI::inputDouble(prompt,
                                            static_cast<double>(minVal),
                                            static_cast<double>(maxVal));
        return static_cast<T>(val);
    }
}

/**
 * @brief Safely reads a numeric value of type T without explicit range bounds.
 */
template <typename T>
T inputNumber(const std::string& prompt) {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>,
                  "inputNumber<T> requires a numeric (non-bool) type");

    if constexpr (std::is_same_v<T, int>) {
        return ConsoleUI::inputInt(prompt);
    } else if constexpr (std::is_same_v<T, double>) {
        return ConsoleUI::inputDouble(prompt);
    } else {
        return inputNumber<T>(prompt,
                              std::numeric_limits<T>::lowest(),
                              std::numeric_limits<T>::max());
    }
}

/**
 * @brief Generic predicate-based filter over std::vector<T>.
 */
template <typename T, typename Pred>
std::vector<T> filterItems(const std::vector<T>& items, Pred pred) {
    std::vector<T> result;
    result.reserve(items.size());
    std::copy_if(items.begin(), items.end(), std::back_inserter(result), pred);
    return result;
}

/**
 * @brief Reusable generic pagination view for lists of items (products, cart, orders).
 *
 * Page numbers are 1-based when non-empty (0 when empty).
 */
template <typename T>
class PagedView {
public:
    explicit PagedView(std::vector<T> items = {}, std::size_t pageSize = 5)
        : items_(std::move(items)),
          pageSize_(pageSize == 0 ? 1 : pageSize),
          currentPage_(items_.empty() ? 0 : 1) {
        if (pageSize == 0) {
            throw InvalidInputException("每页显示条数必须大于 0");
        }
    }

    void setItems(std::vector<T> items) {
        items_ = std::move(items);
        currentPage_ = items_.empty() ? 0 : 1;
    }

    void setPageSize(std::size_t pageSize) {
        if (pageSize == 0) {
            throw InvalidInputException("每页显示条数必须大于 0");
        }
        pageSize_ = pageSize;
        if (items_.empty()) {
            currentPage_ = 0;
        } else if (currentPage_ == 0) {
            currentPage_ = 1;
        } else {
            std::size_t maxPage = totalPages();
            if (currentPage_ > maxPage) {
                currentPage_ = maxPage;
            }
        }
    }

    std::size_t getPageSize() const noexcept { return pageSize_; }
    std::size_t totalItems() const noexcept { return items_.size(); }
    bool empty() const noexcept { return items_.empty(); }

    std::size_t totalPages() const noexcept {
        if (items_.empty()) {
            return 0;
        }
        return (items_.size() + pageSize_ - 1) / pageSize_;
    }

    std::size_t currentPage() const noexcept { return currentPage_; }

    bool hasPrev() const noexcept { return currentPage_ > 1; }
    bool hasNext() const noexcept { return currentPage_ > 0 && currentPage_ < totalPages(); }

    bool prevPage() noexcept {
        if (!hasPrev()) {
            return false;
        }
        --currentPage_;
        return true;
    }

    bool nextPage() noexcept {
        if (!hasNext()) {
            return false;
        }
        ++currentPage_;
        return true;
    }

    bool goToPage(std::size_t page) noexcept {
        if (page == 0 || page > totalPages()) {
            return false;
        }
        currentPage_ = page;
        return true;
    }

    std::pair<std::size_t, std::size_t> currentRange() const noexcept {
        if (items_.empty() || currentPage_ == 0) {
            return {0, 0};
        }
        std::size_t start = (currentPage_ - 1) * pageSize_;
        std::size_t end = std::min(start + pageSize_, items_.size());
        return {start, end};
    }

    std::vector<T> currentPageItems() const {
        auto [start, end] = currentRange();
        if (start >= end) {
            return {};
        }
        return std::vector<T>(items_.begin() + static_cast<std::ptrdiff_t>(start),
                              items_.begin() + static_cast<std::ptrdiff_t>(end));
    }

    /**
     * @brief Renders the current page using itemRenderer(const T& item, std::size_t oneBasedIndex).
     */
    template <typename ItemRenderer>
    void render(ItemRenderer&& itemRenderer) const {
        if (items_.empty()) {
            std::cout << "(暂无数据)\n";
            return;
        }
        auto [start, end] = currentRange();
        for (std::size_t i = start; i < end; ++i) {
            itemRenderer(items_[i], i + 1);
        }
        std::cout << "--- 第 " << currentPage_ << " / " << totalPages()
                  << " 页 (共 " << items_.size() << " 条) ---\n";
    }

    /**
     * @brief Interactive pagination loop supporting next (n), prev (p), jump (g), and quit (q).
     */
    template <typename ItemRenderer>
    void runInteractive(ItemRenderer&& itemRenderer, const std::string& title = "") {
        if (!title.empty()) {
            ConsoleUI::printHeader(title);
        }
        if (items_.empty()) {
            std::cout << "(暂无数据)\n";
            return;
        }
        while (true) {
            render(itemRenderer);
            if (totalPages() <= 1) {
                break;
            }
            std::cout << "[n]下一页  [p]上一页  [g]跳转页码  [q]退出分页\n";
            char cmd = ConsoleUI::inputChar("请选择分页操作：", false);
            if (cmd == 'n' || cmd == 'N') {
                if (!nextPage()) {
                    std::cout << "已经是最后一页。\n";
                }
            } else if (cmd == 'p' || cmd == 'P') {
                if (!prevPage()) {
                    std::cout << "已经是第一页。\n";
                }
            } else if (cmd == 'g' || cmd == 'G') {
                std::size_t target = inputNumber<std::size_t>(
                    "请输入目标页码：", 1, totalPages());
                goToPage(target);
            } else if (cmd == 'q' || cmd == 'Q' || cmd == '0') {
                break;
            } else {
                std::cout << "无效指令，请输入 n / p / g / q。\n";
            }
        }
    }

private:
    std::vector<T> items_;
    std::size_t pageSize_;
    std::size_t currentPage_;
};

} // namespace supermarket

#endif // TEMPLATES_H
