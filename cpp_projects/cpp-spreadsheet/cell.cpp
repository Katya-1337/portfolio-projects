#include "cell.h"

#include "sheet.h"

// Реализуйте следующие методы
Cell::Cell(Sheet& sheet) : impl_(std::make_unique<EmptyImpl>()), sheet_(sheet) {}

void Cell::Set(std::string text) {
    if (text.empty()) {
        impl_ = std::make_unique<EmptyImpl>();
    } else if ((text[0] == '=') && (text.size() > 1)) {
        impl_ = std::make_unique<FormulaImpl>();
        impl_->Set(text);
    } else {
        impl_ = std::make_unique<TextImpl>();
        impl_->Set(text);
    }
}

void Cell::Clear() {
    impl_->Clear();
    //impl_ = std::make_unique<EmptyImpl>();
}

Cell::Value Cell::GetValue() const {
    return impl_->GetValue(sheet_);
}
std::string Cell::GetText() const {
    return impl_->GetText();
}

std::vector<Position> Cell::GetReferencedCells() const {
    return impl_->GetReferencedCells();
}

void Cell::InvalidateCache() {
    impl_->InvalidateCache();
}
