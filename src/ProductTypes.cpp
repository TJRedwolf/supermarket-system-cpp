#include "ProductTypes.h"
#include "Exceptions.h"

#include <cctype>
#include <sstream>

namespace supermarket {

namespace {

// 兼容旧版 6 列 inventory.txt：无类型标识时按商品名推断合理子类
std::unique_ptr<Product> createLegacyProduct(int id,
                                             const std::string& name,
                                             double costPrice,
                                             double sellPrice,
                                             int stock,
                                             int sold) {
    if (name == "可乐" || name == "雪碧" || name == "矿泉水" || name == "牛奶") {
        return std::make_unique<BeverageProduct>(id, name, costPrice, sellPrice, stock, sold, 365, 500);
    }
    if (name == "薯片" || name == "方便面" || name == "面包" ||
        name == "饼干" || name == "巧克力" || name == "口香糖" || name == "香蕉") {
        return std::make_unique<FoodProduct>(id, name, costPrice, sellPrice, stock, sold, 180, false);
    }
    return std::make_unique<DailyProduct>(id, name, costPrice, sellPrice, stock, sold, "标准");
}

} // namespace

ConsumableProduct::ConsumableProduct(int id,
                                     const std::string& name,
                                     double costPrice,
                                     double sellPrice,
                                     int stock,
                                     int sold,
                                     int shelfLifeDays)
    : Product(id, name, costPrice, sellPrice, stock, sold) {
    setShelfLifeDays(shelfLifeDays);
}

void ConsumableProduct::setShelfLifeDays(int days) {
    if (days <= 0) {
        throw InvalidInputException("保质期天数必须大于0。");
    }
    shelfLifeDays_ = days;
}

DailyProduct::DailyProduct(int id,
                           const std::string& name,
                           double costPrice,
                           double sellPrice,
                           int stock,
                           int sold,
                           std::string spec)
    : Product(id, name, costPrice, sellPrice, stock, sold) {
    setSpec(spec);
}

void DailyProduct::setSpec(const std::string& spec) {
    if (spec.empty()) {
        throw InvalidInputException("日用品规格不能为空。");
    }
    for (unsigned char ch : spec) {
        if (std::isspace(ch)) {
            throw InvalidInputException("日用品规格不能包含空白字符。");
        }
    }
    spec_ = spec;
}

double DailyProduct::calcSalePrice(int qty) const {
    if (qty <= 0) {
        throw InvalidInputException("购买数量必须大于0。");
    }
    return getSellPrice() * static_cast<double>(qty);
}

std::string DailyProduct::getExtraInfo() const {
    return "规格:" + spec_;
}

std::string DailyProduct::serialize() const {
    return serializeBase() + " DAILY " + spec_;
}

std::unique_ptr<Product> DailyProduct::clone() const {
    return std::make_unique<DailyProduct>(*this);
}

FoodProduct::FoodProduct(int id,
                         const std::string& name,
                         double costPrice,
                         double sellPrice,
                         int stock,
                         int sold,
                         int shelfLifeDays,
                         bool isNearExpiry)
    : ConsumableProduct(id, name, costPrice, sellPrice, stock, sold, shelfLifeDays),
      isNearExpiry_(isNearExpiry) {}

double FoodProduct::calcSalePrice(int qty) const {
    if (qty <= 0) {
        throw InvalidInputException("购买数量必须大于0。");
    }
    double factor = isNearExpiry_ ? 0.8 : 1.0;
    return getSellPrice() * static_cast<double>(qty) * factor;
}

std::string FoodProduct::getExtraInfo() const {
    std::string info = "保质期:" + std::to_string(getShelfLifeDays()) + "天";
    if (isNearExpiry_) {
        info += "(临期8折)";
    }
    return info;
}

std::string FoodProduct::serialize() const {
    return serializeBase() + " FOOD " +
           std::to_string(getShelfLifeDays()) + ' ' +
           (isNearExpiry_ ? '1' : '0');
}

std::unique_ptr<Product> FoodProduct::clone() const {
    return std::make_unique<FoodProduct>(*this);
}

BeverageProduct::BeverageProduct(int id,
                                 const std::string& name,
                                 double costPrice,
                                 double sellPrice,
                                 int stock,
                                 int sold,
                                 int shelfLifeDays,
                                 int volumeMl)
    : ConsumableProduct(id, name, costPrice, sellPrice, stock, sold, shelfLifeDays) {
    setVolumeMl(volumeMl);
}

void BeverageProduct::setVolumeMl(int volumeMl) {
    if (volumeMl <= 0) {
        throw InvalidInputException("饮品容量必须大于0。");
    }
    volumeMl_ = volumeMl;
}

double BeverageProduct::calcSalePrice(int qty) const {
    if (qty <= 0) {
        throw InvalidInputException("购买数量必须大于0。");
    }
    double factor = (qty >= 5) ? 0.9 : 1.0;
    return getSellPrice() * static_cast<double>(qty) * factor;
}

std::string BeverageProduct::getExtraInfo() const {
    return "保质期:" + std::to_string(getShelfLifeDays()) + "天," +
           std::to_string(volumeMl_) + "ml(满5件9折)";
}

std::string BeverageProduct::serialize() const {
    return serializeBase() + " BEV " +
           std::to_string(getShelfLifeDays()) + ' ' +
           std::to_string(volumeMl_);
}

std::unique_ptr<Product> BeverageProduct::clone() const {
    return std::make_unique<BeverageProduct>(*this);
}

std::unique_ptr<Product> createProductFromLine(const std::string& line) {
    std::istringstream iss(line);
    std::string name;
    int id = 0;
    double costPrice = 0.0;
    double sellPrice = 0.0;
    int stock = 0;
    int sold = 0;

    if (!(iss >> name >> id >> costPrice >> sellPrice >> stock >> sold)) {
        throw InvalidInputException("库存数据行格式无效: " + line);
    }

    std::string typeCode;
    if (!(iss >> typeCode)) {
        // 向后兼容旧版 6 列格式（无类型标识）
        return createLegacyProduct(id, name, costPrice, sellPrice, stock, sold);
    }

    if (typeCode == "FOOD") {
        int shelfLife = 180;
        int nearFlag = 0;
        if (!(iss >> shelfLife >> nearFlag)) {
            throw InvalidInputException("食品类数据字段不完整: " + line);
        }
        return std::make_unique<FoodProduct>(
            id, name, costPrice, sellPrice, stock, sold, shelfLife, nearFlag != 0);
    }
    if (typeCode == "BEV") {
        int shelfLife = 365;
        int volumeMl = 500;
        if (!(iss >> shelfLife >> volumeMl)) {
            throw InvalidInputException("饮品类数据字段不完整: " + line);
        }
        return std::make_unique<BeverageProduct>(
            id, name, costPrice, sellPrice, stock, sold, shelfLife, volumeMl);
    }
    if (typeCode == "DAILY") {
        std::string spec;
        if (!(iss >> spec)) {
            spec = "标准";
        }
        return std::make_unique<DailyProduct>(
            id, name, costPrice, sellPrice, stock, sold, spec);
    }

    throw InvalidInputException("未知商品类型标识: " + typeCode);
}

} // namespace supermarket
