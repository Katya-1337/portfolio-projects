#pragma once

#include "common.h"
#include "formula.h"

#include <optional>

class Sheet;

// using Formula_value = std::variant<double, FormulaError>;

class Impl {
public:
    using Value = std::variant<std::string, double, FormulaError>;

    Impl() = default;
    ~Impl() = default;

    virtual void Set(std::string text) = 0;
    virtual void Clear() = 0;

    virtual Value GetValue(SheetInterface& sheet) const {
        return value_;
    }

    virtual std::string GetText() const {
        return text_;
    }

    virtual std::vector<Position> GetReferencedCells() const { 
        return {}; 
    }

    virtual void InvalidateCache() {
    }

protected:
    Value value_;
    std::string text_;
};

class EmptyImpl : public Impl {
    void Set(std::string text) override {}

    void Clear() override {}
};

class TextImpl : public Impl {
    void Set(std::string text) override {
        text_ = text;
        if ((text[0] == '\'') && (!text.empty())) {
            value_ = text.substr(1);
        } else {
            value_ = text;
        }
    }

    void Clear() override {
        text_.clear();
        value_ = std::string{};
    }
};

class FormulaImpl : public Impl {
    void Set(std::string text) override {
        text_ = text;
        content_ = ParseFormula(text.substr(1));
        InvalidateCache(); 
    }

    void Clear() override{
        content_.reset();
        text_.clear();
        InvalidateCache(); 
    }

    Value GetValue(SheetInterface& sheet) const override {
        if (cache_valid_) {
            return *cached_value_;
        }

        FormulaInterface::Value value = content_->Evaluate(sheet);

        if (std::holds_alternative<double>(value)) {
            cached_value_ = std::get<double>(value);
        } else {
            cached_value_ = std::get<FormulaError>(value);
        }
        cache_valid_ = true;

        return *cached_value_;
    }

    std::string GetText() const override {
        return "=" + content_->GetExpression();
    }

    std::vector<Position> GetReferencedCells() const override {
        if (content_) {
            return content_->GetReferencedCells();
        }
        return {};
    }

    void InvalidateCache() override {
        cache_valid_ = false;
    }

private:
    std::unique_ptr<FormulaInterface> content_;
    mutable std::optional<Value> cached_value_;
    mutable bool cache_valid_ = false;
};

class Cell : public CellInterface{
public:
    using Value = std::variant<std::string, double, FormulaError>;

    Cell(Sheet& sheet);
    ~Cell() override = default;

    void Set(std::string text);
    void Clear();

    Value GetValue() const override;
    std::string GetText() const override;

    std::vector<Position> GetReferencedCells() const override;
    void InvalidateCache();

private:
    std::unique_ptr<Impl> impl_;
    Sheet& sheet_;
};
