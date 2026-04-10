#pragma once

#include "cell.h"
#include "common.h"

#include <functional>

class Sheet : public SheetInterface {
public:
    Sheet() = default;
    ~Sheet() override = default;

    void SetCell(Position pos, std::string text) override;

    const CellInterface* GetCell(Position pos) const override;
    CellInterface* GetCell(Position pos) override;

    void ClearCell(Position pos) override;

    Size GetPrintableSize() const override;

    void PrintValues(std::ostream& output) const override;
    void PrintTexts(std::ostream& output) const override;
    void PrintValue(std::ostream& output, const Cell::Value& value) const;

private:
    bool CellInSheet(Position& pos) const;

    bool WouldCreateCycle(Position from, const std::vector<Position>& to_cells) const;
    bool HasPath(Position from, Position to, std::vector<Position>& visited) const;

    std::vector<std::vector<std::unique_ptr<Cell>>> sheet_;
};