#ifndef TEMPLATES_H
#define TEMPLATES_H

#include "ConsoleUI.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace supermarket {

/// 泛型安全数值输入函数模板：读取 T 类型数值（int / double / size_t 等）并校验区间 [minVal, maxVal]
/// 不传区间时只校验格式，例如 inputNumber<int>("请输入货号：")
template <typename T>
T inputNumber(const std::string& prompt,
              T minVal = std::numeric_limits<T>::lowest(),
              T maxVal = std::numeric_limits<T>::max()) {
    const bool hasRange = minVal != std::numeric_limits<T>::lowest() || maxVal != std::numeric_limits<T>::max();
    while (true) {
        std::string s = ConsoleUI::trim(ConsoleUI::inputString(prompt, false));
        std::istringstream iss(s);
        T val{};
        const bool badNegative = (!std::numeric_limits<T>::is_signed && !s.empty() && s[0] == '-');
        if (!badNegative && (iss >> val) && iss.eof() && val >= minVal && val <= maxVal) {
            return val;
        }
        std::ostringstream tip;
        tip << "输入无效";
        if (hasRange) tip << "或超出范围 [" << minVal << ", " << maxVal << "]";
        tip << "，请重新输入。";
        ConsoleUI::printWarning(tip.str());
    }
}

/// 泛型条件过滤函数模板：返回满足条件 pred(item) 的元素副本
template <typename T, typename Pred>
std::vector<T> filterItems(const std::vector<T>& items, Pred pred) {
    std::vector<T> result;
    result.reserve(items.size());
    std::copy_if(items.begin(), items.end(), std::back_inserter(result), pred);
    return result;
}

/// 通用分页视图类模板（供商品列表与历史订单等模块复用）
template <typename T>
class PagedView {
public:
    explicit PagedView(std::vector<T> items = {}, std::size_t pageSize = 5)
        : items_(std::move(items)),
          pageSize_(pageSize == 0 ? 5 : pageSize),
          currentPage_(items_.empty() ? 0 : 1) {}

    std::size_t currentPage() const noexcept { return currentPage_; }
    std::size_t totalPages() const noexcept {
        return items_.empty() ? 0 : (items_.size() + pageSize_ - 1) / pageSize_;
    }

    bool prevPage() noexcept {
        if (currentPage_ <= 1) {
            return false;
        }
        --currentPage_;
        return true;
    }

    bool nextPage() noexcept {
        if (currentPage_ == 0 || currentPage_ >= totalPages()) {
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

    std::vector<T> currentPageItems() const {
        if (items_.empty() || currentPage_ == 0) {
            return {};
        }
        std::size_t start = (currentPage_ - 1) * pageSize_;
        std::size_t end = std::min(start + pageSize_, items_.size());
        return std::vector<T>(items_.begin() + static_cast<std::ptrdiff_t>(start),
                              items_.begin() + static_cast<std::ptrdiff_t>(end));
    }

    /// 整页交互式分页循环（由调用方决定整页如何渲染，如表格）
    template <typename PageRenderer>
    void runInteractivePages(PageRenderer&& pageRenderer, const std::string& title = "") {
        if (items_.empty()) {
            std::cout << "(暂无数据)\n";
            return;
        }
        while (true) {
            if (!title.empty()) {
                std::cout << '\n'
                          << ConsoleUI::titleText("=== " + title + " [第 " +
                                                  std::to_string(currentPage_) + "/" +
                                                  std::to_string(totalPages()) + " 页，共 " +
                                                  std::to_string(items_.size()) + " 条] ===")
                          << '\n';
            }
            pageRenderer(currentPageItems());
            if (totalPages() <= 1) {
                break;
            }
            char cmd = ConsoleUI::inputChar("操作：[n]下一页 [p]上一页 [g]跳转 [q]返回（默认 q）：", true);
            if (cmd == '\0' || cmd == 'q' || cmd == 'Q' || cmd == '0') {
                break;
            }
            if (cmd == 'n' || cmd == 'N') {
                if (!nextPage()) {
                    ConsoleUI::printWarning("已经是最后一页。");
                }
            } else if (cmd == 'p' || cmd == 'P') {
                if (!prevPage()) {
                    ConsoleUI::printWarning("已经是第一页。");
                }
            } else if (cmd == 'g' || cmd == 'G') {
                goToPage(inputNumber<std::size_t>("请输入目标页码：", 1, totalPages()));
            } else {
                ConsoleUI::printWarning("无效指令，请输入 n / p / g / q。");
            }
        }
    }

    /// 逐条交互式分页循环（复用 runInteractivePages）
    template <typename ItemRenderer>
    void runInteractive(ItemRenderer&& itemRenderer, const std::string& title = "") {
        runInteractivePages([&](const std::vector<T>& pageItems) {
            std::size_t idx = (currentPage_ - 1) * pageSize_ + 1;
            for (const auto& item : pageItems) {
                itemRenderer(item, idx++);
            }
        }, title);
    }

private:
    std::vector<T> items_;
    std::size_t pageSize_;
    std::size_t currentPage_;
};

} // namespace supermarket

#endif // TEMPLATES_H
