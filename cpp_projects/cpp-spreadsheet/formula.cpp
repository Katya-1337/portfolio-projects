#include "formula.h"

#include "FormulaAST.h"
#include "sheet.h"

#include <sstream>

namespace {
class Formula : public FormulaInterface {
public:
    explicit Formula(std::string expression) try
        : ast_(ParseFormulaAST(expression)) {
    } catch (const std::exception& exc) {
        throw FormulaException(exc.what());
    }

    Value Evaluate(const SheetInterface& sheet) const override {
        try {
            return ast_.Execute(dynamic_cast<const Sheet&>(sheet));
        } catch (const FormulaError& fe) {
            return fe;
        } catch (const std::exception&) {
            return FormulaError(FormulaError::Category::Value);
        }
    }

    std::string GetExpression() const override {
        std::ostringstream outss;
        ast_.PrintFormula(outss);
        return outss.str();
    }

    std::vector<Position> GetReferencedCells() const override {
        const auto& cells = ast_.GetCells(); 
        std::vector<Position> result(cells.begin(), cells.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

private:
    FormulaAST ast_;
};
}  // namespace

std::unique_ptr<FormulaInterface> ParseFormula(std::string expression) {
    return std::make_unique<Formula>(std::move(expression));
}