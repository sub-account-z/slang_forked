// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/analysis/AnalysisManager.h"
#include "slang/ast/symbols/BlockSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022361_structural_guideline {

struct AssignmentState {
    bool assignedOnReset = false;
    bool assignedOutsideReset = false;
    std::optional<SourceLocation> noResetLocation;
};

static bool isSequentialProcedure(ProceduralBlockKind kind) {
    return kind == ProceduralBlockKind::AlwaysFF;
}

struct AlwaysFFVisitor : public ASTVisitor<AlwaysFFVisitor, true, true, false, true> {
    explicit AlwaysFFVisitor(const std::string_view resetName, const bool resetIsActiveHigh) :
        resetName(resetName), resetIsActiveHigh(resetIsActiveHigh) {}

    void handle(const ConditionalStatement& statement) {
        if (!statement.ifFalse) {
            visitDefault(statement);
            return;
        }

        auto resetIfTrue = isResetCondition(statement);
        if (!resetIfTrue.has_value()) {
            visitDefault(statement);
            return;
        }

        bool prevInsideReset = insideResetBranch;
        bool prevInsideNonReset = insideNonResetBranch;

        insideResetBranch = resetIfTrue.value();
        insideNonResetBranch = !resetIfTrue.value();
        statement.ifTrue.visit(*this);

        insideResetBranch = !resetIfTrue.value();
        insideNonResetBranch = resetIfTrue.value();
        statement.ifFalse->visit(*this);

        insideResetBranch = prevInsideReset;
        insideNonResetBranch = prevInsideNonReset;
    }

    void handle(const AssignmentExpression& expression) {
        auto identifier = getIdentifier(expression.left());
        if (!identifier.has_value())
            return;

        auto& state = assignmentStates[std::string(identifier.value())];
        if (insideResetBranch) {
            state.assignedOnReset = true;
            return;
        }

        state.assignedOutsideReset = true;
        if (!state.noResetLocation.has_value()) {
            state.noResetLocation = getExpressionSourceLocation(expression);
        }
    }

    [[nodiscard]] bool hasMixedResetStyles() const {
        return std::ranges::any_of(assignmentStates, [](const auto& entry) {
            return entry.second.assignedOnReset;
        });
    }

    [[nodiscard]] std::vector<std::pair<std::string, SourceLocation>> getViolations() const {
        std::vector<std::pair<std::string, SourceLocation>> violations;
        if (!hasMixedResetStyles()) {
            return violations;
        }

        for (const auto& [name, state] : assignmentStates) {
            if (state.assignedOutsideReset && !state.assignedOnReset && state.noResetLocation) {
                violations.emplace_back(name, *state.noResetLocation);
            }
        }

        return violations;
    }

private:
    std::optional<bool> isResetCondition(const ConditionalStatement& statement) const {
        LookupIdentifier lookupIdentifierVisitor(resetName, false);
        bool isReset = false;
        bool isResetNeg = false;

        for (const auto& condition : statement.conditions) {
            condition.expr->visit(lookupIdentifierVisitor);
            isReset = lookupIdentifierVisitor.found();

            if (isReset) {
                if (condition.expr->kind == ExpressionKind::UnaryOp) {
                    auto op = condition.expr->as<UnaryExpression>().op;
                    isResetNeg = (op == UnaryOperator::BitwiseNot) ||
                                 (op == UnaryOperator::LogicalNot);
                }
                break;
            }
        }

        if (!isReset) {
            return std::nullopt;
        }

        bool swapStatements = isResetNeg ? !resetIsActiveHigh : resetIsActiveHigh;
        return !swapStatements;
    }

    const std::string_view resetName;
    const bool resetIsActiveHigh;
    bool insideResetBranch = false;
    bool insideNonResetBranch = false;
    std::map<std::string, AssignmentState, std::less<>> assignmentStates;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isSequentialProcedure(symbol.procedureKind))
            return;

        auto& configs = config.getCheckConfigs();
        AlwaysFFVisitor visitor(configs.resetName, configs.resetIsActiveHigh);
        symbol.visit(visitor);
        for (const auto& [name, location] : visitor.getViolations()) {
            diags.add(diag::STARC022361StructuralGuideline, location) << name;
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022361_structural_guideline

using namespace starc022361_structural_guideline;

class STARC022361StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022361StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022361StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "register '{}' mixes asynchronous-reset and non-asynchronous-reset "
               "descriptions in the same always_ff block";
    }
    std::string name() const override { return "STARC022361StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not mix descriptions of flip-flops with asynchronous reset and "
               "flip-flops without asynchronous reset in the same always/process "
               "block.";
    }
};

REGISTER(STARC022361StructuralGuideline, STARC022361StructuralGuideline, TidyKind::Style)
