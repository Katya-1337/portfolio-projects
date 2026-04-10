#include "sheet.h"

#include "cell.h"
#include "common.h"

#include <algorithm>
#include <sstream>    
#include <ostream>     
#include <iterator>  

void Sheet::SetCell(Position pos, std::string text) {
    if (!pos.IsValid()) {
        throw InvalidPositionException(""); 
    }

    if (static_cast<int>(sheet_.size()) <= pos.row) {
        sheet_.resize(pos.row + 1);
    }
    
    for (auto& row : sheet_) {
        if (static_cast<int>(row.size()) <= pos.col) {
        row.resize(pos.col + 1);
    }
    }

    if (!sheet_[pos.row][pos.col]) {
        sheet_[pos.row][pos.col] = std::make_unique<Cell>(*this);
    }

    if (text.size() > 1 && text[0] == '=') {
        try {
            auto formula = ParseFormula(text.substr(1));
            std::vector<Position> new_refs = formula->GetReferencedCells();

            if (WouldCreateCycle(pos, new_refs)) {
                throw CircularDependencyException("");
            }
        } catch (const FormulaException&) {
            throw;
        }
    }

    sheet_[pos.row][pos.col]->Set(text);

    for (auto& row : sheet_) {
        for (auto& c : row) {
            if (c) {
                c->InvalidateCache();
            }
        }
    }
}

const CellInterface* Sheet::GetCell(Position pos) const {
    if (!pos.IsValid()) {
        throw InvalidPositionException(""); 
    }

    if (CellInSheet(pos)) {
        return sheet_[pos.row][pos.col].get();  
    }
    return nullptr;
}
CellInterface* Sheet::GetCell(Position pos) {
    if (!pos.IsValid()) {
        throw InvalidPositionException(""); 
    }

    if (CellInSheet(pos)) {
        return sheet_[pos.row][pos.col].get();  
    }
    return nullptr;
}

void Sheet::ClearCell(Position pos) {
    if (!pos.IsValid()) {
        throw InvalidPositionException(""); 
    }
    if (!CellInSheet(pos)) {
        return; 
    }
    if (sheet_[pos.row][pos.col]) {
        sheet_[pos.row][pos.col]->Clear();
        sheet_[pos.row][pos.col].reset();
    }
}

Size Sheet::GetPrintableSize() const {
    int max_row = -1;
    int max_col = -1;

    for (int i = 0; i < static_cast<int>(sheet_.size()); ++i) {
        for (int j = 0; j < static_cast<int>(sheet_[i].size()); ++j) {
            if ((sheet_[i][j]) && (!sheet_[i][j]->GetText().empty())) {
                max_row = std::max(max_row, i);
                max_col = std::max(max_col, j);
            }
        }
    }

    return Size{max_row + 1, max_col + 1};
}

void Sheet::PrintValues(std::ostream& output) const {
    auto printable_size = this->GetPrintableSize();

    for (int i = 0; i < printable_size.rows; ++i) {
        for (int j = 0; j < printable_size.cols; ++j) {
            if (j > 0) {
                output << '\t';
            }
            auto pos = Position{i, j};
            if (CellInSheet(pos) && sheet_[i][j]) {
                PrintValue(output, sheet_[i][j]->GetValue());
            }
        }
        output << '\n';
    }
}
void Sheet::PrintTexts(std::ostream& output) const {
    auto printable_size = this->GetPrintableSize();

    for (int i = 0; i < printable_size.rows; ++i) {
        for (int j = 0; j < printable_size.cols; ++j) {
            if (j > 0) {
                output << '\t';
            }
            auto pos = Position{i, j};
            if (CellInSheet(pos) && sheet_[i][j]) {
                output << sheet_[i][j]->GetText();
            }
        }
        output << '\n';
    }
}
void Sheet::PrintValue(std::ostream& output, const Cell::Value& value) const {
    if (std::holds_alternative<FormulaError>(value)) {
        output << std::get<FormulaError>(value);
    } else if (std::holds_alternative<double>(value)) {
        output << std::get<double>(value);
    } else if (std::holds_alternative<std::string>(value)) {
        output << std::get<std::string>(value);
    }
}

bool Sheet::CellInSheet(Position& pos) const {
    return !sheet_.empty() && pos.row < static_cast<int>(sheet_.size()) && pos.col < static_cast<int>(sheet_[pos.row].size());
}

bool Sheet::WouldCreateCycle(Position from, const std::vector<Position>& to_cells) const {
    for (const Position& to : to_cells) {
        if (to == from) {
            return true;
        }

        std::vector<Position> visited;
        if (HasPath(to, from, visited)) {
            return true;
        }
    }
    return false;
}

bool Sheet::HasPath(Position from, Position to, std::vector<Position>& visited) const {
    if (from == to) {
        return true;
    }

    if (std::find(visited.begin(), visited.end(), from) != visited.end()) {
        return false;
    }
    visited.push_back(from);

    const CellInterface* cell = GetCell(from);
    if (!cell) {
        return false;
    }

    for (const Position& reference : cell->GetReferencedCells()) {
        if (HasPath(reference, to, visited)) {
            return true;
        }
    }
    
    return false;
}


std::unique_ptr<SheetInterface> CreateSheet() {
    return std::make_unique<Sheet>();
}